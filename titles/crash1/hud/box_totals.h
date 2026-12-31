// box_totals.h — how many boxes each level has, as the game's own box screen knows it: GamOC state 14 is a chain of
// "this level's id, then this many boxes" (crash-bandicoot-decomp src/gool/GamOC.gool), read from the player's disc.
#pragma once

#include <cstdint>
#include <map>

namespace psx::cd {
class Disc;
} // namespace psx::cd

namespace crash1 {

class BoxTotals {
public:
  // 0 for a level the box screen does not name. The disc is read the first time.
  [[nodiscard]] std::uint32_t of(psx::cd::Disc &disc, std::uint32_t level);

private:
  void read(psx::cd::Disc &disc);

  bool read_ = false;
  std::map<std::uint32_t, std::uint32_t> totals_;
};

} // namespace crash1
