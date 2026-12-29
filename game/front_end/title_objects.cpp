#include "front_end/title_objects.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/logo_skip.h"
#include "front_end/save_screens.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/guest_calls.h"
#include "runtime/runtime.h"
#include "runtime/session.h"

#include <algorithm>

namespace crash {
namespace {

// A menu row's arguments: row, text, frame, x and y offsets, mode. The offset is the engine's 24.8 world unit.
constexpr std::uint32_t kRowYArgument = 4;
constexpr std::uint32_t kRowOffScreen = 0x600000u;

} // namespace

std::uint32_t entryItem(Core &core, std::uint32_t entry, std::uint32_t item) {
  return core.mem_r32(entry + 0x10u + item * 4u);
}

std::uint32_t residentEntry(Core &core, const FrontEndFacts &facts, std::uint32_t eid) {
  const std::optional<std::uint32_t> record = completeGuestCall(core, "crash::residentEntry", facts.lookupEid, eid);
  if (!record) {
    return 0u;
  }
  const std::uint32_t entry = core.mem_r32(*record);
  return (entry & 1u) == 0u ? entry : 0u;
}

void TitleObjects::registerOverrides(Game &game, const FrontEndFacts &facts) {
  psx::cpu::installNativeOverride(game.core, facts.objSpawn, "crash::TitleObjects::spawn", spawn);
}

void TitleObjects::spawn(Core *host) {
  Core &core = *host;
  const FrontEndFacts &facts = *titleFacts(core).frontEnd;
  const std::uint32_t link = core.r[31];
  const std::uint32_t parent = core.r[4];
  const std::uint32_t type = core.r[5];
  const std::uint32_t requested = core.r[6];
  const std::uint32_t arguments = core.mem_r32(core.r[29] + 16u);
  const std::uint32_t argumentCount = core.r[7];
  const bool menuRow = type == facts.dispCType && requested == facts.menuRowSubtype;
  if (menuRow && core.game->nobodyPlays && argumentCount > kRowYArgument) {
    core.mem_w32(arguments + kRowYArgument * 4u, kRowOffScreen);
  }
  // The executable's first open can read the disc past the turn; that object is spawned unwatched.
  if (!psx::cpu::callOriginalOrPropagate(core, facts.objSpawn)) {
    return;
  }
  core.r[31] = link;
  const std::uint32_t object = core.r[2];
  if (core.writeRollback.armed() || (object >> 28) != 0x8u) {
    return;
  }
  FrontEnd &frontEnd = session(core).frontEnd();
  MenuContinue &menu = frontEnd.menuContinue;
  const std::uint32_t argument = argumentCount != 0u ? core.mem_r32(arguments) : 0u;
  if (menuRow) {
    menu.rowSpawned(core, parent, argument);
    core.r[2] = object;
    return;
  }
  const std::uint32_t entry = core.mem_r32(object + kObjectEntry);
  const std::uint32_t eid = core.mem_r32(entry + kEntryEid);
  if (eid == facts.titOC) {
    LogoSkip::spawned(core, facts, entry);
    menu.titleSpawned(core, object, requested);
    frontEnd.menuUp = requested == facts.menuSubtype;
    frontEnd.logoUp = std::ranges::find(facts.logoSubtypes, requested) != facts.logoSubtypes.end();
  } else if (eid == facts.intOC) {
    LogoSkip::spawned(core, facts, entry);
  } else if (eid == facts.gamOC) {
    menu.requestSpawned(core, requested, argument);
    frontEnd.menuUp = frontEnd.menuUp && requested != facts.requestSubtype;
  } else if (eid == facts.cardC) {
    SaveScreens::spawned(core, facts, entry);
  } else if (eid == facts.dispC) {
    const std::uint32_t code = entryItem(core, entry, kCodeItem);
    if (patchState(core, code, facts.boxTotalCode) == PatchState::Original) {
      writePatch(core, code, facts.boxTotalCode, true);
    }
  }
  core.r[2] = object;
}

} // namespace crash
