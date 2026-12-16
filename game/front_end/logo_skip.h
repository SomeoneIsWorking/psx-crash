#pragma once

#include <cstdint>

class Core;

namespace crash {

struct FrontEndFacts;

// Start on the boot logos. TitOC's root spawns each logo screen in turn; each trans takes Start only once the screen
// has run its hold, then ends through its own exit, the sound fade and the event to the root. The hold's compare is
// made against 0, so Start takes that same exit from the first frame.
class LogoSkip {
public:
  // A TitOC object was spawned from `entry`: its code gets the change unless it already holds it.
  static void titleSpawned(Core &core, const FrontEndFacts &facts, std::uint32_t entry);
};

} // namespace crash
