#include "crash1/save/game_save.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "crash1/entry/session.h"
#include "crash1/title/title_screen.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/guest_stack_buffer.h"

#include <lucent/log.h>

#include <utility>

namespace crash1 {

using crash::GuestStackBuffer;
namespace {

constexpr std::uint32_t kSaveGlobals = exe::Card_SaveGlobals; // (record)
constexpr std::uint32_t kLoadGlobals = exe::Card_LoadGlobals; // (record), 1 when its checksum holds
constexpr std::uint32_t kChecksum = exe::Card_Checksum;       // (bytes, count)
constexpr std::uint32_t kChecksumOffset = 0x7Cu;              // the record's last word, zero while it is summed
// The card names its files BASCUS-94900 with two numbers; the host copies carry the product code alone.
constexpr const char *kCopyName = "BASCUS-94900";

std::uint32_t word(const std::vector<std::uint8_t> &bytes, std::uint32_t offset) {
  return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) |
         (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

} // namespace

void GameSave::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kSaveGlobals, "crash1::GameSave::saveGlobals", saveGlobals);
  psx::cpu::installNativeOverride(game.core, title::kLoadNextState, "crash1::GameSave::loadNextState", loadNextState);
  game.cardAutosave.setHostOnly(true);
}

void GameSave::saveGlobals(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  const std::uint32_t record = core.r[4];
  psx::cpu::callOriginalToReturn(
      core, kSaveGlobals, psx::cpu::ExecutionBudget::currentTurn(core), "Crash 1 save record");
  core.r[31] = link;
  if (core.writeRollback.armed()) {
    return;
  }
  std::vector<std::uint8_t> bytes(kRecordBytes);
  for (std::uint32_t i = 0; i < kRecordBytes; ++i) {
    bytes[i] = core.mem_r8(record + i);
  }
  const bool autosave = session(core).gameSave.autosaving_;
  if (core.game->cardAutosave.keptBytes(kCopyName, bytes, autosave)) {
    lucent::info(
        "crash1-save", "{} record kept, level word 0x{:x}", autosave ? "autosave" : "card save", word(bytes, 4));
  }
}

// The open loads the screen's entries and can outrun the turn; the frame after it autosaves on the map.
void GameSave::loadNextState(Core *host) {
  Core &core = *host;
  if (!core.writeRollback.armed()) {
    session(core).gameSave.opened_ = true;
  }
  (void)psx::cpu::callOriginalOrPropagate(core, title::kLoadNextState);
}

void GameSave::autosave(Core &core) {
  GuestStackBuffer record(core, kRecordBytes);
  autosaving_ = true;
  psx::cpu::callGuestNow(core, "crash1::GameSave::autosave", kSaveGlobals, record.address());
  autosaving_ = false;
}

std::string GameSave::armAutosave() {
  armed_ = true;
  return "the next frame autosaves";
}

void GameSave::frameStart(Core &core) {
  const bool arrived = std::exchange(opened_, false) && title::loadedScreen(core) == title::kIslandMap;
  if (std::exchange(armed_, false) || arrived) {
    autosave(core);
  }
}

std::optional<std::vector<std::uint8_t>> GameSave::newest(Core &core) {
  std::optional<std::vector<std::uint8_t>> bytes = core.game->cardAutosave.newestBytes();
  if (!bytes || bytes->size() != kRecordBytes) {
    return std::nullopt;
  }
  std::vector<std::uint8_t> summed = *bytes;
  for (std::uint32_t i = 0; i < 4; ++i) {
    summed[kChecksumOffset + i] = 0;
  }
  GuestStackBuffer record(core, kRecordBytes);
  record.write(summed);
  if (psx::cpu::callGuestNowResult(core, "crash1::GameSave::newest", kChecksum, record.address(), kRecordBytes) !=
      word(*bytes, kChecksumOffset)) {
    lucent::warn("crash1-save", "the newest copy fails its checksum");
    return std::nullopt;
  }
  return bytes;
}

bool GameSave::load(Core &core, const std::vector<std::uint8_t> &bytes) {
  GuestStackBuffer record(core, kRecordBytes);
  record.write(bytes);
  return psx::cpu::callGuestNowResult(core, "crash1::GameSave::load", kLoadGlobals, record.address()) == 1u;
}

} // namespace crash1
