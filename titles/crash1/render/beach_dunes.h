// beach_dunes.h — the port's own sand beside N. Sanity Beach's start. The disc's beach, its statue and its sky end just
// past the 4:3 view, so a wider picture showed the clear colour there (docs/issues/0044). Two sheets of dune carry on
// from the beach's borders, in the beach's own sand texture and its vertex format; WorldMargins draws them in the
// margins only, right after the sky, so the level's scenery is always in front of them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

class Core;

namespace crash1::beach_dunes {

// A WGEO vertex: colour and z's low bits, then x, y and z's high bits.
struct Vertex {
  std::uint32_t first = 0;
  std::uint32_t second = 0;
};
// A WGEO polygon: corner 2 and the texture, then corners 0 and 1.
struct Polygon {
  std::uint32_t first = 0;
  std::uint32_t second = 0;
};

// Whether the world with this WGEO header is the beach the sheets belong to.
[[nodiscard]] bool isBeach(Core &core, std::uint32_t worldHeader);
[[nodiscard]] std::span<const Vertex> vertices();
[[nodiscard]] std::span<const Polygon> polygons();

} // namespace crash1::beach_dunes
