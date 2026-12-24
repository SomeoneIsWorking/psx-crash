#include "crash1/title/menu_continue.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "crash1/entry/session.h"
#include "crash1/save/game_save.h"
#include "crash1/title/title_screen.h"
#include "game.h"
#include "gool/word_patch.h"
#include "native_dispatch.h"
#include "runtime/warn_once.h"

#include <lucent/log.h>

#include <array>
#include <optional>
#include <utility>
#include <vector>

namespace crash1 {
namespace {

using namespace title;
using crash::PatchState;
using crash::WordPatch;

constexpr std::uint32_t kCreateObject = exe::GOOL_CreateObject; // (parent, exec_id, subtype, ...)
constexpr std::uint32_t kNotCreated = 0xFFFFFFEAu;              // its answer when no object is free
constexpr std::uint32_t kGamOC = 52u;
constexpr std::uint32_t kMenuSubtype = 21u;
// GoolObj: the executable at 0x20, register a0 (0x26) at 0xF8; the executable's code item at 0x14, anims at 0x24.
constexpr std::uint32_t kObjectExecutable = 0x20u;
constexpr std::uint32_t kObjectA0 = 0xF8u;
constexpr std::uint32_t kCodeItem = 0x14u;
constexpr std::uint32_t kAnimsItem = 0x24u;

// GamOC state 8's words, as gool_lisp.py assembles GamOC.gool and the change of it (code word index * 4).
constexpr std::array<WordPatch, 11> kMenuCode{{
    {0x49Eu * 4, 0x1FBE0844u, 0x11801E1Fu}, // (load-global 17408) -> (push 256): the fifth row
    {0x4AFu * 4, 0x16804076u, 0x16800076u}, // row 0: string 4 START -> 0 CONTINUE
    {0x4BBu * 4, 0x16805076u, 0x16804076u}, // row 1: LOAD GAME -> START
    {0x4C7u * 4, 0x16806076u, 0x16805076u}, // row 2: PASSWORD -> LOAD GAME
    {0x4D3u * 4, 0x16807076u, 0x16806076u}, // row 3: OPTIONS -> PASSWORD
    {0x4E4u * 4, 0x16808076u, 0x16807076u}, // row 4: TEST SAVE SYSTEM -> OPTIONS
    {0x529u * 4, 0x04800E26u, 0x0A094E26u}, // START's store: (equ 0 a0) -> (gte 1 a0)
    {0x52Du * 4, 0x04094E26u, 0x04099E26u}, // LOAD GAME's: a0 1 -> 2
    {0x532u * 4, 0x04099E26u, 0x040DEE26u}, // PASSWORD's: 2 -> 3
    {0x537u * 4, 0x040DEE26u, 0x040DCE26u}, // OPTIONS': 3 -> 4
    {0x53Bu * 4, 0x040DCE26u, 0x040DFE26u}, // TEST SAVE SYSTEM's: 4 -> 5, no row
}};
// The text anim at 0x6F4, its first string "CONTINUE?" from +0xC: "E?\0Y" -> "E \0Y".
constexpr std::array<WordPatch, 1> kMenuText{{{0x6F4u + 0x14u, 0x4559003Fu, 0x45590020u}}};

} // namespace

void MenuContinue::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kCreateObject, "crash1::MenuContinue::createObject", createObject);
  psx::cpu::installNativeOverride(game.core, kLoadState, "crash1::MenuContinue::loadState", loadState);
}

void MenuContinue::createObject(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  const std::uint32_t parent = core.r[4];
  const std::uint32_t executable = core.r[5];
  const std::uint32_t subtype = core.r[6];
  if (executable == kGamOC && subtype == kMenuSubtype && core.game->nobodyPlays) {
    core.r[2] = kNotCreated;
    return;
  }
  // An executable's first open can read the disc past the turn; that object is created without the change.
  if (!psx::cpu::callOriginalOrPropagate(core, kCreateObject)) {
    return;
  }
  core.r[31] = link;
  const std::uint32_t object = core.r[2];
  if (core.writeRollback.armed() || (object >> 28) != 0x8u) {
    return;
  }
  if (executable == kGamOC && subtype == kMenuSubtype) {
    session(core).optionsRow.menuCreated(core, object);
    session(core).menuContinue.menuCreated(core, object);
    core.r[2] = object;
  }
  if (executable == SaveScreens::kExecutable && subtype == SaveScreens::kFirstChildSubtype) {
    session(core).saveScreens.opened(core, parent);
  }
}

void MenuContinue::menuCreated(Core &core, std::uint32_t menu) {
  if (!GameSave::newest(core)) {
    return;
  }
  const std::uint32_t executable = core.mem_r32(menu + kObjectExecutable);
  const std::uint32_t code = core.mem_r32(executable + kCodeItem);
  const std::uint32_t anims = core.mem_r32(executable + kAnimsItem);
  const PatchState codeState = patchState(core, code, kMenuCode);
  const PatchState textState = patchState(core, anims, kMenuText);
  if (codeState == PatchState::Other || textState == PatchState::Other) {
    crash::warnOnce(
        "crash1-continue", "the executable at 0x{:08X} is not GamOC's: the menu opens without CONTINUE", executable);
    return;
  }
  writePatch(core, code, kMenuCode, true);
  writePatch(core, anims, kMenuText, true);
  menu_ = menu;
  executable_ = executable;
  chosen_ = false;
  lucent::info("crash1-continue", "the main menu opens on CONTINUE");
}

void MenuContinue::frameStart(Core &core) {
  if (menu_ != 0u && !chosen_ && loadedScreen(core) == kMainMenu && core.mem_r32(kScreenRequest) == kIslandMap) {
    chosen_ = core.mem_r32(menu_ + kObjectA0) == 0u;
  }
}

void MenuContinue::restore(Core &core) {
  const std::uint32_t code = core.mem_r32(executable_ + kCodeItem);
  const std::uint32_t anims = core.mem_r32(executable_ + kAnimsItem);
  // A page the closed screen's entries left may already hold another entry; only the change itself goes back.
  if (patchState(core, code, kMenuCode) == PatchState::Patched) {
    writePatch(core, code, kMenuCode, false);
  }
  if (patchState(core, anims, kMenuText) == PatchState::Patched) {
    writePatch(core, anims, kMenuText, false);
  }
  menu_ = 0;
  executable_ = 0;
}

// Title_LoadState: the menu's screen is gone; CONTINUE's save goes in before the map reads its level.
void MenuContinue::loadState(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  if (!core.writeRollback.armed()) {
    session(core).optionsRow.menuClosed(core);
    MenuContinue &self = session(core).menuContinue;
    if (self.menu_ != 0u) {
      self.restore(core);
    }
    if (std::exchange(self.chosen_, false) && loadedScreen(core) == kIslandMap) {
      const std::optional<std::vector<std::uint8_t>> save = GameSave::newest(core);
      const bool loaded = save && GameSave::load(core, *save);
      lucent::info("crash1-continue", "CONTINUE {}", loaded ? "loads the newest save" : "found no save to load");
    }
  }
  core.r[31] = link;
  // The screen's entries load from the disc and can outrun the turn, which then resumes it.
  if (psx::cpu::callOriginalOrPropagate(core, kLoadState)) {
    core.r[31] = link;
  }
}

} // namespace crash1
