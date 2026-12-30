#include "crash1/frame/object_walk.h"

#include "core.h"
#include "crash1/entry/session.h"
#include "crash1/render/draw_context.h"
#include "execution_control.h"
#include "guest_call.h"
#include "guest_redraw.h"
#include "hud_anchor_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"

#include <span>
#include <string_view>

namespace crash1 {
namespace {

namespace facts = frame_facts;

inline constexpr std::string_view kOwner = "Crash 1 object walk";

// More than any one object's packets.
inline constexpr std::uint32_t kObjectRoom = 0x8000u;

bool treeLink(std::uint32_t word) {
  const std::uint32_t offset = word * 4u;
  return offset >= facts::object::kTreeLinks && offset < facts::object::kTreeLinks + facts::object::kTreeLinkBytes;
}

} // namespace

void ObjectWalk::openPass() {
  count_ = 0;
  runs_.openWalk();
  list_.reset();
}

void ObjectWalk::putDrawn(Core &core, psx::present::GuestRedraw &redraw) const {
  for (const Drawn &drawn : std::span(drawn_).first(count_)) {
    for (std::uint32_t word = 0; word < kRecordWords; ++word) {
      const std::uint32_t address = drawn.object + word * 4u;
      if (!treeLink(word) && core.mem_r32(address) != drawn.record[word]) {
        redraw.writeWord(address, drawn.record[word]);
      }
    }
  }
}

void ObjectWalk::traverse(Core &core, bool replaying) {
  const std::uint32_t list = core.r[psx::cpu::kA0];
  if (core.r[psx::cpu::kA1] != facts::kGoolUpdateObject) {
    list_.reset();
    (void)psx::cpu::callOriginalOrPropagate(core, facts::kTraverseList);
    return;
  }
  if (replaying) {
    const std::uint32_t argument = core.r[psx::cpu::kA2];
    for (const Drawn &drawn : std::span(drawn_).first(count_)) {
      if (drawn.list == list) {
        // An update a replay cannot finish ends the replay, and the frame is shown as it was drawn.
        if (!psx::cpu::completeOrPropagate(
                core, psx::cpu::dispatchGuestNow(core, facts::kGoolUpdateObject, drawn.object, argument))) {
          return;
        }
      }
    }
    core.r[psx::cpu::kV0] = 0;
    return;
  }
  list_ = list;
  // A script can wait for a page past the turn (the player's death does): the exit is the caller's, and the list stays
  // named for the objects the resumed walk draws.
  if (psx::cpu::callOriginalOrPropagate(core, facts::kTraverseList)) {
    list_.reset();
  }
}

void ObjectWalk::transform(Core &core, bool replaying) {
  const std::uint32_t object = core.r[psx::cpu::kA0];
  if (!replaying && list_) {
    if (count_ == drawn_.size()) {
      drawn_.emplace_back();
    }
    Drawn &drawn = drawn_[count_++];
    runs_.drew(object);
    drawn.list = *list_;
    drawn.object = object;
    for (std::uint32_t word = 0; word < kRecordWords; ++word) {
      drawn.record[word] = core.mem_r32(drawn.object + word * 4u);
    }
  }
  const DrawContext context(core);
  core.hostPackets.makeRoom(core, context.pool(), kObjectRoom);
  const std::uint32_t first = context.tail();
  if (!crash::completeOriginal(core, facts::kObjectTransform)) {
    return;
  }
  if (const std::uint32_t end = context.tail(); end != first) {
    psx::present::moveHudElement(
        core, context.ot(), {.first = first, .end = end}, session(core).hudPlacement.shift(core, object));
  }
}

void ObjectWalk::traverseOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay;
  replay.walk().traverse(*core, replay.frame().replaying().has_value());
}

void ObjectWalk::transformOverride(Core *core) {
  DrawReplay &replay = session(*core).drawReplay;
  replay.walk().transform(*core, replay.frame().replaying().has_value());
}

void ObjectWalk::initOverride(Core *core) {
  if (!core->writeRollback.armed()) {
    session(*core).drawReplay.walk().runs_.began(core->r[psx::cpu::kA0]);
  }
  (void)psx::cpu::callOriginalOrPropagate(*core, facts::kInitObject);
}

void ObjectWalk::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, facts::kTraverseList, kOwner, traverseOverride);
  psx::cpu::installNativeOverride(core, facts::kObjectTransform, "Crash 1 object draw", transformOverride);
  psx::cpu::installNativeOverride(core, facts::kInitObject, "Crash 1 object start", initOverride);
}

} // namespace crash1
