#pragma once

#include "execution_exit.h"
#include "frame/frame_cut.h"
#include "frame/frame_program.h"
#include "frame/scene_warp.h"
#include "game_runtime.h"
#include "load/load_removal.h"

#include <cstdint>
#include <functional>
#include <optional>

class Game;

namespace crash {

// One host frame of a Crash title: guest turns to the measured display waits and the loop's transition, each wait's
// fields delivered on the guest clock at the wait (its VBlanks taken there), then the presentation commit.
class FrameDriver : public psx::game::FrameDriver {
public:
  using ExecuteSlice = std::function<psx::cpu::ExecutionResult(Core &, std::uint32_t)>;

  // `execute` runs one guest turn; the product passes `executeHostTurn`.
  FrameDriver(
      Game &game, FrameCut &frameCut, const FrameProgram &program, std::uint32_t vsyncEntry, ExecuteSlice execute);

  // Runs the guest from `address` until a typed boundary or the turn's budget ends.
  static psx::cpu::ExecutionResult executeHostTurn(Core &core, std::uint32_t address);

  void stepFrame(Core &core, std::uint32_t frame) override;
  psx::cpu::ExecutionResult runGuestToBoundary(Core &core, std::uint32_t entry, const ExecuteSlice &execute);

  static void installOverrides(Game &game, const FrameProgram &program);

  // Arms a scene arrival; the next frame raises it through the guest's own scene request.
  std::string armWarp(Core &core, std::uint32_t scene);
  // Arms a re-entry of the current scene at spawn point `spawn`.
  std::string armSpawn(Core &core, std::uint32_t spawn);
  [[nodiscard]] const FrameProgram &program() const {
    return program_;
  }
  // Between two iterations of the game loop, no scene load running or asked for.
  [[nodiscard]] bool betweenIterations(Core &core) const;
  // A warp is legal once the game loop is running.
  [[nodiscard]] bool warpAllowed() const {
    return enteredCoreLoop_;
  }

  // What the guest's next frames depend on outside guest RAM: the CNT2 clock and where the next frame resumes. A
  // machine save state carries it (FrameState).
  struct Clock {
    std::uint64_t nextRootCounterTick{};
    std::uint64_t rootCounterPeriod{};
    bool rootCounterConfigured{};
    bool rootCounterRunning{};
    bool enteredCoreLoop{};
    std::optional<std::uint32_t> resumePc;
  };
  [[nodiscard]] Clock clock() const;
  void restoreClock(const Clock &clock);

  // What a guest frame boundary is: a VSync call in GpuUpdate or in the loading swap, the loader's VBlank-counter
  // poll, or the loop transition override (which stamps the VSync leaf entry).
  // A `FieldPause` is a guest VSync(n) anywhere else: the memory card code sits out 20 or 60 fields around its file
  // calls, Crash 3's from an overlay. `Unmeasured`, a stop at no VSync call, takes one field and goes on.
  enum class Boundary : std::uint8_t { Unmeasured, GpuUpdateWait, LoadingSwapWait, LoaderPoll, FieldPause, Transition };

  [[nodiscard]] static constexpr Boundary classifyBoundary(std::uint32_t guestPc,
                                                           std::uint32_t returnAddress,
                                                           std::uint32_t vsyncLeaf,
                                                           const FrameProgram &program) noexcept {
    const auto returnsTo = [&](std::uint32_t site) {
      return guestPc == site && returnAddress == site;
    };
    if (returnsTo(program.afterFirstVSync) || returnsTo(program.afterVSync)) {
      return Boundary::GpuUpdateWait;
    }
    if (program.loadingSwap && returnsTo(program.loadingSwap->afterVSync)) {
      return Boundary::LoadingSwapWait;
    }
    if (program.loaderPoll && returnsTo(program.loaderPoll->afterService)) {
      return Boundary::LoaderPoll;
    }
    if (guestPc == vsyncLeaf && returnAddress == program.transitionReturn) {
      return Boundary::Transition;
    }
    if (guestPc == returnAddress) {
      return Boundary::FieldPause;
    }
    return Boundary::Unmeasured;
  }

protected:
  // Publishes the host pad where the title reads it, before the frame's guest turn. libpad buffers are
  // filled through `Runtime::deliverPad`; a title that reads a word of its own overrides this.
  virtual void publishInput(Core &core);

  Game &game() {
    return game_;
  }

private:
  static void finishFrameIteration(Core *core);
  static void setRootCounterSuper(Core *core);
  static void startRootCounterSuper(Core *core);
  static void stopRootCounterSuper(Core *core);
  static void loaderServiceSuper(Core *core);

  // The loader's poll ends the host frame once this frame has shown a loading picture, or when it waits for the
  // next VBlank.
  [[nodiscard]] bool loaderPollEndsFrame(Core &core) const;

  // A guest VSync(requested): to the next VBlank past the field edges the guest clock already crossed, and at least
  // `requested` fields.
  void deliverWaitFields(Core &core, std::uint32_t requested = 0u);
  void deliverField(Core &core);
  // The frame ends with its load frame's one displayed field, or none while the loader polls its loading screen.
  void presentFrame(Core &core, bool loaderPolled);
  void deliverDisplayWait(Core &core, Boundary wait);
  [[nodiscard]] bool limiterSkippedWaits(Core &core) const;
  void deliverSkippedWaits(Core &core, std::uint32_t frame);
  void serviceRootCounter(Core &core, std::uint64_t throughCpuTick);
  void resetRootCounterClock(const Core &core);
  // The load census readout (PSXPORT_DEBUG=crashload): a line per host frame whose scene, request or fields moved.
  void traceLoad(Core &core, std::uint32_t frame);

  Game &game_;
  FrameCut &frameCut_;
  const FrameProgram &program_;
  std::uint32_t vsyncEntry_;
  ExecuteSlice execute_;
  std::uint32_t completedFrames_{};
  // The host numbers steps from its own base (the title host starts at 1), so only consecutiveness is checked.
  std::uint32_t lastHostFrame_{};
  std::uint32_t deliveredFields_{};
  std::uint32_t displayedFields_{};
  std::uint32_t shownFields_{};
  std::uint64_t shownTotal_{};
  bool loaderPolled_{};
  LoadRemoval loadRemoval_;
  // Display waits each source made this frame.
  std::uint32_t gpuUpdateWaits_{};
  std::uint32_t loadingSwapWaits_{};
  std::uint64_t totalFields_{};
  std::uint32_t tracedScene_{0xDEADu};
  std::uint32_t tracedRequest_{0xDEADu};
  std::uint32_t tracedWindow_{};
  std::uint32_t tracedFields_{0xDEADu};
  std::uint64_t nextRootCounterTick_{};
  // CPU ticks between CNT2 targets, from the title's SetRCnt.
  std::uint64_t rootCounterPeriod_{};
  bool enteredCoreLoop_{};
  bool rootCounterConfigured_{};
  bool rootCounterRunning_{};
  bool frameCompleted_{};
  // Set when a host frame ended inside the loader's poll; the next frame resumes there.
  std::optional<std::uint32_t> resumePc_;
  SceneWarp warp_;
};

} // namespace crash
