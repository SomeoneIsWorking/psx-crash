#pragma once

#include <cstdint>

class Core;

namespace crash {

struct FrontEndFacts;

// The hub's save and load screens (CardC, whose text table Crash 2 and 3 share) as a player of this port sees them:
// four saves, not a memory card. The executable is changed as its first object is spawned, the card and its files
// untouched:
//  - a save over a used place always asks OVERWRITE?, which opens on NO; retail did not ask when the place held the
//    save last loaded or made;
//  - the card checks show no message (they are over in a few frames here), and the words speak of saved games.
class SaveScreens {
public:
  // An object of CardC's `entry` was spawned.
  static void spawned(Core &core, const FrontEndFacts &facts, std::uint32_t entry);
};

} // namespace crash
