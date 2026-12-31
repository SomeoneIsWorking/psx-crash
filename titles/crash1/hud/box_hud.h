// box_hud.h — a box counter in Crash 1's HUD, which has none: the boxes broken out of the level's, beside a turning
// crate. It is one more of the game's own counters (DispC subtype 0, the lives'), so it comes in with the others or
// when a box breaks and leaves as they do; its picture, place and text are the port's.
#pragma once

#include "crash1/hud/box_totals.h"

#include <cstdint>

class Core;

namespace crash1 {

class BoxHud {
public:
  static void registerOverrides(Core &core);

  // Before the frame's objects run.
  void frameStart(Core &core);

  // Whether `object` is the counter, whose lit model stands on the screen; its place, its turn and its light go to the
  // GTE then, as Gfx_CalcObjectMatrices leaves them for a model in the world.
  static bool placeModel(Core &core, std::uint32_t object);

private:
  static void drawText(Core *core);
  void drawCount(Core &core);
  void dress(Core &core, std::uint32_t counter) const;

  BoxTotals totals_;
  std::uint32_t total_ = 0;
};

} // namespace crash1
