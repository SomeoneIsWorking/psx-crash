// pause_margins.h: the sides of a wide picture while Crash 2 or 3 is paused. The pause screen shrinks the level into a
// window of the 4:3 picture and covers the rest of it, so the sides hold the last whole picture instead: each shrunk
// frame takes them from the frame before it. They cover everything the frame drew, as the level's HUD slides out past
// the 4:3 edge and would leave a trail in what the next frame takes. Guest RAM is unchanged.
#pragma once

#include <cstdint>

class Core;

namespace crash {

struct PauseFacts {
  std::uint32_t paused;
  // In a frame, its DRAWENV: the draw area (x, y, width, height) and the offset the frame's packets are drawn at,
  // which moves with the shrinking window (halfwords).
  std::uint32_t drawEnv;
  // The ordering table's entries; the last one's packets are drawn over all others.
  std::uint32_t slots;
};

// Adds the held sides to the table of `frame`, over everything linked so far. A packet linked later is still under
// them, but the first one in an empty last entry: hold them again after it.
void holdPausedMargins(Core &core, const PauseFacts &facts, std::uint32_t frame, std::uint32_t orderingTable);
// Whether the table's last entry has no packet.
bool lastEntryEmpty(Core &core, const PauseFacts &facts, std::uint32_t orderingTable);

} // namespace crash
