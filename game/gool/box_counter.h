// box_counter.h: Crash 2's box counter with the level's total (plan 0085). The game shows the broken boxes alone;
// Crash 3 shows them out of the total with the same object. An option, off by default; guest code is unchanged.
#pragma once

#include <cstdint>

class Core;

namespace crash {

struct BoxCounterFacts {
  // Gfx_DrawObjectText(object, animation, frame, ordering table, side), which prints the object's top stack value into
  // the animation's text.
  std::uint32_t drawText;
  std::uint32_t dispC;         // the EID of the counters and their digits
  std::uint32_t digitsSubtype; // the text a counter spawns
  std::uint32_t boxesSubtype;  // the box counter
  std::uint32_t total;         // the level's boxes, 24.8: what the level's end holds the broken ones against
};

class BoxCounter {
public:
  static void registerOverrides(Core &core, const BoxCounterFacts &facts);

private:
  static void drawText(Core *core);
};

} // namespace crash
