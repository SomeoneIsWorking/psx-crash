#include "boot/gpu_watchdog.h"

#include "core.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/runtime.h"

#include <cstdlib>
#include <lucent/log.h>

namespace crash::gpu_watchdog {
namespace {

constexpr std::uint32_t kDisplayTimeoutFields = 240u;
constexpr std::uint32_t kPollLimit = 0xF0000u;

// Return addresses inside the retail check body, from its entry.
constexpr std::uint32_t kFirstLogReturn = 0xA0u;
constexpr std::uint32_t kSecondLogReturn = 0xCCu;
constexpr std::uint32_t kEnterCriticalReturn = 0xD4u;
constexpr std::uint32_t kExitCriticalReturn = 0x150u;

// The overrides are registered only for a title that has the watchdog.
const Program &titleProgram(Core &core) {
  const std::optional<Program> &program = titleFacts(core).gpuWatchdog;
  if (!program) {
    lucent::error("crash-gpu-watchdog", "the GPU watchdog override ran for a title without one");
    std::abort();
  }
  return *program;
}

void startOverride(Core *core) {
  start(*core, titleProgram(*core));
}

void checkOverride(Core *core) {
  check(*core, titleProgram(*core), [](Core *target, std::uint32_t address) {
    psx::cpu::dispatchGuestToReturn(
        *target, address, psx::cpu::ExecutionBudget::currentTurn(*target), "GPU watchdog leaf");
  });
}

} // namespace

void registerOverrides(Core &core, const Program &program) {
  const struct Binding {
    std::uint32_t address;
    psx::cpu::NativeFunction function;
    const char *name;
  } bindings[]{
      {program.start.begin, startOverride, "GPU watchdog start"},
      {program.check.begin, checkOverride, "GPU watchdog check"},
  };
  for (const Binding &binding : bindings) {
    psx::cpu::installNativeOverride(core, binding.address, binding.name, binding.function);
  }
}

void start(Core &core, const Program &program) {
  // Retail uses VSync(-1) only to read the field count; Timing::frameTick owns that counter.
  core.mem_w32(program.deadline, core.game->timing.vblank + kDisplayTimeoutFields);
  core.mem_w32(program.pollCount, 0u);
  core.r[2] = 0u;
}

void check(Core &core, const Program &program, LeafDispatch dispatch) {
  const std::uint32_t pollCount = core.mem_r32(program.pollCount);
  core.mem_w32(program.pollCount, pollCount + 1u);
  const bool displayExpired =
      static_cast<std::int32_t>(core.mem_r32(program.deadline)) < static_cast<std::int32_t>(core.game->timing.vblank);
  if (!displayExpired && pollCount <= kPollLimit) {
    core.r[2] = 0u;
    return;
  }

  if (dispatch == nullptr) {
    lucent::error("crash-gpu-watchdog", "GPU watchdog timeout owner received a null main dispatcher");
    std::abort();
  }

  const std::uint32_t entry = program.check.begin;
  const std::uint32_t incomingStack = core.r[29];
  const std::uint32_t incomingReturn = core.r[31];
  core.r[29] -= 32u;
  core.mem_w32(core.r[29] + 24u, incomingReturn);

  core.r[4] = program.diagnosticFormat;
  core.r[5] = (core.mem_r32(program.queueWrite) - core.mem_r32(program.queueRead)) & 63u;
  core.r[6] = core.mem_r32(core.mem_r32(program.statusPointer));
  core.r[7] = core.mem_r32(core.mem_r32(program.dmaControlPointer));
  core.mem_w32(core.r[29] + 16u, core.mem_r32(core.mem_r32(program.dmaAddressPointer)));
  callLeaf(core, dispatch, {program.log, entry + kFirstLogReturn});

  core.r[4] = program.callbackFormat;
  core.r[5] = core.mem_r32(program.lastCallback);
  core.r[6] = core.mem_r32(program.lastPayload);
  core.r[7] = core.mem_r32(program.lastArgument);
  callLeaf(core, dispatch, {program.log, entry + kSecondLogReturn});

  core.r[4] = 0u;
  callLeaf(core, dispatch, {program.critical, entry + kEnterCriticalReturn});
  core.mem_w32(program.criticalToken, core.r[2]);
  core.mem_w32(program.queueRead, 0u);
  core.mem_w32(program.queueWrite, 0u);
  core.mem_w32(core.mem_r32(program.dmaControlPointer), 0x401u);
  const std::uint32_t dmaPriority = core.mem_r32(program.dmaPriorityPointer);
  core.mem_w32(dmaPriority, core.mem_r32(dmaPriority) | 0x800u);
  const std::uint32_t gpuStatus = core.mem_r32(program.statusPointer);
  core.mem_w32(gpuStatus, 0x02000000u);
  core.mem_w32(gpuStatus, 0x01000000u);
  core.r[4] = core.mem_r32(program.criticalToken);
  callLeaf(core, dispatch, {program.critical, entry + kExitCriticalReturn});

  core.r[2] = 0xFFFFFFFFu;
  core.r[31] = core.mem_r32(core.r[29] + 24u);
  core.r[29] = incomingStack;
}

} // namespace crash::gpu_watchdog
