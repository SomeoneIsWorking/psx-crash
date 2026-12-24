#include "front_end/options_row.h"

#include "core.h"
#include "front_end/front_end_facts.h"
#include "front_end/title_objects.h"
#include "game.h"
#include "guest_abi.h"
#include "native_dispatch.h"
#include "runtime/runtime.h"

#include <lucent/log.h>

namespace crash {
namespace {

bool leavesForOptions(Core &core, const FrontEndFacts &facts, std::uint32_t object, std::uint32_t state) {
  return state == facts.optionsState && core.mem_r32(object + kObjectState) == facts.pauseRowsState &&
         core.mem_r32(core.mem_r32(object + kObjectEntry) + kEntryEid) == facts.dispC;
}

} // namespace

void OptionsRow::registerOverrides(Game &game, const FrontEndFacts &facts) {
  psx::cpu::installNativeOverride(game.core, facts.changeState, "crash::OptionsRow::changeState", changeState);
}

void OptionsRow::changeState(Core *host) {
  Core &core = *host;
  const FrontEndFacts &facts = *titleFacts(core).frontEnd;
  if (!core.writeRollback.armed() && leavesForOptions(core, facts, core.r[psx::cpu::kA0], core.r[psx::cpu::kA1])) {
    core.game->rml_overlay.setVisible(true);
    lucent::info(facts.tag, "OPTIONS opens the port's menu");
    core.r[psx::cpu::kA1] = facts.pauseRowsState;
  }
  const std::uint32_t link = core.r[psx::cpu::kRa];
  if (psx::cpu::callOriginalOrPropagate(core, facts.changeState)) {
    core.r[psx::cpu::kRa] = link;
  }
}

} // namespace crash
