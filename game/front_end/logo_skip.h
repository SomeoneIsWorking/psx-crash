#pragma once

#include <cstdint>

class Core;

namespace crash {

struct FrontEndFacts;

// Start on the boot logos and the opening film. TitOC's root spawns each logo screen in turn, and IntOC plays the film;
// each trans takes its button only once the screen has run its hold, then ends through its own exit, the sound fade and
// the event to the root. The hold's compare is made against 0, so the press takes that same exit from the first frame.
class LogoSkip {
public:
  // An object was spawned from `entry`, TitOC or IntOC: its code gets the change unless it already holds it.
  static void spawned(Core &core, const FrontEndFacts &facts, std::uint32_t entry);
};

} // namespace crash
