#include "replay/draw_replay.h"

#include "core.h"
#include "guest_redraw.h"
#include "native_dispatch.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

namespace crash {

DrawReplay::DrawReplay(const ReplayFacts &facts)
    : facts_(facts), walk_(facts), tracks_(facts.tracks, walk_.drawn()), view_(facts), fade_(facts), section_(facts),
      frame_(section_, tracks_.tracks(), sources_) {}

std::optional<psx::present::MotionRule::Samples> DrawReplay::pairedObject(std::uint32_t object) const {
  for (const psx::present::MotionTrack &track : tracks_.objectTracks()) {
    if (auto samples = frame_.motion().pairedRecord(track, object)) {
      return samples;
    }
  }
  return std::nullopt;
}

void DrawReplay::sampleOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay();
  // The frame goes on from the walk's end.
  psx::present::GuestRedraw queued(*core);
  replay.walk().putQueued(*core, queued);
  replay.frame().beforeDraw(*core);
}

void DrawReplay::updateViewOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay();
  if (const std::optional<float> t = replay.frame().replaying()) {
    replay.view_.updateReplayed(*core, *t);
    return;
  }
  replay.view_.record(*core);
  (void)completeOriginal(*core, replay.facts_.updateView);
}

void DrawReplay::drawFadeOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay();
  replay.fade_.draw(*core, replay.frame().replaying());
}

void DrawReplay::registerOverrides(Core &core, const ReplayFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.sampleStub, "Crash draw replay sample", sampleOverride);
  psx::cpu::installNativeOverride(core, facts.updateView, "Crash view entry", updateViewOverride);
  psx::cpu::installNativeOverride(core, facts.drawFade, "Crash fade level", drawFadeOverride);
  ObjectWalk::registerOverrides(core, facts);
}

} // namespace crash
