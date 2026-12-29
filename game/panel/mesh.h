// mesh.h — a game model in one pose, as polygons in the model's own space.
#pragma once

#include "panel/level_file.h"

#include <array>
#include <cstdint>
#include <vector>

namespace crash {

using Colour = std::array<std::uint8_t, 3>;

struct MeshCorner {
  std::array<float, 3> at{};
  std::array<std::int8_t, 3> normal{}; // of a lit polygon
  Colour colour{};
  std::uint8_t u = 0; // within its page's 256x128 region
  std::uint8_t v = 0;
};

// Which side of a polygon shows, by the turn of its corners on the screen.
enum class Facing : std::uint8_t { Both, Clockwise, CounterClockwise };

struct MeshPolygon {
  std::array<MeshCorner, 3> corners;
  EntryId page = 0; // 0 for an untextured polygon
  // The GP0 words with the page at VRAM (0, 0).
  std::uint16_t texPage = 0;
  std::uint16_t clut = 0;
  bool blended = false;
  bool lit = false; // its colours are still to be lit by its normals
  Facing facing = Facing::Both;
};

using Mesh = std::vector<MeshPolygon>;

} // namespace crash
