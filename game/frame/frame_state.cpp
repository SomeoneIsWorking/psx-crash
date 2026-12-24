#include "frame/frame_state.h"

#include "blob_codec.h"
#include "game.h"
#include "runtime/session.h"

namespace crash {

bool FrameState::save(psx::platform::BlobWriter &out, std::string &) const {
  const FrameDriver::Clock clock = game_.frameDriverAs<FrameDriver>().clock();
  out.u64(clock.nextRootCounterTick);
  out.u64(clock.rootCounterPeriod);
  out.boolean(clock.rootCounterConfigured);
  out.boolean(clock.rootCounterRunning);
  out.boolean(clock.enteredCoreLoop);
  out.boolean(clock.resumePc.has_value());
  out.u32(clock.resumePc.value_or(0u));
  return true;
}

bool FrameState::load(psx::platform::BlobReader &in, std::string &error) {
  FrameDriver::Clock clock;
  clock.nextRootCounterTick = in.u64();
  clock.rootCounterPeriod = in.u64();
  clock.rootCounterConfigured = in.boolean();
  clock.rootCounterRunning = in.boolean();
  clock.enteredCoreLoop = in.boolean();
  const bool resumes = in.boolean();
  const std::uint32_t resumePc = in.u32();
  if (!in.ok()) {
    error = "crash.frame: the frame driver's clock is truncated";
    return false;
  }
  if (resumes) {
    clock.resumePc = resumePc;
  }
  staged_ = clock;
  return true;
}

void FrameState::restored(Core &core) {
  game_.frameDriverAs<FrameDriver>().restoreClock(staged_);
  session(core).stateRestored();
}

} // namespace crash
