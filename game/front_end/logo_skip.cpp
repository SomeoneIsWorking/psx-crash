#include "front_end/logo_skip.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/title_objects.h"
#include "runtime/warn_once.h"

#include <lucent/log.h>

#include <string>

namespace crash {

void LogoSkip::spawned(Core &core, const FrontEndFacts &facts, std::uint32_t entry) {
  const bool opening = core.mem_r32(entry + kEntryEid) == facts.intOC;
  const std::span<const WordPatch> holds = opening ? facts.openingHold : facts.logoHolds;
  const std::uint32_t code = entryItem(core, entry, kCodeItem);
  const std::string tag = std::string(facts.tag) + "-start";
  switch (patchState(core, code, holds)) {
  case PatchState::Patched:
    return;
  case PatchState::Original:
    writePatch(core, code, holds, true);
    lucent::info(tag, "a press leaves the {} at once", opening ? "opening film" : "boot logos");
    return;
  case PatchState::Other:
    warnOnce(tag, "the entry at 0x{:08X} does not have the {} hold", entry, opening ? "opening film's" : "logos'");
    return;
  }
}

} // namespace crash
