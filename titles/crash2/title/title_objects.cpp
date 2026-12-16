#include "crash2/title/title_objects.h"

#include "core.h"
#include "crash2/entry/session.h"
#include "crash2/title/logo_skip.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"

namespace crash2::title {

std::uint32_t entryItem(Core &core, std::uint32_t entry, std::uint32_t item) {
  return core.mem_r32(entry + 0x10u + item * 4u);
}

std::uint32_t residentEntry(Core &core, std::uint32_t eid) {
  const std::uint32_t record = psx::cpu::callGuestNowResult(core, "crash2::title::residentEntry", kLookupEid, eid);
  const std::uint32_t entry = core.mem_r32(record);
  return (entry & 1u) == 0u ? entry : 0u;
}

void TitleObjects::registerOverrides(Game &game) {
  psx::cpu::installNativeOverride(game.core, kObjSpawn, "crash2::TitleObjects::spawn", spawn);
}

void TitleObjects::spawn(Core *host) {
  Core &core = *host;
  const std::uint32_t link = core.r[31];
  const std::uint32_t parent = core.r[4];
  const std::uint32_t type = core.r[5];
  const std::uint32_t requested = core.r[6];
  const std::uint32_t arguments = core.mem_r32(core.r[29] + 16u);
  const std::uint32_t argumentCount = core.r[7];
  // The executable's first open can read the disc past the turn; that object is spawned unwatched.
  if (!psx::cpu::callOriginalOrPropagate(core, kObjSpawn)) {
    return;
  }
  core.r[31] = link;
  const std::uint32_t object = core.r[2];
  if (core.writeRollback.armed() || (object >> 28) != 0x8u) {
    return;
  }
  const std::uint32_t argument = argumentCount != 0u ? core.mem_r32(arguments) : 0u;
  if (type == kDispCType && requested == kMenuRowSubtype) {
    session(core).menuContinue.rowSpawned(core, parent, argument);
    core.r[2] = object;
    return;
  }
  const std::uint32_t entry = core.mem_r32(object + kObjectEntry);
  const std::uint32_t eid = core.mem_r32(entry + kEntryEid);
  const std::uint32_t subtype = core.mem_r32(object + kObjectSubtype);
  if (eid == kTitOC) {
    LogoSkip::titleSpawned(core, entry);
    session(core).menuContinue.titleSpawned(core, object, subtype);
  } else if (eid == kGamOC) {
    session(core).menuContinue.requestSpawned(core, subtype, argument);
  }
  core.r[2] = object;
}

} // namespace crash2::title
