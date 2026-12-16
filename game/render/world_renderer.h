// world_renderer.h — the world renderer (Crash 2 Gfx_DrawWorlds 0x80041E5C, Crash 3 0x80040ED8) in host code: the
// sort list's polygons projected, culled against the presented canvas's columns and linked into the frame's ordering
// table as the title's retail code links them. At 4:3 its memory, GTE and packets are the retail routine's.
#pragma once

#include "render/world_pass.h"

#include <array>
#include <cstdint>

class Core;

namespace crash::world {

// One call of the title's renderer, its arguments in the guest's registers.
void drawWorlds(Core &core, const Title &title);

// A vertex of the current world: its words (the modes read their bits) and its GTE vector, offset by the world's.
struct Vertex {
  std::uint32_t word = 0;
  std::uint32_t half = 0;
  std::uint32_t xy = 0;
  std::uint32_t z = 0;
};
Vertex vertexAt(Pass &pass, std::uint32_t index);

// The record's vertex indices by its kind; the corner count.
int cornerIndices(const Record &record, std::array<std::uint32_t, 4> &indices);

// The current record's corners: the first three into the GTE's vectors, the last kept in `lastXy`/`lastZ`; the
// count, and the scratchpad's rotated flag for a three-corner kind.
int loadCorners(Pass &pass, std::uint32_t &rotated);

// The current record's corners into the GTE (a quad's fourth kept), then the mode's projector; `pointer` is the list
// entry the projector decodes next.
void loadPolygon(Pass &pass, const Mode &mode, std::uint32_t pointer);

} // namespace crash::world
