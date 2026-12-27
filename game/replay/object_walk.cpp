#include "replay/object_walk.h"

#include "core.h"
#include "execution_control.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/hud_queue.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

namespace crash {

void ObjectWalk::replay(Core &core, float t, QueuePoses *poses) {
  const std::uint32_t argument = core.r[psx::cpu::kA2];
  for (std::size_t i = 0; i < queued_.size(); ++i) {
    if (!lines_.draw(core, i, t)) {
      return;
    }
    replayed_ = &queued_[i];
    // The real walk's later objects can page out this one's model entry, which the logic-off placement reads.
    if (poses != nullptr) {
      poses->fetchPose(core, replayed_->object);
    }
    // An update a replay cannot finish ends the replay, and the frame is shown as it was drawn.
    const bool updated = psx::cpu::completeOrPropagate(
        core, psx::cpu::dispatchGuestNow(core, facts_.objUpdate, replayed_->object, argument));
    replayed_ = nullptr;
    if (!updated) {
      return;
    }
  }
  (void)lines_.draw(core, queued_.size(), t);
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
    queued_.clear();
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
    queued_.push_back(
        {.object = object, .textureClock = facts_.textureClock ? core.mem_r32(object + *facts_.textureClock) : 0u});
  } else if (facts_.textureClock && replayed_ != nullptr && replayed_->object == object) {
    core.mem_w32(object + *facts_.textureClock, replayed_->textureClock);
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
  if (const std::uint32_t packet = core.mem_r32(frame + facts_.packetHead); packet != head && poses != nullptr) {
    poses->queued(core, packet);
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

void ObjectWalk::operandOverride(Core *core) {
  ObjectWalk &walk = session(*core).drawReplay().walk();
  walk.lines_.operand(*core, walk.queued_.size());
}

void ObjectWalk::registerOverrides(Core &core, const ReplayFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.objForEachList, "Crash object walk", forEachListOverride);
  psx::cpu::installNativeOverride(core, facts.queueObject, "Crash object queue", queueOverride);
  if (facts.scriptLines) {
    psx::cpu::installNativeOverride(core, facts.scriptLines->operandAddress, "Crash script operand", operandOverride);
  }
}

} // namespace crash
