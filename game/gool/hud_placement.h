// hud_placement.h — where a HUD object stands in a wide picture: one at the left or right of the 4:3 picture moves to
// that side of the drawn one, its parts with it; one at the centre stays. While the touch controls show, one at
// the top left still goes out, one at the lower right moves clear of the thumb's buttons, and the others stay. A pickup
// flying to a counter goes from its spawner's move to the counter's on the way. At 4:3 nothing moves.
#pragma once

#include "gool/hud_facts.h"

#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace crash {

class HudPlacement {
public:
  explicit HudPlacement(const HudFacts &facts) : facts_(facts) {}

  // The columns `object`'s packets move by, 0 for one that is not at a side of the HUD.
  [[nodiscard]] int shift(Core &core, std::uint32_t object);

private:
  struct Point {
    double x = 0.0;
    double y = 0.0;
  };
  // Where a flight began and the columns its spawner was moved by, by the object and its state's start tick.
  struct Flight {
    std::uint32_t object = 0;
    std::uint32_t since = 0;
    Point start;
    int from = 0;
  };

  [[nodiscard]] Point pointAt(Core &core, std::uint32_t address) const;
  [[nodiscard]] std::uint32_t entryOf(Core &core, std::uint32_t object) const;
  // The element's columns, or empty when `object` is no HUD element.
  [[nodiscard]] std::optional<int> elementShift(Core &core, std::uint32_t object) const;
  // How the flight `object` is on began; the real draw records it and a replay reads it.
  [[nodiscard]] std::optional<Flight> flightStart(Core &core, std::uint32_t object);

  const HudFacts &facts_;
  std::vector<Flight> flights_;
};

} // namespace crash
