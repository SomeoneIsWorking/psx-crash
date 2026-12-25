// edge_mirror.h — the picture carried on past the 4:3 edges as its own mirror image, for the levels whose geometry ends
// inside the widescreen margins. It lies behind everything else, so it shows only where the level has nothing.
#pragma once

#include "screen_cull.h"

#include <algorithm>
#include <cstdint>
#include <span>

class Core;

namespace crash {

struct EdgeMirror {
  // The ordering table's walk root, and the packets in it that make the picture: those in [first, end).
  std::uint32_t root = 0;
  std::uint32_t first = 0;
  std::uint32_t end = 0;
  // The slot in it whose packets, and all nearer ones, are mirrored, and before which the image goes: 0 for the first.
  std::uint32_t from = 0;
  // Only those linked in the table's first `slots` slots; 0 for every slot.
  std::uint32_t slots = 0;
  // Leaves the textured ones out: a sky's colours go on, what stands in it (N. Gin's Earth) does not.
  bool untexturedOnly = false;
  // The 4:3 picture's columns and the canvas's, as the packets count them.
  psx::present::CullWindow retail;
  psx::present::CullWindow canvas;
};

// Links each polygon near an edge again as its mirror image across that edge, before the
// table's first packets, in walk order. Called ahead of the margins' own polygons, which it then lies behind.
void mirrorEdges(Core &core, const EdgeMirror &mirror);

// Whether the level in the word at `levelId` is one of `levels`.
[[nodiscard]] bool isLevelIn(Core &core, std::uint32_t levelId, std::span<const std::uint32_t> levels);

} // namespace crash
