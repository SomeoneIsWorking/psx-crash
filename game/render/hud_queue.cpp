#include "render/hud_queue.h"

#include "core.h"
#include "guest_widescreen_projection.h"
#include "hud_anchor_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

#include <string_view>
#include <utility>

namespace crash {
namespace {

constexpr std::string_view kOwner = "Crash HUD queue";

} // namespace

std::vector<HudQueue::Drawn> &HudQueue::texts(Core &core) {
  return texts_[core.writeRollback.armed() ? 1u : 0u];
}

void HudQueue::openWalk(Core &core) {
  texts(core).clear();
}

std::uint32_t HudQueue::cursor(Core &core, std::uint32_t frame) const {
  return core.mem_r32(frame + facts_.frameCursor);
}

void HudQueue::drewText(Core &core, std::uint32_t frame, std::uint32_t object, std::uint32_t first) {
  const std::uint32_t end = cursor(core, frame);
  if (end != first && psx::present::frameWindows(core).drawn.total() != 0) {
    texts(core).push_back({.object = object, .first = first, .end = end});
  }
}

void HudQueue::drawObjects(Core &core) {
  const std::uint32_t frame = core.r[psx::cpu::kA1];
  frame_ = frame;
  nodes_.clear();
  makeRoom(core, frame);
  if (core.mem_r32(facts_.pause.paused) == 0u) {
    margins_.open(core, frame + facts_.orderingTable, facts_.pause.slots);
  }
  // A heavy scene's objects can outlast a turn.
  if (!completeOriginal(core, facts_.drawObjects)) {
    return;
  }
  const std::uint32_t last = cursor(core, frame);
  std::uint32_t end = last;
  for (auto node = nodes_.rbegin(); node != nodes_.rend(); ++node) {
    node->end = end;
    end = node->first;
  }
  // The texts were drawn before the world could drop the table's earlier host packets.
  nodes_.insert(nodes_.end(), texts(core).begin(), texts(core).end());
  texts(core).clear();
  for (const Drawn &drawn : nodes_) {
    move(core, frame + facts_.orderingTable, drawn);
  }
  if (facts_.afterObjects != nullptr) {
    facts_.afterObjects(core, frame + facts_.orderingTable);
  }
  margins_.draw(core, facts_.drawObjects, last);
}

void HudQueue::makeRoom(Core &core, std::uint32_t frame) {
  const std::uint32_t begin = core.mem_r32(frame + facts_.framePrimitives);
  const std::uint32_t half = facts_.primitiveBytes / 2u;
  // A paused frame is light.
  if (cursor(core, frame) - begin <= half || core.mem_r32(facts_.pause.paused) != 0u) {
    return;
  }
  // What still reads the packets where they were built goes first.
  const std::uint32_t orderingTable = frame + facts_.orderingTable;
  for (const Drawn &drawn : texts(core)) {
    move(core, orderingTable, drawn);
  }
  texts(core).clear();
  if (facts_.afterObjects != nullptr) {
    facts_.afterObjects(core, orderingTable);
  }
  core.hostPackets.makeRoom(core,
                            {.root = orderingTable,
                             .begin = begin,
                             .end = begin + facts_.primitiveBytes,
                             .cursor = frame + facts_.frameCursor},
                            half);
}

void HudQueue::move(Core &core, std::uint32_t orderingTable, const Drawn &drawn) {
  // The pause screen is a 4:3 picture whose sides stand still, so its HUD stays out of them.
  if (core.mem_r32(facts_.pause.paused) != 0u) {
    return;
  }
  psx::present::moveHudElement(
      core, orderingTable, {.first = drawn.first, .end = drawn.end}, placement_.shift(core, drawn.object));
}

void HudQueue::drawText(Core &core) {
  const std::uint32_t object = core.r[psx::cpu::kA0];
  const std::uint32_t orderingTable = core.r[psx::cpu::kA3];
  const std::uint32_t frame = orderingTable - facts_.orderingTable;
  const std::uint32_t first = cursor(core, frame);
  if (!completeOriginal(core, facts_.drawText)) {
    return;
  }
  move(core, orderingTable, {.object = object, .first = first, .end = cursor(core, frame)});
}

void HudQueue::nodeStart(Core &core) {
  if (core.r[psx::cpu::kRa] == facts_.nodeReturn && psx::present::frameWindows(core).drawn.total() != 0) {
    const std::uint32_t entry = core.r[psx::cpu::kSp];
    const std::uint32_t object = core.mem_r32(entry + facts_.nodeObject);
    const std::uint32_t first = core.mem_r32(facts_.drawCursor);
    if (!margins_.nodeStart(core, entry, object, first)) {
      nodes_.push_back({.object = object, .first = first});
    }
  }
  (void)completeOriginal(core, facts_.nodeStart);
}

void HudQueue::drawObjectsOverride(Core *core) {
  session(*core).hudQueue()->drawObjects(*core);
}

void HudQueue::nodeStartOverride(Core *core) {
  session(*core).hudQueue()->nodeStart(*core);
}

void HudQueue::drawTextOverride(Core *core) {
  session(*core).hudQueue()->drawText(*core);
}

void HudQueue::boxTestOverride(Core *core) {
  session(*core).hudQueue()->margins_.boxTest(*core);
}

// The covers go over everything of the frame, so the held sides go over them.
void HudQueue::pauseCover(Core &core) {
  const std::uint32_t frame = std::exchange(frame_, 0u);
  PauseWindow window = frame != 0u ? pauseWindow(core, facts_.pause, frame) : PauseWindow{};
  window.covered = core.r[psx::cpu::kA0] != 0u;
  if (completeOriginal(core, facts_.pause.cover) && frame != 0u) {
    holdPausedMargins(core, facts_.pause, window, frame + facts_.orderingTable);
  }
}

void HudQueue::pauseCoverOverride(Core *core) {
  session(*core).hudQueue()->pauseCover(*core);
}

void HudQueue::registerOverrides(Core &core, const HudQueueFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.drawObjects, kOwner, drawObjectsOverride);
  psx::cpu::installNativeOverride(core, facts.nodeStart, "Crash HUD queue node", nodeStartOverride);
  psx::cpu::installNativeOverride(core, facts.margins.boxTest, "Crash object box test", boxTestOverride);
  psx::cpu::installNativeOverride(core, facts.pause.cover, "Crash pause covers", pauseCoverOverride);
  if (facts.drawText != 0u) {
    psx::cpu::installNativeOverride(core, facts.drawText, "Crash HUD text", drawTextOverride);
  }
}

} // namespace crash
