#pragma once

#include <cstdint>

class Core;

namespace crash2 {

// Start on the boot screens. TitOC's root (scene 0x3C, state 0) spawns the Universal logo (subtype 2, state 7), the
// Naughty Dog logo (subtype 6, state 8) and the flyby (subtype 15, state 9) one after another; each trans takes
// Start (pad 0x083840) only once the screen has run its hold (data[44] 90, data[28] 60, data[83] 81 frames), then
// ends through its own exit, the sound fade and event 3584 to the root. The hold's compare is made against 0, so
// Start takes that same exit from the first frame.
class LogoSkip {
public:
  // A TitOC object was spawned from `entry`: its code gets the change unless it already holds it.
  static void titleSpawned(Core &core, std::uint32_t entry);
};

} // namespace crash2
