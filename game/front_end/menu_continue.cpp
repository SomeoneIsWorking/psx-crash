#include "front_end/menu_continue.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/game_save.h"
#include "front_end/title_objects.h"
#include "guest_call.h"
#include "runtime/guest_stack_buffer.h"

#include <lucent/log.h>

#include <array>
#include <cstdlib>
#include <string>
#include <utility>

namespace crash {
namespace {

constexpr std::uint32_t kContinueRequest = 256u;
constexpr std::uint32_t kNewGameRow = 256u;

std::string continueTag(const FrontEndFacts &facts) {
  return std::string(facts.tag) + "-continue";
}

void requireState(const FrontEndFacts &facts, PatchState state, const char *item, std::uint32_t base) {
  if (state == PatchState::Other) {
    lucent::error(continueTag(facts), "the {} at 0x{:08X} is not the title menu's", item, base);
    std::abort();
  }
}

} // namespace

void MenuContinue::titleSpawned(Core &core, std::uint32_t object, std::uint32_t subtype) {
  if (subtype != facts_.menuSubtype) {
    return;
  }
  const std::uint32_t code = entryItem(core, core.mem_r32(object + kObjectEntry), kCodeItem);
  const bool rowsUp = !facts_.menuRowGlobal || core.mem_r32(facts_.globals + *facts_.menuRowGlobal * 4u) == 0u;
  const std::uint32_t gamoc = rowsUp && GameSave::newest(core, facts_) ? residentEntry(core, facts_, facts_.gamOC) : 0u;
  if (gamoc != 0u) {
    open(core, object, code, entryItem(core, gamoc, kAnimsItem));
    return;
  }
  // A resident TitOC can still hold the change from an earlier menu; this one opens before its code runs.
  if (patchState(core, code, facts_.menuCode) == PatchState::Patched) {
    writePatch(core, code, facts_.menuCode, false);
  }
}

void MenuContinue::open(Core &core, std::uint32_t menu, std::uint32_t code, std::uint32_t anims) {
  const PatchState codeState = patchState(core, code, facts_.menuCode);
  const PatchState textState = patchState(core, anims, facts_.menuText);
  requireState(facts_, codeState, "TitOC code", code);
  requireState(facts_, textState, "GamOC animations", anims);
  if (codeState == PatchState::Original) {
    writePatch(core, code, facts_.menuCode, true);
  }
  if (textState == PatchState::Original) {
    writePatch(core, anims, facts_.menuText, true);
  }
  menu_ = menu;
  anims_ = anims;
  chosen_ = false;
  lucent::info(continueTag(facts_), "the title menu opens on CONTINUE");
}

void MenuContinue::rowSpawned(Core &core, std::uint32_t parent, std::uint32_t row) {
  if (parent != menu_ || menu_ == 0u || row != kNewGameRow) {
    return;
  }
  // CONTINUE's row as the menu spawns the others: row, text, frame, x and y offsets, mode. Obj_Spawn's fifth and
  // sixth arguments (the argument list, forced) sit in the caller's argument area, the list after them.
  const std::array<std::uint32_t, 6> arguments{0u, anims_ + facts_.continueText, facts_.continueFrame, 0u, 0u, 0u};
  GuestStackBuffer area(core, 8u + static_cast<std::uint32_t>(arguments.size() * 4));
  const std::uint32_t list = area.address() + 8u;
  core.mem_w32(area.address(), list);
  core.mem_w32(area.address() + 4u, 1u);
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    core.mem_w32(list + static_cast<std::uint32_t>(i * 4), arguments[i]);
  }
  const std::uint32_t object = psx::cpu::callGuestNowResult(core,
                                                            "crash::MenuContinue::rowSpawned",
                                                            facts_.objSpawn,
                                                            menu_,
                                                            facts_.dispCType,
                                                            facts_.menuRowSubtype,
                                                            static_cast<std::uint32_t>(arguments.size()));
  if ((object >> 28) != 0x8u) {
    lucent::warn(continueTag(facts_), "no object was free for CONTINUE's row");
    return;
  }
  core.mem_w32(object + kObjectSpawner, menu_);
}

void MenuContinue::requestSpawned(Core &core, std::uint32_t subtype, std::uint32_t request) {
  if (subtype != facts_.requestSubtype || anims_ == 0u) {
    return;
  }
  chosen_ = request == kContinueRequest;
  if (patchState(core, anims_, facts_.menuText) == PatchState::Patched) {
    writePatch(core, anims_, facts_.menuText, false);
  }
  anims_ = 0;
  menu_ = 0;
  lucent::info(continueTag(facts_), "the menu asks for {}", request);
}

bool MenuContinue::takeChosen() {
  return std::exchange(chosen_, false);
}

} // namespace crash
