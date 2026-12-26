// sky_mirror.h — Crash 1's skies past their own side edges. A sky is a small world fixed to the camera, a ring or a
// curtain just wide enough for the 4:3 view; it goes on at both sides as its own mirror image, which shares the edge's
// corners and texture.
#pragma once

#include "crash1/render/world_sheet.h"

#include <cstdint>
#include <vector>

class Core;

namespace crash1 {

class SkyMirror {
public:
  // Whether the world with this WGEO header is a sky.
  [[nodiscard]] static bool isSky(Core &core, std::uint32_t worldHeader);

  // Where the world's parts lie in the guest.
  struct World {
    std::uint32_t header = 0;
    std::uint32_t polygons = 0;
    std::uint32_t vertices = 0;
  };

  SkyMirror(Core &core, const World &world);

  [[nodiscard]] WorldSheet sheet() const {
    return {.vertices = vertices_, .polygons = polygons_};
  }

private:
  void addSide(const std::vector<WorldVertex> &sky, std::int32_t edge);

  std::vector<WorldVertex> vertices_;
  std::vector<WorldPolygon> polygons_;
};

} // namespace crash1
