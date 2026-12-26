// world_sheet.h — polygons of the port's own in Crash 1's world format (WGEO), for WorldMargins to draw through the
// retail world routine.
#pragma once

#include <cstdint>
#include <span>

namespace crash1 {

struct WorldPlace {
  std::int32_t x = 0;
  std::int32_t z = 0;
};

// Colour and z's low bits, then x, y and z's high bits. Coordinates are multiples of 8.
struct WorldVertex {
  std::uint32_t first = 0;
  std::uint32_t second = 0;

  // The word z is loaded from; the GTE takes its low half.
  [[nodiscard]] constexpr std::uint32_t zWord() const {
    const std::uint32_t low = second & 0x70006u;
    return ((first >> 24) << 3) | (low << 10) | (low >> 3);
  }
  [[nodiscard]] constexpr std::int32_t x() const {
    return static_cast<std::int16_t>(second & 0xFFF8u);
  }
  [[nodiscard]] constexpr std::int32_t z() const {
    return static_cast<std::int16_t>(zWord() & 0xFFFFu);
  }
  // This vertex, its height and colour kept, at `place`.
  [[nodiscard]] constexpr WorldVertex at(const WorldPlace &place) const {
    const auto ux = static_cast<std::uint32_t>(place.x) & 0xFFF8u;
    const auto uz = static_cast<std::uint32_t>(place.z) & 0xFFF8u;
    // z's bits 3-10 are the first word's top byte; 11-12 and 13-15 the second word's bits 1-2 and 16-18.
    return {.first = (((uz >> 3) & 0xFFu) << 24) | (first & 0xFFFFFFu),
            .second = (second & 0xFFF80000u) | ux | ((uz >> 10) & 0x6u) | ((uz << 3) & 0x70000u)};
  }
};

constexpr WorldVertex worldVertex(std::int32_t x, std::int32_t y, std::int32_t z, std::uint32_t colour) {
  return WorldVertex{.first = colour, .second = (static_cast<std::uint32_t>(y) & 0xFFF8u) << 16}.at({.x = x, .z = z});
}

// Corner 2 and the texture, then corners 0 and 1 and the texture's flags.
struct WorldPolygon {
  std::uint32_t first = 0;
  std::uint32_t second = 0;

  // This polygon with its corners `by` vertices later.
  [[nodiscard]] constexpr WorldPolygon moved(std::uint32_t by) const {
    return {.first = first + (by << 20), .second = second + (by << 20) + (by << 8)};
  }
};

struct WorldSheet {
  std::span<const WorldVertex> vertices;
  std::span<const WorldPolygon> polygons;
};

} // namespace crash1
