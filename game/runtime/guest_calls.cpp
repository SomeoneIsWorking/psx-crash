#include "runtime/guest_calls.h"

#include "execution_control.h"
#include "execution_exit.h"
#include "native_dispatch.h"
#include "runtime/warn_once.h"

#include <cstdlib>
#include <lucent/log.h>
#include <utility>

namespace crash {
namespace {

using psx::cpu::ExecutionBudget;
using psx::cpu::ExecutionExitReason;
using psx::cpu::ExecutionResult;

// A second of guest time: past any drawing or bookkeeping call, short of a hang.
constexpr std::uint32_t kMostTurns = 60;

// `result` and the turns after it, until something other than a turn's end stops the call.
template <typename Resume> ExecutionResult runOn(Core &core, ExecutionResult result, const Resume &resume) {
  // A replay's run cannot suspend, and its one budget is that second.
  const std::uint32_t turns = core.executionControl().unsuspendable() ? 1u : kMostTurns;
  for (std::uint32_t turn = 1; turn < turns && result.reason == ExecutionExitReason::BudgetExhausted; ++turn) {
    const std::uint64_t before = result.cycles;
    lucent::debug("crashcall", "a call outlasts turn {} at 0x{:08X} after {} cycles", turn, result.guestPc, before);
    result = resume(result.guestPc);
    result.cycles += before;
  }
  return result;
}

} // namespace

bool completeOriginal(Core &core, std::uint32_t entry) {
  const std::optional<psx::cpu::ImageIdentity> image = core.imageCatalog().resolve(entry);
  if (!image) {
    return psx::cpu::callOriginalOrPropagate(core, entry);
  }
  const psx::cpu::NativeKey key{*image, entry};
  const std::uint32_t returnPc = core.r[psx::cpu::kRa];
  return psx::cpu::completeOrPropagate(
      core,
      runOn(core, psx::cpu::callOriginal(core, key, ExecutionBudget::currentTurn(core)), [&](std::uint32_t resumePc) {
        return psx::cpu::resumeOriginal(core, key, resumePc, returnPc, ExecutionBudget::currentTurn(core));
      }));
}

std::optional<std::uint32_t> completeGuestCall(Core &core, std::string_view owner, psx::cpu::GuestCallSite call) {
  const R3000 entered = static_cast<const R3000 &>(core);
  core.r[psx::cpu::kRa] = call.returnPc;
  const ExecutionResult result =
      runOn(core,
            psx::cpu::dispatchGuest(core, call.entry, ExecutionBudget::currentTurn(core), owner),
            [&](std::uint32_t resumePc) {
              return psx::cpu::resumeGuestToReturn(core, call, resumePc, ExecutionBudget::currentTurn(core));
            });
  if (result.returned()) {
    return core.r[psx::cpu::kV0];
  }
  if (result.reason == ExecutionExitReason::Fault) {
    psx::cpu::requireGuestReturn(result, owner);
    std::abort();
  }
  warnOnce("crash-call",
           "{} gives up its call of 0x{:08X}: {} at 0x{:08X} after {} cycles {}",
           owner,
           call.entry,
           psx::cpu::executionExitName(result.reason),
           result.guestPc,
           result.cycles,
           result.detail);
  static_cast<R3000 &>(core) = entered;
  return std::nullopt;
}

} // namespace crash
