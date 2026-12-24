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

void ObjectWalk::forEachList(Core &core, QueuePoses *poses, HudQueue *hud) {
  // Obj_UpdateAll is the one caller that passes Obj_Update; a replay's runs inside a GuestRedraw.
  const bool update = core.r[psx::cpu::kA1] == facts_.objUpdate;
  if (update && hud != nullptr) {
    hud->openWalk(core);
  }
  if (update && core.writeRollback.armed()) {
    const std::uint32_t argument = core.r[psx::cpu::kA2];
    for (const std::uint32_t object : queued_) {
      // The real walk's later objects can page out this one's model entry, which the logic-off placement reads.
      if (poses != nullptr) {
        poses->fetchPose(core, object);
      }
      // An update a replay cannot finish ends the replay, and the frame is shown as it was drawn.
      if (!psx::cpu::completeOrPropagate(core, psx::cpu::dispatchGuestNow(core, facts_.objUpdate, object, argument))) {
        return;
      }
    }
    return;
  }
  if (update) {
    queued_.clear();
  }
  // A level load's walk can outrun the turn; its budget exit is the caller's, resumed at the next turn.
  (void)psx::cpu::callOriginalOrPropagate(core, facts_.objForEachList);
}

void ObjectWalk::queue(Core &core, QueuePoses *poses, HudQueue *hud) {
  const std::uint32_t object = core.r[4];
  const std::uint32_t place = core.r[5];
  if (!core.writeRollback.armed()) {
    queued_.push_back(object);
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
    hud->drewText(core, frame, object, cursor);
  }
}

void ObjectWalk::forEachListOverride(Core *core) {
  Session &owner = session(*core);
  owner.drawReplay().walk().forEachList(*core, owner.queuePoses(), owner.hudQueue());
}

void ObjectWalk::queueOverride(Core *core) {
  Session &owner = session(*core);
  owner.drawReplay().walk().queue(*core, owner.queuePoses(), owner.hudQueue());
}

void ObjectWalk::registerOverrides(Core &core, const ReplayFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.objForEachList, "Crash object walk", forEachListOverride);
  psx::cpu::installNativeOverride(core, facts.queueObject, "Crash object queue", queueOverride);
}

} // namespace crash
