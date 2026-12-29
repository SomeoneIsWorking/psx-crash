#include "crash1/frame/draw_replay.h"

#include "core.h"
#include "crash1/entry/session.h"
#include "crash1/frame/frame_facts.h"
#include "guest_redraw.h"
#include "native_dispatch.h"
#include "runtime/guest_calls.h"

namespace crash1 {
namespace {

namespace facts = frame_facts;
namespace object = frame_facts::object;

constexpr crash::TrackFacts kTracks{.camera = facts::kCamera,
                                    .objectPool = facts::kObjectPool,
                                    .objectStride = facts::kObjectStride,
                                    .objectCount = facts::kObjectCount,
                                    .player = facts::kPlayer,
                                    .object = {.exec = object::kExec,
                                               .trans = object::kTrans,
                                               .rot = object::kRot,
                                               .scale = object::kScale,
                                               .anim = object::kAnimSeq,
                                               .animFrame = object::kAnimFrame,
                                               .projection = {.offset = object::kStatusB, .mask = object::kOnScreen}},
                                    .blinkStep = facts::kTokenBlinkStep};

void updateObjectsOverride(Core *core) {
  const std::uint32_t returnAddress = core->r[31];
  DrawReplay &replay = session(*core).drawReplay;
  const bool real = returnAddress == facts::kObjectsReturn && !replay.frame().replaying();
  if (real) {
    replay.walk().openPass();
    replay.poses().openPass();
    replay.screen().openPass();
  }
  // An update that outruns its turn is finished by the turns after it; its frame is shown as it is, with no replay.
  if (psx::cpu::callOriginalOrPropagate(*core, facts::kGoolUpdateObjects) && real) {
    replay.poses().closePass();
    // The sample and the replays read the objects as they were drawn; the frame goes on from the walk's end.
    psx::present::GuestRedraw drawn(*core);
    replay.walk().putDrawn(*core, drawn);
    replay.frame().beforeDraw(*core);
  }
}

// The frame's input was read by the real walk; a replay's walk reads none.
void padUpdateOverride(Core *core) {
  if (session(*core).drawReplay.frame().replaying()) {
    return;
  }
  (void)crash::completeOriginal(*core, facts::kPadUpdate);
}

} // namespace

DrawReplay::DrawReplay() : tracks_(kTracks, walk_.drawn()), frame_(section_, tracks_.tracks()) {}

void DrawReplay::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, facts::kGoolUpdateObjects, "Crash 1 draw replay sample", updateObjectsOverride);
  psx::cpu::installNativeOverride(core, facts::kPadUpdate, "Crash 1 pad update", padUpdateOverride);
  ObjectWalk::registerOverrides(core);
  PoseBlend::registerOverrides(core);
  ScreenEffects::registerOverrides(core);
}

} // namespace crash1
