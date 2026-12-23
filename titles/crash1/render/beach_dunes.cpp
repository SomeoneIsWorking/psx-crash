#include "crash1/render/beach_dunes.h"

#include "core.h"

#include <algorithm>
#include <array>

namespace crash1::beach_dunes {
namespace {

// The WGEO header's origin (x, y, z) and polygon count.
inline constexpr std::array<std::uint32_t, 4> kBeachHeader{0x20A3u, 0x15ABu, 0x1FDD1u, 0xA68u};
// The texture of most of the beach's sand.
inline constexpr std::uint32_t kSand = 593u;

// The grid, in the beach's own cells: away from the path along x, away from the camera along -z.
inline constexpr std::int32_t kCell = 400;
inline constexpr std::int32_t kInner = 1000;
inline constexpr std::int32_t kNear = 4200;
inline constexpr std::uint32_t kColumns = 20u;
inline constexpr std::uint32_t kRows = 24u;
inline constexpr std::uint32_t kSides = 2u;
inline constexpr std::uint32_t kSideVertices = kColumns * kRows;

// The beach's height at its border, and its light at the left and the right one, by row from the camera.
struct Row {
  std::int32_t height;
  std::int32_t rise; // how far the dune climbs from the border outward
  std::uint8_t left;
  std::uint8_t right;
};
inline constexpr std::array<Row, kRows> kBorder{{
    {-320, 150, 0x68, 0x68}, {-140, 200, 0x68, 0x68}, {20, 200, 0x68, 0x68},    {120, 250, 0x68, 0x6A},
    {260, 300, 0x62, 0x70},  {350, 350, 0x5C, 0x78},  {450, 420, 0x5C, 0x7C},   {530, 500, 0x60, 0x78},
    {600, 600, 0x3C, 0x60},  {620, 700, 0x28, 0x4A},  {650, 800, 0x28, 0x3C},   {700, 850, 0x30, 0x38},
    {750, 850, 0x3C, 0x40},  {780, 850, 0x48, 0x48},  {800, 850, 0x50, 0x50},   {840, 900, 0x54, 0x54},
    {880, 950, 0x58, 0x58},  {900, 1000, 0x58, 0x58}, {920, 1050, 0x58, 0x58},  {940, 1050, 0x5C, 0x5C},
    {960, 1050, 0x5C, 0x5C}, {980, 1050, 0x5C, 0x5C}, {1000, 1050, 0x5C, 0x5C}, {1000, 1050, 0x5C, 0x5C},
}};
// The light the sheet reaches away from the beach's own shadows, the column where it starts to climb and to light up,
// and how many it takes.
inline constexpr std::int32_t kOpenLight = 0x60;
inline constexpr std::int32_t kClimbFrom = 4;
inline constexpr std::int32_t kClimbColumns = 7;

constexpr Vertex vertex(std::int32_t x, std::int32_t y, std::int32_t z, std::uint32_t light) {
  const auto ux = static_cast<std::uint32_t>(x) & 0xFFF8u;
  const auto uy = static_cast<std::uint32_t>(y) & 0xFFF8u;
  const auto uz = static_cast<std::uint32_t>(z) & 0xFFF8u;
  // z's bits 3-10 are the first word's top byte; 11-12 and 13-15 the second word's bits 1-2 and 16-18.
  return {.first = (((uz >> 3) & 0xFFu) << 24) | (light << 16) | (light << 8) | light,
          .second = (uy << 16) | ux | ((uz >> 10) & 0x6u) | ((uz << 3) & 0x70000u)};
}

constexpr std::array<Vertex, kSides * kSideVertices> buildVertices() {
  std::array<Vertex, kSides * kSideVertices> sheet{};
  for (std::uint32_t side = 0; side < kSides; ++side) {
    for (std::uint32_t row = 0; row < kRows; ++row) {
      for (std::uint32_t column = 0; column < kColumns; ++column) {
        const Row &border = kBorder[row];
        const std::int32_t climbed = std::clamp(static_cast<std::int32_t>(column) - kClimbFrom, 0, kClimbColumns);
        const std::int32_t light = side == 0u ? border.left : border.right;
        // A low swell keeps the crest from being a straight line.
        const std::int32_t swell = static_cast<std::int32_t>((column * 5u + row * 3u) % 7u) * 16 - 48;
        const std::int32_t x = kInner + static_cast<std::int32_t>(column) * kCell;
        sheet[(side * kRows + row) * kColumns + column] =
            vertex(side == 0u ? -x : x,
                   border.height + border.rise * climbed / kClimbColumns + swell,
                   kNear - static_cast<std::int32_t>(row) * kCell,
                   static_cast<std::uint32_t>(light + (kOpenLight - light) * climbed / kClimbColumns));
      }
    }
  }
  return sheet;
}

constexpr std::uint32_t kCells = kSides * (kRows - 1u) * (kColumns - 1u);

// Every vertex keeps one corner of the texture's triangle, (row + 2 * column) mod 3, in all the triangles around it, so
// the sand runs on across every edge.
constexpr Polygon triangle(std::array<std::uint32_t, 3> grid) {
  std::array<std::uint32_t, 3> corner{};
  for (const std::uint32_t at : grid) {
    corner[((at / kColumns) % kRows + 2u * (at % kColumns)) % 3u] = at;
  }
  return {.first = (corner[2] << 20) | (kSand << 8), .second = (corner[0] << 20) | (corner[1] << 8)};
}

constexpr std::array<Polygon, kCells * 2u> buildPolygons() {
  std::array<Polygon, kCells * 2u> sheet{};
  std::size_t next = 0;
  for (std::uint32_t side = 0; side < kSides; ++side) {
    for (std::uint32_t row = 0; row + 1u < kRows; ++row) {
      for (std::uint32_t column = 0; column + 1u < kColumns; ++column) {
        const std::uint32_t at = (side * kRows + row) * kColumns + column;
        sheet[next++] = triangle({at, at + 1u, at + kColumns});
        sheet[next++] = triangle({at + kColumns + 1u, at + 1u, at + kColumns});
      }
    }
  }
  return sheet;
}

constexpr auto kVertices = buildVertices();
constexpr auto kPolygons = buildPolygons();

} // namespace

bool isBeach(Core &core, std::uint32_t worldHeader) {
  for (std::uint32_t word = 0; word < kBeachHeader.size(); ++word) {
    if (core.mem_r32(worldHeader + word * 4u) != kBeachHeader[word]) {
      return false;
    }
  }
  return true;
}

std::span<const Vertex> vertices() {
  return kVertices;
}
std::span<const Polygon> polygons() {
  return kPolygons;
}

} // namespace crash1::beach_dunes
