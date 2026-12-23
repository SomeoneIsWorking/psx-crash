// near_clip.h — a world triangle with a corner beside or behind the camera, cut to what the camera can see. The GTE
// saturates such a corner's divide, so the packet the world routine builds for it is misplaced; the retail sort lists
// leave these triangles out of the 4:3 view, but a wider one looks at them.
#pragma once

#include "projected_vertex.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace psx::cpu {
class Gte;
}

namespace crash1 {

struct ViewPoint {
  float x = 0.0F;
  float y = 0.0F;
  float z = 0.0F;
};
using ViewTriangle = std::array<ViewPoint, 3>;

// The projection a triangle is seen through: H and the screen offset.
struct Lens {
  float focal = 0.0F;
  float centreX = 0.0F;
  float centreY = 0.0F;
};

// The packet of one triangle, its tag left out.
struct TrianglePacket {
  static constexpr std::size_t kMaxWords = 9;
  std::array<std::uint32_t, kMaxWords> words{};
  std::array<psx::gte::WordPlace, kMaxWords> places{};
  std::uint32_t count = 0;
};

// The three vertices in the GTE's data registers, moved by its rotation and translation.
[[nodiscard]] ViewTriangle viewTriangle(psx::cpu::Gte &gte);
[[nodiscard]] Lens lensOf(psx::cpu::Gte &gte);

// `packet` (F3, G3, FT3 or GT3, drawn from `triangle`) as the triangles of its visible part, appended to `out`; none
// when no part of it is in front of the camera and on the screen, or it is another kind of packet.
void clipNear(const TrianglePacket &packet,
              const ViewTriangle &triangle,
              const Lens &lens,
              std::vector<TrianglePacket> &out);

// Whether the triangle's visible part reaches a column in [left, right) outside the retail ones.
[[nodiscard]] bool reachesMargin(const ViewTriangle &triangle, const Lens &lens, float left, float right, float retail);

} // namespace crash1
