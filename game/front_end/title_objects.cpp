#include "front_end/title_objects.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/logo_skip.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/runtime.h"
#include "runtime/session.h"

namespace crash {

std::uint32_t entryItem(Core &core, std::uint32_t entry, std::uint32_t item) {
  return core.mem_r32(entry + 0x10u + item * 4u);
}

std::uint32_t residentEntry(Core &core, const FrontEndFacts &facts, std::uint32_t eid) {
  const std::uint32_t record = psx::cpu::callGuestNowResult(core, "crash::residentEntry", facts.lookupEid, eid);
  const std::uint32_t entry = core.mem_r32(record);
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
  // The executable's first open can read the disc past the turn; that object is spawned unwatched.
  if (!psx::cpu::callOriginalOrPropagate(core, facts.objSpawn)) {
    return;
  }
  core.r[31] = link;
  const std::uint32_t object = core.r[2];
  if (core.writeRollback.armed() || (object >> 28) != 0x8u) {
    return;
  }
  MenuContinue &menu = session(core).frontEnd().menuContinue;
  const std::uint32_t argument = argumentCount != 0u ? core.mem_r32(arguments) : 0u;
  if (type == facts.dispCType && requested == facts.menuRowSubtype) {
    menu.rowSpawned(core, parent, argument);
    core.r[2] = object;
    return;
  }
  const std::uint32_t entry = core.mem_r32(object + kObjectEntry);
  const std::uint32_t eid = core.mem_r32(entry + kEntryEid);
  if (eid == facts.titOC) {
    LogoSkip::titleSpawned(core, facts, entry);
    menu.titleSpawned(core, object, requested);
  } else if (eid == facts.gamOC) {
    menu.requestSpawned(core, requested, argument);
  }
  core.r[2] = object;
}

} // namespace crash
