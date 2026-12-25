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
  // Called by the end of the frame with the window's step, 0 for none: links the black covers beside the shrunk window
  // into the last entry, then sets the next frame's offset.
  std::uint32_t cover;
  // The ordering table's entries; the last one's packets are drawn over all others.
  std::uint32_t slots;
};

// The draw area and offset a frame's packets are drawn with.
struct PauseWindow {
  std::int32_t left = 0;
  std::int32_t top = 0;
  std::int32_t bottom = 0;
  std::int32_t offsetX = 0;
  std::int32_t offsetY = 0;
  bool covered = false; // the frame draws the covers
};
[[nodiscard]] PauseWindow pauseWindow(Core &core, const PauseFacts &facts, std::uint32_t frame);

// Adds the held sides to the table at `orderingTable`, over everything linked so far. A packet linked into its last
// entry later is still under them, unless that entry was empty.
void holdPausedMargins(Core &core, const PauseFacts &facts, const PauseWindow &window, std::uint32_t orderingTable);

} // namespace crash
