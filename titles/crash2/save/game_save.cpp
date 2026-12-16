#include "crash2/save/game_save.h"

#include "core.h"
#include "crash2/entry/session.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

#include <lucent/log.h>

#include <array>
#include <utility>

namespace crash2 {
namespace {

constexpr std::uint32_t kOpenLevel = 0x80014C68u;     // Nsf_OpenLevel(level, id)
constexpr std::uint32_t kResetGameInfo = 0x8002F0DCu; // Sys_ResetGameInfo(1)
constexpr std::uint32_t kWarpRoom = 2u;
constexpr std::uint32_t kTitleScene = 0x3Cu;

constexpr std::uint32_t kGlobals = 0x8006CB70u;  // g_GoolGlobals
constexpr std::uint32_t kProgress = 0x80069718u; // D_80069718, the record's 128 words from 0x60
constexpr std::uint32_t kProgressBytes = 0x200u;
constexpr std::uint32_t kRecordProgress = 0x60u;
constexpr std::uint32_t kName = 0x8005C500u; // g_SaveName, 0x14 bytes, the record's name at 0xC
constexpr std::uint32_t kNameBytes = 0x14u;
constexpr std::uint32_t kRecordName = 0xCu;
constexpr std::uint32_t kNamePointerGlobal = 23u; // D_8006CBCC, which Save_LoadSlot points at g_SaveName
// The card names its files BASCUS-94154 with two numbers; the host copies carry the product code alone.
constexpr const char *kCopyName = "BASCUS-94154";

// CardC's loc_023D and loc_02D9: record word, GOOL global, stored >> 8 (data[254] -8, data[251] 8 back).
struct SavedGlobal {
  std::uint32_t word;
  std::uint32_t global;
  bool shifted;
};
constexpr std::array<SavedGlobal, 29> kSavedGlobals{{
    {8, 20, false},    {11, 24, true},    {12, 26, true},    {13, 25, true},    {14, 150, false},  {15, 27, false},
    {16, 28, false},   {17, 141, false},  {18, 142, false},  {19, 46, false},   {20, 47, false},   {153, 63, false},
    {154, 64, false},  {156, 70, false},  {157, 71, false},  {21, 33, false},   {22, 34, false},   {23, 35, false},
    {159, 151, false}, {160, 152, false}, {161, 153, false}, {162, 154, false}, {163, 155, false}, {164, 156, false},
    {165, 157, false}, {166, 32, false},  {167, 91, false},  {168, 92, false},  {10, 159, false},
}};
// The globals loc_02D9 clears among its loads.
constexpr std::array<std::uint32_t, 4> kClearedGlobals{56, 57, 48, 49};

std::uint32_t global(Core &core, std::uint32_t index) {
  return core.mem_r32(kGlobals + index * 4u);
}

void setGlobal(Core &core, std::uint32_t index, std::uint32_t value) {
  core.mem_w32(kGlobals + index * 4u, value);
}

std::uint32_t word(const std::vector<std::uint8_t> &bytes, std::uint32_t offset) {
  return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) |
         (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

void setWord(std::vector<std::uint8_t> &bytes, std::uint32_t offset, std::uint32_t value) {
  for (std::uint32_t i = 0; i < 4; ++i) {
    bytes[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
  }
}

} // namespace

void GameSave::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kOpenLevel, "crash2::GameSave::openLevel", openLevel);
  game.cardAutosave.setHostOnly(true);
}

// CONTINUE's save goes in before the warp room's objects read it; a level's exit to the warp room autosaves.
void GameSave::openLevel(Core *host) {
  Core &core = *host;
  if (!core.writeRollback.armed()) {
    Session &owner = session(core);
    const std::uint32_t level = core.r[5];
    const std::uint32_t left = std::exchange(owner.gameSave.level_, level);
    if (owner.menuContinue.takeChosen() && level == kWarpRoom) {
      const std::optional<std::vector<std::uint8_t>> save = newest(core);
      if (save) {
        // The reset's guest call takes the argument registers and the link the open still needs.
        const std::array<std::uint32_t, 3> kept{core.r[4], core.r[5], core.r[31]};
        load(core, *save);
        core.r[4] = kept[0];
        core.r[5] = kept[1];
        core.r[31] = kept[2];
      }
      lucent::info("crash2-continue", "CONTINUE {}", save ? "loads the newest save" : "found no save to load");
    } else if (level == kWarpRoom && left != kTitleScene) {
      owner.gameSave.opened_ = true;
    }
  }
  // The level's open reads the disc and can outrun the turn, which then resumes it.
  (void)psx::cpu::callOriginalOrPropagate(core, kOpenLevel);
}

void GameSave::autosave(Core &core) {
  std::vector<std::uint8_t> record(kRecordBytes);
  for (std::uint32_t i = 0; i < kNameBytes; ++i) {
    record[kRecordName + i] = core.mem_r8(kName + i);
  }
  for (std::uint32_t i = 0; i < kProgressBytes; ++i) {
    record[kRecordProgress + i] = core.mem_r8(kProgress + i);
  }
  for (const SavedGlobal &saved : kSavedGlobals) {
    const std::uint32_t value = global(core, saved.global);
    setWord(record,
            saved.word * 4u,
            saved.shifted ? static_cast<std::uint32_t>(static_cast<std::int32_t>(value) >> 8) : value);
  }
  if (core.game->cardAutosave.keptBytes(kCopyName, record, true)) {
    lucent::info("crash2-save", "autosave record kept, level left 0x{:x}", global(core, 20));
  }
}

void GameSave::load(Core &core, const std::vector<std::uint8_t> &record) {
  psx::cpu::callGuestNow(core, "crash2::GameSave::load", kResetGameInfo, 1u);
  for (const SavedGlobal &saved : kSavedGlobals) {
    const std::uint32_t value = word(record, saved.word * 4u);
    setGlobal(core, saved.global, saved.shifted ? value << 8 : value);
  }
  for (const std::uint32_t cleared : kClearedGlobals) {
    setGlobal(core, cleared, 0u);
  }
  for (std::uint32_t i = 0; i < kProgressBytes; ++i) {
    core.mem_w8(kProgress + i, record[kRecordProgress + i]);
  }
  for (std::uint32_t i = 0; i < kNameBytes; ++i) {
    core.mem_w8(kName + i, record[kRecordName + i]);
  }
  setGlobal(core, kNamePointerGlobal, kName);
}

std::string GameSave::armAutosave() {
  armed_ = true;
  return "the next frame autosaves";
}

void GameSave::frameStart(Core &core) {
  if (std::exchange(armed_, false) | std::exchange(opened_, false)) {
    autosave(core);
  }
}

std::optional<std::vector<std::uint8_t>> GameSave::newest(Core &core) {
  std::optional<std::vector<std::uint8_t>> bytes = core.game->cardAutosave.newestBytes();
  if (!bytes || bytes->size() != kRecordBytes) {
    return std::nullopt;
  }
  return bytes;
}

} // namespace crash2
