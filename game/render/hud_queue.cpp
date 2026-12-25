#include "render/hud_queue.h"

#include "core.h"
#include "guest_widescreen_projection.h"
#include "hud_anchor_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

#include <string_view>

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
  nodes_.clear();
  makeRoom(core, frame);
  // A heavy scene's objects can outlast a turn.
  if (!completeOriginal(core, facts_.drawObjects)) {
    return;
  }
  std::uint32_t end = cursor(core, frame);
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
  holdPausedMargins(core, facts_.pause, frame, frame + facts_.orderingTable);
}

void HudQueue::makeRoom(Core &core, std::uint32_t frame) {
  const std::uint32_t begin = core.mem_r32(frame + facts_.framePrimitives);
  const std::uint32_t half = facts_.primitiveBytes / 2u;
  // The pause screen is picked by what the table links (lastEntryEmpty), and its frames are light.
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
  const bool under = !lastEntryEmpty(core, facts_.pause, orderingTable);
  if (!completeOriginal(core, facts_.drawText)) {
    return;
  }
  move(core, orderingTable, {.object = object, .first = first, .end = cursor(core, frame)});
  if (!under && !lastEntryEmpty(core, facts_.pause, orderingTable)) {
    holdPausedMargins(core, facts_.pause, frame, orderingTable);
  }
}

void HudQueue::nodeStart(Core &core) {
  if (core.r[psx::cpu::kRa] == facts_.nodeReturn && psx::present::frameWindows(core).drawn.total() != 0) {
    nodes_.push_back(
        {.object = core.mem_r32(core.r[psx::cpu::kSp] + facts_.nodeObject), .first = core.mem_r32(facts_.drawCursor)});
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

void HudQueue::registerOverrides(Core &core, const HudQueueFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.drawObjects, kOwner, drawObjectsOverride);
  psx::cpu::installNativeOverride(core, facts.nodeStart, "Crash HUD queue node", nodeStartOverride);
  if (facts.drawText != 0u) {
    psx::cpu::installNativeOverride(core, facts.drawText, "Crash HUD text", drawTextOverride);
  }
}

} // namespace crash
