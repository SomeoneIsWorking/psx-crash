#include "replay/draw_section.h"

#include "core.h"
#include "guest_redraw.h"

#include <algorithm>
#include <span>

namespace crash {

std::optional<std::uint32_t> DrawSection::draw(Core &core, psx::present::GuestRedraw &redraw) const {
  const ReplayFacts &f = facts_;
  const std::uint32_t frame = core.mem_r32(f.buildBuffer);
  // Nearly every store of the section lands in these two; one copy each costs far less than logging the stores.
  redraw.restoreWhole({frame + f.orderingTable, f.orderingTableSlots * 4u});
  redraw.restoreWhole({core.mem_r32(frame + f.primitives), f.primitiveBytes});
  // The buffer as the last end of frame left it: primitives from the start, no object queued.
  const std::array<std::uint32_t, 1> buffer{frame};
  // The real frame's Obj_UpdateAll argument, so the same objects queue; with logic off each one only places itself.
  const std::array<std::uint32_t, 1> unpaused{core.mem_r32(f.paused) == 0u ? 1u : 0u};
  const std::array<std::uint32_t, 1> endArgument{f.endFrameArgument.value_or(0u)};
  const std::span<const std::uint32_t> endArguments =
      f.endFrameArgument ? std::span<const std::uint32_t>(endArgument) : std::span<const std::uint32_t>{};
  const std::uint32_t flags = core.mem_r32(f.frameFlags);
  const auto objects = [&] {
    redraw.writeWord(f.frameFlags, flags & ~f.objectLogic);
    return redraw.dispatch(f.objUpdateAll, unpaused);
  };
  const auto scene = [&] {
    if (f.objectsFirst && (flags & f.objectsFirst->flag) != 0u) {
      // With logic off no object sends the camera message, so the view it made is made here, from the blended camera.
      return redraw.dispatch(f.updateView, {}) && redraw.resumeTo(f.mainLoop, f.objectsFirst->begin, f.objUpdateAll) &&
             objects() && redraw.resumeTo(f.mainLoop, f.objectsFirst->world, f.sampleStub);
    }
    return redraw.resumeTo(f.mainLoop, f.viewCall, f.objectsStop) && objects();
  };
  if (!redraw.dispatch(f.resetFrame, buffer) || !scene() ||
      !redraw.resumeTo(f.mainLoop, f.drawObjects, f.endFrameStop) ||
      !redraw.dispatchTo(f.endFrame, f.endFrameDeviceTail, endArguments)) {
    return std::nullopt;
  }
  const std::uint32_t head = frame + f.orderingTable;
  if (std::ranges::find(heads_, head) == heads_.end()) {
    heads_ = {heads_[1], head};
  }
  return head;
}

bool DrawSection::linked(std::uint32_t head) const {
  return head != 0u && std::ranges::find(heads_, head) != heads_.end();
}

} // namespace crash
