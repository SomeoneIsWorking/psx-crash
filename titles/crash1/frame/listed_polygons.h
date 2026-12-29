// listed_polygons.h — the world polygons an in-between draws. The disc's sort list names what the camera sees from one
// point of its path, so a polygon leaves the list the tick it leaves the picture; halfway there it still reaches into
// it, and drawing the newer tick's list alone left a gap along the picture's edge. A replay draws what either tick
// lists.
#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace crash1 {

class ListedPolygons {
public:
  // A list as the world routines walk it: a count, then an entry a polygon, its world in the top 4 bits.
  static constexpr std::uint32_t kEntries = 4u;
  static constexpr std::uint32_t kWorlds = 8u;
  // The level header each world index stands for in the camera's zone, 0 for none.
  using Worlds = std::array<std::uint32_t, kWorlds>;

  // The real world draw's list.
  void drew(Core &core, std::uint32_t list, const Worlds &worlds);
  // The list a replay draws instead of the newest: that list, and each polygon only the tick before listed right after
  // the one it followed there. Empty when the tick before listed no other.
  [[nodiscard]] std::span<const std::uint16_t> both();

private:
  struct Drawn {
    std::vector<std::uint16_t> entries;
    Worlds worlds{};
  };
  Drawn before_;
  Drawn now_;
  std::vector<std::uint16_t> both_;
};

} // namespace crash1
