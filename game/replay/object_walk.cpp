#include "replay/object_walk.h"

#include "core.h"
#include "execution_control.h"
#include "guest_call.h"
#include "guest_redraw.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/hud_queue.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

#include <span>

namespace crash {
namespace {

// The object's links to itself, its parent, sibling, child and the rest: the walk's lists, not its picture.
constexpr std::uint32_t kLinks = 0x40u;
constexpr std::uint32_t kLinksEnd = 0x60u;

} // namespace

void ObjectWalk::putQueued(Core &core, psx::present::GuestRedraw &redraw) const {
  for (const Queued &queued : std::span(queued_).first(count_)) {
    for (std::uint32_t word = 0; word < kRecordWords; ++word) {
      const std::uint32_t offset = word * 4u;
      const bool link = offset >= kLinks && offset < kLinksEnd;
      if (!link && core.mem_r32(queued.object + offset) != queued.record[word]) {
        redraw.writeWord(queued.object + offset, queued.record[word]);
      }
    }
  }
}

void ObjectWalk::replay(Core &core, float t, QueuePoses *poses) {
  const std::uint32_t argument = core.r[psx::cpu::kA2];
  for (std::size_t i = 0; i < count_; ++i) {
    if (!lines_.draw(core, i, t)) {
      return;
    }
    const std::uint32_t object = queued_[i].object;
    // The real walk's later objects can page out this one's model entry, which the logic-off placement reads.
    if (poses != nullptr) {
      poses->fetchPose(core, object);
    }
    // An update a replay cannot finish ends the replay, and the frame is shown as it was drawn.
    if (!psx::cpu::completeOrPropagate(core, psx::cpu::dispatchGuestNow(core, facts_.objUpdate, object, argument))) {
      return;
    }
  }
  (void)lines_.draw(core, count_, t);
}

void ObjectWalk::forEachList(Core &core, std::optional<float> replaying, QueuePoses *poses, HudQueue *hud) {
  // Obj_UpdateAll is the one caller that passes Obj_Update; a replay's runs inside a GuestRedraw.
  const bool update = core.r[psx::cpu::kA1] == facts_.objUpdate;
  if (update && hud != nullptr) {
    hud->openWalk(core);
  }
  if (update && replaying) {
    replay(core, *replaying, poses);
    return;
  }
  if (update) {
    count_ = 0;
    drawn_.openWalk();
    lines_.nextTick();
  }
  // A level load's walk can outrun the turn; its budget exit is the caller's, resumed at the next turn.
  (void)psx::cpu::callOriginalOrPropagate(core, facts_.objForEachList);
}

void ObjectWalk::queue(Core &core, QueuePoses *poses, HudQueue *hud) {
  const std::uint32_t object = core.r[4];
  const std::uint32_t place = core.r[5];
  if (!core.writeRollback.armed()) {
    drawn_.drew(object);
    if (count_ == queued_.size()) {
      queued_.emplace_back();
    }
    Queued &queued = queued_[count_++];
    queued.object = object;
    for (std::uint32_t word = 0; word < kRecordWords; ++word) {
      queued.record[word] = core.mem_r32(object + word * 4u);
    }
  }
  if (poses != nullptr) {
    poses->beforeQueue(core, object);
  }
  const std::uint32_t frame = core.mem_r32(facts_.buildBuffer);
  const std::uint32_t head = core.mem_r32(frame + facts_.packetHead);
  const std::uint32_t cursor = hud != nullptr ? hud->cursor(core, frame) : 0u;
  core.r[4] = object;
  core.r[5] = place;
  if (!completeOriginal(core, facts_.queueObject)) {
    return;
  }
  if (const std::uint32_t packet = core.mem_r32(frame + facts_.packetHead); packet != head) {
    if (facts_.farColour) {
      setFarColour(core, *facts_.farColour, object, packet);
    }
    if (poses != nullptr) {
      poses->queued(core, packet);
    }
  }
  if (hud != nullptr) {
    hud->drewText(core, frame, {.object = object, .first = cursor});
  }
}

void ObjectWalk::forEachListOverride(Core *core) {
  Session &owner = session(*core);
  DrawReplay &replay = owner.drawReplay();
  replay.walk().forEachList(*core, replay.frame().replaying(), owner.queuePoses(), owner.hudQueue());
}

void ObjectWalk::queueOverride(Core *core) {
  Session &owner = session(*core);
  owner.drawReplay().walk().queue(*core, owner.queuePoses(), owner.hudQueue());
}

void ObjectWalk::initOverride(Core *core) {
  ObjectWalk &walk = session(*core).drawReplay().walk();
  if (!core->writeRollback.armed()) {
    walk.drawn_.began(core->r[psx::cpu::kA0]);
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, walk.facts_.objInit);
}

void ObjectWalk::operandOverride(Core *core) {
  ObjectWalk &walk = session(*core).drawReplay().walk();
  walk.lines_.operand(*core, walk.count_);
}

void ObjectWalk::registerOverrides(Core &core, const ReplayFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.objForEachList, "Crash object walk", forEachListOverride);
  psx::cpu::installNativeOverride(core, facts.queueObject, "Crash object queue", queueOverride);
  psx::cpu::installNativeOverride(core, facts.objInit, "Crash object start", initOverride);
  if (facts.scriptLines) {
    psx::cpu::installNativeOverride(core, facts.scriptLines->operandAddress, "Crash script operand", operandOverride);
  }
}

} // namespace crash
