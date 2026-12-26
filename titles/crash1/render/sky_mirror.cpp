#include "crash1/render/sky_mirror.h"

#include "core.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

namespace crash1 {
namespace {

// WGEO header words.
inline constexpr std::uint32_t kPolygonCount = 0x0Cu;
inline constexpr std::uint32_t kVertexCount = 0x10u;
inline constexpr std::uint32_t kBackdrop = 0x1Cu;
// A polygon names its corners in 12 bits.
inline constexpr std::uint32_t kMaxVertices = 0x1000u;

std::int32_t toGrid(double value) {
  return static_cast<std::int32_t>(std::lround(value / 8.0)) * 8;
}

} // namespace

bool SkyMirror::isSky(Core &core, std::uint32_t worldHeader) {
  return core.mem_r32(worldHeader + kBackdrop) != 0u;
}

SkyMirror::SkyMirror(Core &core, const World &world) {
  const auto [worldHeader, polygons, vertices] = world;
  const std::uint32_t vertexCount = core.mem_r32(worldHeader + kVertexCount);
  const std::uint32_t polygonCount = core.mem_r32(worldHeader + kPolygonCount);
  if (vertexCount == 0u || vertexCount * 2u > kMaxVertices) {
    return;
  }
  std::vector<WorldVertex> sky(vertexCount);
  for (std::uint32_t i = 0; i < vertexCount; ++i) {
    sky[i] = {.first = core.mem_r32(vertices + i * 8u), .second = core.mem_r32(vertices + i * 8u + 4u)};
  }
  const auto [left, right] =
      std::minmax_element(sky.begin(), sky.end(), [](const WorldVertex &a, const WorldVertex &b) {
        return a.x() < b.x();
      });
  addSide(sky, left->x());
  addSide(sky, right->x());
  polygons_.reserve(polygonCount * std::size_t{2});
  for (std::uint32_t side = 0; side < 2u; ++side) {
    for (std::uint32_t i = 0; i < polygonCount; ++i) {
      const WorldPolygon polygon{.first = core.mem_r32(polygons + i * 8u),
                                 .second = core.mem_r32(polygons + i * 8u + 4u)};
      polygons_.push_back(polygon.moved(side * vertexCount));
    }
  }
}

// An edge standing straight up is an end of a ring about the camera: the sky is mirrored across the upright plane
// through the camera and that edge, so the ring goes on round. A leaning one ends a curtain, mirrored across the edge's
// own plane.
void SkyMirror::addSide(const std::vector<WorldVertex> &sky, std::int32_t edge) {
  std::optional<std::int32_t> edgeZ;
  bool upright = true;
  for (const WorldVertex &vertex : sky) {
    if (vertex.x() == edge) {
      upright = upright && (!edgeZ || *edgeZ == vertex.z());
      edgeZ = vertex.z();
    }
  }
  const double ex = edge;
  const double ez = edgeZ.value_or(0);
  const double length = ex * ex + ez * ez;
  for (const WorldVertex &vertex : sky) {
    if (vertex.x() == edge) {
      vertices_.push_back(vertex);
    } else if (upright && length > 0.0) {
      const double along = 2.0 * (vertex.x() * ex + vertex.z() * ez) / length;
      vertices_.push_back(vertex.at({.x = toGrid(along * ex - vertex.x()), .z = toGrid(along * ez - vertex.z())}));
    } else {
      vertices_.push_back(vertex.at({.x = 2 * edge - vertex.x(), .z = vertex.z()}));
    }
  }
}

} // namespace crash1
