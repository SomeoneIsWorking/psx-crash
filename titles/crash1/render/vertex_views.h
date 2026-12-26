// vertex_views.h — a world's vertices seen once each in host code: the depth the GTE gives them, and which parts of the
// picture they lie outside of, so that WorldMargins projects only polygons that may reach a margin.
#pragma once

#include <array>
#include <cstdint>
#include <vector>

class Core;
namespace psx::cpu {
class Gte;
}

namespace crash1 {

struct VertexView {
  // The GTE's SZ.
  std::uint32_t depth = 0;
  // Edges it lies past, as bits; a triangle whose corners share one shows nothing in the margins.
  std::uint8_t outside = 0;
  // Which `VertexViews::open` it was seen in.
  std::uint8_t seen = 0;

  [[nodiscard]] std::uint32_t edges() const {
    return outside;
  }
};

class VertexViews {
public:
  // The canvas's columns, half the retail ones, and half the rows, about the screen's centre.
  struct Screen {
    std::int32_t left = 0;
    std::int32_t right = 0;
    std::int32_t retail = 0;
    std::int32_t rows = 0;
  };

  explicit VertexViews(const Screen &screen);

  // The next world: its vertices at `vertices`, seen through the GTE's matrix, translation and lens.
  void open(psx::cpu::Gte &gte, std::uint32_t vertices);
  // The three corners of the polygon at `address`.
  [[nodiscard]] std::array<const VertexView *, 3> polygon(Core &core, std::uint32_t address);

private:
  const VertexView *at(Core &core, std::uint32_t offset);
  void see(Core &core, std::uint32_t offset, VertexView &view) const;

  Screen screen_;
  std::vector<VertexView> views_;
  std::array<std::array<std::int64_t, 3>, 3> rotation_{};
  std::array<std::int64_t, 3> translation_{};
  double focal_ = 0.0;
  double centreX_ = 0.0;
  double centreY_ = 0.0;
  std::uint32_t vertices_ = 0;
  std::uint8_t opened_ = 0;
};

} // namespace crash1
