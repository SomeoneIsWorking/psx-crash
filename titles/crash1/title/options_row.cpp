#include "crash1/title/options_row.h"

#include "core.h"
#include "crash1/title/title_screen.h"
#include "game.h"
#include "gool/word_patch.h"
#include "runtime/warn_once.h"

#include <lucent/log.h>

#include <array>

namespace crash1 {
namespace {

using crash::PatchState;
using crash::WordPatch;

// GoolObj: its executable at 0x20, its creator at 0x64, the tick stamp its waits compare at 0xFC.
constexpr std::uint32_t kExecutable = 0x20u;
constexpr std::uint32_t kCreator = 0x64u;
constexpr std::uint32_t kStamp = 0xFCu;
constexpr std::uint32_t kCodeItem = 0x14u;
// The menu object's register 0x53, field-19: state 8 leaves it alone, and it lies below the state's stack.
constexpr std::uint32_t kChosenScreen = 0x1ACu;
// The creator's register field-8: when its wait for the demo began (loc_03F1, loc_0437: 900 ticks).
constexpr std::uint32_t kDemoWaitStart = 0x180u;
constexpr std::uint32_t kOptionsScreen = 6u;

// GamOC state 8's words (code word index * 4), as gool_lisp.py assembles them.
constexpr std::array<WordPatch, 2> kCode{{
    {0x539u * 4, 0x20081812u, 0x11081E53u}, // (store-global data[129] 4608) -> (move data[129] field-19)
    {0x53Au * 4, 0x82094004u, 0x82094007u}, // (bra loc_053F) -> (bra loc_0542), the menu's next frame
}};

} // namespace

void OptionsRow::menuCreated(Core &core, std::uint32_t menu) {
  const std::uint32_t executable = core.mem_r32(menu + kExecutable);
  const std::uint32_t code = core.mem_r32(executable + kCodeItem);
  if (patchState(core, code, kCode) == PatchState::Other) {
    crash::warnOnce(
        "crash1-options", "the executable at 0x{:08X} is not GamOC's: OPTIONS stays the game's own page", executable);
    return;
  }
  writePatch(core, code, kCode, true);
  core.mem_w32(menu + kChosenScreen, 0u);
  menu_ = menu;
  executable_ = executable;
}

void OptionsRow::frameStart(Core &core) const {
  if (menu_ == 0u || !title::settledOn(core, title::kMainMenu)) {
    return;
  }
  if (core.mem_r32(menu_ + kChosenScreen) == kOptionsScreen) {
    core.mem_w32(menu_ + kChosenScreen, 0u);
    core.game->rml_overlay.setVisible(true);
    lucent::info("crash1-options", "OPTIONS opens the port's menu");
  }
  const std::uint32_t creator = core.mem_r32(menu_ + kCreator);
  if (core.game->rml_overlay.visible() && creator != 0u) {
    core.mem_w32(creator + kDemoWaitStart, core.mem_r32(menu_ + kStamp));
  }
}

void OptionsRow::menuClosed(Core &core) {
  if (menu_ == 0u) {
    return;
  }
  // The page may already hold another entry; only the change itself goes back.
  const std::uint32_t code = core.mem_r32(executable_ + kCodeItem);
  if (patchState(core, code, kCode) == PatchState::Patched) {
    writePatch(core, code, kCode, false);
  }
  menu_ = 0;
  executable_ = 0;
}

} // namespace crash1
