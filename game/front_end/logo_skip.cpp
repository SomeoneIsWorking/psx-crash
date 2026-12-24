#include "front_end/logo_skip.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/title_objects.h"
#include "runtime/warn_once.h"

#include <lucent/log.h>

#include <string>

namespace crash {

void LogoSkip::titleSpawned(Core &core, const FrontEndFacts &facts, std::uint32_t entry) {
  const std::uint32_t code = entryItem(core, entry, kCodeItem);
  const std::string tag = std::string(facts.tag) + "-start";
  switch (patchState(core, code, facts.logoHolds)) {
  case PatchState::Patched:
    return;
  case PatchState::Original:
    writePatch(core, code, facts.logoHolds, true);
    lucent::info(tag, "Start leaves the boot logos at once");
    return;
  case PatchState::Other:
    warnOnce(tag, "the TitOC entry at 0x{:08X} does not hold the logo holds: Start skips no logo", entry);
    return;
  }
}

} // namespace crash
