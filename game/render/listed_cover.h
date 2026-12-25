// listed_cover.h — the picture the sort list made of the 4:3 columns, asked for what it says about a polygon the list
// leaves out. One that reaches into those columns was left out because it is hidden there, so it belongs behind
// whatever shows in its place; drawn at its own depth it covered the margins from the 4:3 edge on.
#pragma once

#include "screen_cull.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace crash {

struct ListedPolygons {
  std::uint32_t orderingTable = 0;
  std::uint32_t slots = 0;
  // The first slot past the backdrops', which nothing is put behind.
  std::uint32_t pastBackdrops = 0;
  // The primitive buffer the listed polygons' packets were built in.
  std::uint32_t first = 0;
  std::uint32_t end = 0;
  // The 4:3 picture as the packets count it.
  psx::present::CullWindow columns;
  int top = 0;
  int bottom = 0;
};

class ListedCover {
public:
  ListedCover(Core &core, const ListedPolygons &listed) : core_(core), listed_(listed) {}

  // The slot (an index, 0 the farthest) the polygon packet `words` may be drawn at most, being at `slot` by its depth.
  [[nodiscard]] std::uint32_t slotFor(std::span<const std::uint32_t> words, std::uint32_t slot);

private:
  struct Point {
    float x = 0.0F;
    float y = 0.0F;
  };
  struct Triangle {
    std::array<Point, 3> at{};
    std::uint32_t slot = 0;
  };
  // The packet's triangles, at `slot`.
  static void trianglesOf(std::span<const std::uint32_t> words, std::uint32_t slot, std::vector<Triangle> &out);
  static bool covers(const Triangle &triangle, Point point);
  void read();
  void share();
  [[nodiscard]] std::uint32_t slotAt(Point point, std::uint32_t slot);

  Core &core_;
  ListedPolygons listed_;
  bool read_ = false;
  std::vector<Triangle> triangles_; // in drawing order
  // The picture in squares, each with the triangles that may reach into it, in drawing order.
  static constexpr int kSquare = 32;
  int across_ = 0;
  std::vector<std::vector<std::uint32_t>> squares_;
  std::vector<Triangle> asked_;
};

} // namespace crash
