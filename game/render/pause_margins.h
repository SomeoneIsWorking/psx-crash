// pause_margins.h: the sides of a wide picture while Crash 2 or 3 is paused. The pause screen shrinks the level into a
// window of the 4:3 picture and covers the rest of it, so the sides hold the last whole picture instead: each shrunk
// frame takes them from the frame before it. Guest RAM is unchanged.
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

// Adds the held sides to the table of `frame`, over the level and under the menu.
void holdPausedMargins(Core &core, const PauseFacts &facts, std::uint32_t frame, std::uint32_t orderingTable);

} // namespace crash
