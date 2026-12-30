#include "front_end/game_save.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/guest_calls.h"
#include "runtime/runtime.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <array>
#include <string>
#include <utility>

namespace crash {
namespace {

std::uint32_t global(Core &core, const FrontEndFacts &facts, std::uint32_t index) {
  return core.mem_r32(facts.globals + index * 4u);
}

void setGlobal(Core &core, const FrontEndFacts &facts, std::uint32_t index, std::uint32_t value) {
  core.mem_w32(facts.globals + index * 4u, value);
}

// The global's value once the awards still pending are the player's.
std::uint32_t withAwards(Core &core, const FrontEndFacts &facts, std::uint32_t index) {
  const std::uint32_t held = global(core, facts, index);
  const auto award = std::ranges::find(facts.levelAwards, index, &LevelAward::held);
  if (award == facts.levelAwards.end() ||
      global(core, facts, facts.awardsPending.global) != facts.awardsPending.value) {
    return held;
  }
  const std::uint32_t won = global(core, facts, award->won);
  const std::uint32_t replaced = award->replacing != 0u ? won | global(core, facts, award->replacing) : 0u;
  return won | (held & ~replaced);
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

void GameSave::registerOverrides(Game &game, const FrontEndFacts &facts) {
  psx::cpu::installNativeOverride(game.core, facts.openLevel, "crash::GameSave::openLevel", openLevel);
  psx::cpu::installNativeOverride(game.core, facts.cardCommand.run, "crash::GameSave::cardCommand", cardCommand);
  game.cardAutosave.setHostOnly(true);
}

// CONTINUE's save goes in before the hub's objects read it; a level's exit to the hub autosaves.
void GameSave::openLevel(Core *host) {
  Core &core = *host;
  const FrontEndFacts &facts = *titleFacts(core).frontEnd;
  if (!core.writeRollback.armed()) {
    FrontEnd &owner = session(core).frontEnd();
    const std::uint32_t level = core.r[5];
    const std::uint32_t left = std::exchange(owner.gameSave.level_, level);
    if (owner.menuContinue.takeChosen() && level == facts.hubLevel) {
      const std::optional<std::vector<std::uint8_t>> save = newest(core, facts);
      if (save) {
        // The reset's guest call takes the argument registers and the link the open still needs.
        const std::array<std::uint32_t, 3> kept{core.r[4], core.r[5], core.r[31]};
        owner.gameSave.load(core, *save);
        core.r[4] = kept[0];
        core.r[5] = kept[1];
        core.r[31] = kept[2];
      }
      lucent::info(std::string(facts.tag) + "-continue",
                   "CONTINUE {}",
                   save ? "loads the newest save" : "found no save to load");
    } else if (level == facts.hubLevel && left != facts.titleScene) {
      owner.gameSave.opened_ = true;
    }
  }
  // The level's open reads the disc and can outrun the turn, which then resumes it.
  (void)psx::cpu::callOriginalOrPropagate(core, facts.openLevel);
}

void GameSave::cardCommand(Core *host) {
  Core &core = *host;
  const FrontEndFacts::CardCommand &command = titleFacts(core).frontEnd->cardCommand;
  if (!core.writeRollback.armed() && core.r[command.commandRegister] == command.store) {
    session(core).frontEnd().gameSave.savedByHand_ = true;
  }
  (void)psx::cpu::callOriginalOrPropagate(core, command.run);
}

std::vector<std::uint8_t> GameSave::record(Core &core) const {
  std::vector<std::uint8_t> record(facts_.recordBytes);
  for (std::uint32_t i = 0; i < facts_.nameBytes; ++i) {
    record[facts_.recordName + i] = core.mem_r8(facts_.name + i);
  }
  for (std::uint32_t i = 0; i < facts_.progressBytes; ++i) {
    record[facts_.recordProgress + i] = core.mem_r8(facts_.progress + i);
  }
  for (const SavedGlobal &saved : facts_.savedGlobals) {
    const std::uint32_t value = withAwards(core, facts_, saved.global);
    setWord(record,
            saved.word * 4u,
            saved.shifted ? static_cast<std::uint32_t>(static_cast<std::int32_t>(value) >> 8) : value);
  }
  return record;
}

void GameSave::keep(Core &core, bool byHand) const {
  if (core.game->cardAutosave.keptBytes(facts_.copyName, record(core), !byHand)) {
    lucent::info(std::string(facts_.tag) + "-save",
                 "{} record kept, level left 0x{:x}",
                 byHand ? "card save" : "autosave",
                 global(core, facts_, facts_.savedGlobals.front().global));
  }
}

void GameSave::load(Core &core, const std::vector<std::uint8_t> &record) const {
  (void)completeGuestCall(core, "crash::GameSave::load", facts_.resetGameInfo, 1u);
  for (const SavedGlobal &saved : facts_.savedGlobals) {
    const std::uint32_t value = word(record, saved.word * 4u);
    setGlobal(core, facts_, saved.global, saved.shifted ? value << 8 : value);
  }
  for (const std::uint32_t cleared : facts_.clearedGlobals) {
    setGlobal(core, facts_, cleared, 0u);
  }
  for (std::uint32_t i = 0; i < facts_.progressBytes; ++i) {
    core.mem_w8(facts_.progress + i, record[facts_.recordProgress + i]);
  }
  for (std::uint32_t i = 0; i < facts_.nameBytes; ++i) {
    core.mem_w8(facts_.name + i, record[facts_.recordName + i]);
  }
  setGlobal(core, facts_, facts_.namePointerGlobal, facts_.name);
}

std::string GameSave::armAutosave() {
  armed_ = true;
  return "the next frame autosaves";
}

void GameSave::frameStart(Core &core) {
  const bool byHand = std::exchange(savedByHand_, false);
  const bool automatic = std::exchange(armed_, false) | std::exchange(opened_, false);
  if (byHand || automatic) {
    keep(core, byHand);
  }
}

std::optional<std::vector<std::uint8_t>> GameSave::newest(Core &core, const FrontEndFacts &facts) {
  std::optional<std::vector<std::uint8_t>> bytes = core.game->cardAutosave.newestBytes();
  if (!bytes || bytes->size() != facts.recordBytes) {
    return std::nullopt;
  }
  return bytes;
}

} // namespace crash
