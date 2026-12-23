#include "frame/frame_driver.h"

#include "core.h"
#include "emulated_time.h"
#include "execution_control.h"
#include "field_rate.h"
#include "game.h"
#include "gpu_perf.h"
#include "guest_call.h"
#include "logic_frame.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/session.h"

#include <cstdlib>
#include <limits>
#include <lucent/log.h>
#include <utility>

namespace crash {
namespace {

constexpr lucent::Channel kLoadChannel{"crashload"};
// Frames traced after the scene or request word moves.
constexpr std::uint32_t kTraceWindowFrames = 4;
constexpr std::uint32_t kRootCounterSpec = 0xF2000002u;
// CNT2 counts the system clock divided by eight.
constexpr std::uint64_t kRootCounterClockDivider = 8u;

} // namespace

psx::cpu::ExecutionResult FrameDriver::executeHostTurn(Core &core, std::uint32_t address) {
  return psx::cpu::dispatchGuestUntilExitNow(core, address);
}

FrameDriver::FrameDriver(
    Game &game, FrameCut &frameCut, const FrameProgram &program, std::uint32_t vsyncEntry, ExecuteSlice execute)
    : game_(game), frameCut_(frameCut), program_(program), vsyncEntry_(vsyncEntry), execute_(std::move(execute)) {
  frameCut_.reset();
}

void FrameDriver::installOverrides(Game &game, const FrameProgram &program) {
  const struct Binding {
    std::uint32_t address;
    psx::cpu::NativeFunction function;
    const char *owner;
  } bindings[]{
      {program.transition.begin, finishFrameIteration, "CoreLoop transition"},
      {program.setRootCounter, setRootCounterSuper, "SetRCnt"},
      {program.startRootCounter, startRootCounterSuper, "StartRCnt"},
      {program.stopRootCounter, stopRootCounterSuper, "StopRCnt"},
  };
  for (const Binding &binding : bindings) {
    psx::cpu::installNativeOverride(game.core, binding.address, binding.owner, binding.function);
  }
  if (program.loaderPoll) {
    psx::cpu::installNativeOverride(game.core, program.loaderPoll->service, "loader poll", loaderServiceSuper);
  }
}

void FrameDriver::publishInput(Core &) {}

std::string FrameDriver::armWarp(Core &core, std::uint32_t scene) {
  return warp_.arm(scene, core, program_);
}

std::string FrameDriver::armSpawn(Core &core, std::uint32_t spawn) {
  return warp_.armSpawn(spawn, core, program_);
}

void FrameDriver::callOriginal(Core &core, std::uint32_t address) {
  psx::cpu::callOriginalToReturn(core, address, psx::cpu::ExecutionBudget::currentTurn(core), "original call");
}

FrameDriver::Clock FrameDriver::clock() const {
  return {.nextRootCounterTick = nextRootCounterTick_,
          .rootCounterPeriod = rootCounterPeriod_,
          .rootCounterConfigured = rootCounterConfigured_,
          .rootCounterRunning = rootCounterRunning_,
          .enteredCoreLoop = enteredCoreLoop_,
          .resumePc = resumePc_};
}

void FrameDriver::restoreClock(const Clock &clock) {
  nextRootCounterTick_ = clock.nextRootCounterTick;
  rootCounterPeriod_ = clock.rootCounterPeriod;
  rootCounterConfigured_ = clock.rootCounterConfigured;
  rootCounterRunning_ = clock.rootCounterRunning;
  enteredCoreLoop_ = clock.enteredCoreLoop;
  resumePc_ = clock.resumePc;
}

void FrameDriver::resetRootCounterClock(const Core &core) {
  nextRootCounterTick_ = core.game->timing.emulatedCpuTicks() + rootCounterPeriod_;
}

void FrameDriver::serviceRootCounter(Core &core, std::uint64_t throughCpuTick) {
  if (!rootCounterConfigured_ || !rootCounterRunning_) {
    return;
  }
  while (nextRootCounterTick_ <= throughCpuTick) {
    const R3000 interrupted = static_cast<const R3000 &>(core);
    psx::cpu::dispatchGuestToReturn(
        core, program_.rootCounterIncrement, psx::cpu::ExecutionBudget::currentTurn(core), "root-counter callback");
    static_cast<R3000 &>(core) = interrupted;
    nextRootCounterTick_ += rootCounterPeriod_;
  }
}

void FrameDriver::setRootCounterSuper(Core *core) {
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  const std::uint32_t spec = core->r[4];
  const std::uint32_t target = core->r[5];
  driver.callOriginal(*core, driver.program_.setRootCounter);
  if (spec == kRootCounterSpec && target != 0u) {
    driver.rootCounterConfigured_ = true;
    driver.rootCounterPeriod_ = kRootCounterClockDivider * target;
    driver.resetRootCounterClock(*core);
  }
}

void FrameDriver::startRootCounterSuper(Core *core) {
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  const std::uint32_t spec = core->r[4];
  driver.callOriginal(*core, driver.program_.startRootCounter);
  if (spec == kRootCounterSpec) {
    if (!driver.rootCounterConfigured_) {
      lucent::error("crash-frame", "StartRCnt(CNT2) preceded the measured SetRCnt(CNT2) setup");
      std::abort();
    }
    driver.rootCounterRunning_ = true;
    driver.resetRootCounterClock(*core);
  }
}

void FrameDriver::stopRootCounterSuper(Core *core) {
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  const std::uint32_t spec = core->r[4];
  if (spec == kRootCounterSpec) {
    driver.serviceRootCounter(*core, core->game->timing.emulatedCpuTicks());
    driver.rootCounterRunning_ = false;
  }
  driver.callOriginal(*core, driver.program_.stopRootCounter);
}

bool FrameDriver::loaderPollEndsFrame(Core &core) const {
  if (static_cast<std::int32_t>(core.mem_r32(program_.loaderPoll->loadingFrames)) < 0) {
    return false;
  }
  const FrameLimiter &limiter = *program_.limiter;
  const std::uint32_t stamp = core.mem_r32(core.mem_r32(limiter.displayedFrame) + limiter.stampOffset);
  return deliveredFields_ != 0 || core.mem_r32(limiter.vblankCounter) == stamp;
}

void FrameDriver::loaderServiceSuper(Core *core) {
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  const std::uint32_t returnAddress = core->r[31];
  if (!psx::cpu::callOriginalOrPropagate(*core, driver.program_.loaderPoll->service)) {
    return;
  }
  if (returnAddress == driver.program_.loaderPoll->afterService && driver.loaderPollEndsFrame(*core)) {
    psx::cpu::requestExecutionExit(*core, psx::cpu::ExecutionExitReason::FrameBoundary);
  }
}

void FrameDriver::deliverField(Core &core) {
  // The memory card screens stop CNT2 (StopRCnt) and keep drawing on VSync; only a field before its setup is wrong.
  if (!rootCounterConfigured_) {
    lucent::error("crash-frame", "a display field was delivered before CNT2 was configured");
    std::abort();
  }
  if (!game_.timing.advanceDisplayFields({1, 1}, psx::frame::fieldRateMilliHz(game_.timing.displayFieldRate()))) {
    lucent::error("crash-frame", "the display clock refused a field");
    std::abort();
  }
  ++deliveredFields_;
  const bool displayed = !loadRemoval_.loading(core, program_);
  displayedFields_ += displayed ? 1u : 0u;
  serviceRootCounter(core, game_.timing.emulatedCpuTicks());
  // The guest takes the VBlank in its wait, before the code after the wait reads what the callbacks counted.
  if (core.irqPendingEnabled(IRQ_BIT_VBLANK)) {
    game_.hle.irqPoll(&core);
  }
  game_.spu_audio.frame(displayed);
}

void FrameDriver::deliverWaitFields(Core &core, std::uint32_t requested) {
  const std::uint32_t fields = game_.timing.vsyncFields(requested);
  for (std::uint32_t field = 0; field < fields; ++field) {
    deliverField(core);
  }
}

void FrameDriver::deliverDisplayWait(Core &core, Boundary wait) {
  const bool gpuUpdate = wait == Boundary::GpuUpdateWait;
  std::uint32_t &waits = gpuUpdate ? gpuUpdateWaits_ : loadingSwapWaits_;
  // One host frame can hold two GpuUpdates: the loader's last loading picture and the loaded level's first one.
  if (gpuUpdate && core.r[31] == program_.afterFirstVSync) {
    waits = 0;
  }
  // GpuUpdate waits at most twice; the loader's loading picture swaps both buffers.
  if (waits >= 2) {
    lucent::error("crash-frame",
                  "one retail {} waited more than its measured two times",
                  gpuUpdate ? "GpuUpdate" : "loading swap");
    std::abort();
  }
  ++waits;
  const std::uint32_t before = deliveredFields_;
  deliverWaitFields(core);
  lucent::debug(kLoadChannel,
                "wait {} delivered {} fields, ra 0x{:08X}",
                gpuUpdate ? "gpu" : "swap",
                deliveredFields_ - before,
                core.r[31]);
}

bool FrameDriver::limiterSkippedWaits(Core &core) const {
  if (!program_.limiter) {
    return false;
  }
  const FrameLimiter &limiter = *program_.limiter;
  const std::uint32_t stamp = core.mem_r32(core.mem_r32(limiter.displayedFrame) + limiter.stampOffset);
  return core.mem_r32(limiter.vblankCounter) - stamp >= limiter.skipAfterFields;
}

void FrameDriver::deliverSkippedWaits(Core &core, std::uint32_t frame) {
  if (!limiterSkippedWaits(core)) {
    lucent::error(
        "crash-frame", "frame {} reached the loop transition with no display wait and no measured limiter skip", frame);
    std::abort();
  }
  // The picture shows at the first VBlank at or after the swap; the fields up to it belong to this frame.
  deliverWaitFields(core);
}

void FrameDriver::finishFrameIteration(Core *core) {
  FrameDriver &driver = core->game->frameDriverAs<FrameDriver>();
  if (core->r[31] != driver.program_.transitionReturn) {
    lucent::error("crash-frame",
                  "loop transition reached with ra=0x{:08X}; expected the retail return 0x{:08X}",
                  core->r[31],
                  driver.program_.transitionReturn);
    std::abort();
  }
  driver.frameCompleted_ = true;
  // requestExecutionExit stamps no PC; the address is provenance only, the driver resumes from $r31.
  psx::cpu::requestExecutionExit(
      *core, psx::cpu::ExecutionResult{psx::cpu::ExecutionExitReason::FrameBoundary, driver.vsyncEntry_, 0, {}});
}

psx::cpu::ExecutionResult
FrameDriver::runGuestToBoundary(Core &core, std::uint32_t entry, const ExecuteSlice &execute) {
  std::uint32_t resumePc = entry;
  std::uint64_t consumedCycles = 0;
  while (true) {
    psx::cpu::ExecutionResult result = execute(core, resumePc);
    if (result.cycles > std::numeric_limits<std::uint64_t>::max() - consumedCycles) {
      return {psx::cpu::ExecutionExitReason::Fault, result.guestPc, consumedCycles, "guest cycle count overflow"};
    }
    consumedCycles += result.cycles;
    if (result.reason != psx::cpu::ExecutionExitReason::BudgetExhausted) {
      result.cycles = consumedCycles;
      return result;
    }
    if (result.cycles == 0u) {
      return {psx::cpu::ExecutionExitReason::Fault,
              result.guestPc,
              consumedCycles,
              "guest turn exhausted its budget without advancing guest cycles"};
    }
    serviceRootCounter(core, game_.timing.emulatedCpuTicks());
    resumePc = result.guestPc;
  }
}

void FrameDriver::traceLoad(Core &core, std::uint32_t frame) {
  if (!kLoadChannel) {
    return;
  }
  totalFields_ += deliveredFields_;
  shownTotal_ += shownFields_;
  const std::uint32_t scene = core.mem_r32(program_.sceneIdAddress);
  const std::uint32_t request = core.mem_r32(program_.sceneRequestAddress);
  if (scene != tracedScene_ || request != tracedRequest_ || deliveredFields_ != tracedFields_) {
    tracedWindow_ = kTraceWindowFrames;
  } else if (tracedWindow_ == 0u) {
    return;
  } else {
    --tracedWindow_;
  }
  tracedScene_ = scene;
  tracedRequest_ = request;
  tracedFields_ = deliveredFields_;
  lucent::debug(kLoadChannel,
                "frame {} fields {} shown {} total {} shown_total {} scene 0x{:X} request 0x{:X} waits gpu {} swap {}",
                frame,
                deliveredFields_,
                shownFields_,
                totalFields_,
                shownTotal_,
                scene,
                request,
                gpuUpdateWaits_,
                loadingSwapWaits_);
}

void FrameDriver::presentFrame(Core &core, bool loaderPolled) {
  const bool loadFrame = loadRemoval_.loading(core, program_);
  shownFields_ = loadFrame ? (loaderPolled ? 0u : 1u) : deliveredFields_;
  if (loadFrame && loaderPolled) {
    game_.presentation.commitUnpresented();
    return;
  }
  frameCut_.observe(core);
  game_.perf.phaseBegin(GpuPerf::Phase::Present);
  game_.presentation.commit(&core, static_cast<int>(shownFields_));
  game_.perf.phaseEnd(GpuPerf::Phase::Present);
}

void FrameDriver::stepFrame(Core &core, std::uint32_t frame) {
  if (&core != &game_.core || core.game != &game_) {
    lucent::error("crash-frame", "the frame driver was asked to step a different Game/Core");
    std::abort();
  }
  if (completedFrames_ != 0 && frame != lastHostFrame_ + 1) {
    lucent::error("crash-frame", "non-sequential frame {} requested after host frame {}", frame, lastHostFrame_);
    std::abort();
  }
  lastHostFrame_ = frame;

  serviceRootCounter(core, game_.timing.emulatedCpuTicks());
  game_.timing.frameTick();
  game_.perf.frameBegin();
  psx::frame::LogicFrame::begin(game_, completedFrames_);
  publishInput(core);
  warp_.apply(core, program_);
  if (!resumePc_ && enteredCoreLoop_) {
    session(core).frontEndFrame(core);
    session(core).spareLife.frameStart(core);
  }
  loadRemoval_.frameBegin(core, program_, resumePc_.has_value(), !enteredCoreLoop_);
  game_.perf.markPre();
  deliveredFields_ = 0;
  displayedFields_ = 0;
  loaderPolled_ = false;
  gpuUpdateWaits_ = 0;
  loadingSwapWaits_ = 0;
  frameCompleted_ = false;

  game_.perf.phaseBegin(GpuPerf::Phase::GameLogic);
  psx::cpu::ExecutionResult result;
  if (resumePc_) {
    result = runGuestToBoundary(core, *std::exchange(resumePc_, std::nullopt), execute_);
  } else if (!enteredCoreLoop_) {
    core.r[4] = program_.initialScene;
    result = runGuestToBoundary(core, program_.coreLoop.begin, execute_);
    enteredCoreLoop_ = true;
  } else {
    result = runGuestToBoundary(core, program_.iteration.begin, execute_);
  }
  while (!frameCompleted_ && result.reason == psx::cpu::ExecutionExitReason::FrameBoundary) {
    const Boundary boundary =
        classifyBoundary(result.guestPc, core.r[31], core.r[psx::cpu::kA0], vsyncEntry_, program_);
    if (boundary == Boundary::LoaderPoll) {
      if (deliveredFields_ == 0) {
        deliverWaitFields(core);
      }
      resumePc_ = core.r[31];
      loaderPolled_ = true;
      frameCompleted_ = true;
      break;
    }
    if (boundary == Boundary::FieldPause) {
      const std::uint32_t resume = core.r[31];
      deliverWaitFields(core, core.r[psx::cpu::kA0]);
      result = runGuestToBoundary(core, resume, execute_);
      continue;
    }
    if (boundary != Boundary::GpuUpdateWait && boundary != Boundary::LoadingSwapWait) {
      lucent::error("crash-frame",
                    "frame {} reached an unexpected boundary at 0x{:08X} with ra=0x{:08X}; the measured "
                    "display waits are the guest's own VSync calls returning to 0x{:08X}/0x{:08X} or to the "
                    "loading swap's 0x{:08X}, or the transition override returning to 0x{:08X} stamping 0x{:08X}",
                    frame,
                    result.guestPc,
                    core.r[31],
                    program_.afterFirstVSync,
                    program_.afterVSync,
                    program_.loadingSwap ? program_.loadingSwap->afterVSync : 0u,
                    program_.transitionReturn,
                    vsyncEntry_);
      std::abort();
    }
    const std::uint32_t continuation = core.r[31];
    deliverDisplayWait(core, boundary);
    result = runGuestToBoundary(core, continuation, execute_);
  }
  if (!frameCompleted_ || result.reason != psx::cpu::ExecutionExitReason::FrameBoundary) {
    lucent::error("crash-frame",
                  "frame {} left guest execution at 0x{:08X} with {} after {} cycles ({}); "
                  "expected the measured frame boundary",
                  frame,
                  result.guestPc,
                  psx::cpu::executionExitName(result.reason),
                  result.cycles,
                  result.detail);
    std::abort();
  }

  if (core.mem_r32(program_.doneAddress) != 0) {
    lucent::error("crash-frame",
                  "the title requested CoreLoop exit after frame {}; its measured two-GpuUpdate drain/NSKill "
                  "transition is not yet extracted into host turns",
                  frame);
    std::abort();
  }
  if (deliveredFields_ == 0) {
    deliverSkippedWaits(core, frame);
  }
  game_.perf.phaseEnd(GpuPerf::Phase::GameLogic);
  presentFrame(core, loaderPolled_);
  traceLoad(core, frame);
  ++completedFrames_;
  game_.perf.frameEnd();
}

} // namespace crash
