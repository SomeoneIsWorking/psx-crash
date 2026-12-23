#pragma once

#include <cstdint>

class Core;

namespace crash1 {

// The save and load screens, CardC's (crash-bandicoot-decomp src/gool/CardC.gool), as a player of this port sees
// them: lists of saves. Its executable is changed when the game creates it, the card and its files untouched:
//  - a save goes straight to the list. Retail's SELECT A SAVE OPTION (state 28) is passed by; its UPDATE SAVED GAME
//    wrote over the last save without asking, and its other two rows are on the list too (a place, PASSWORD);
//  - the words speak of saved games, and the card checks, over in a few frames here, say nothing.
// The list opens on the save made last when loading, and on the first free place when saving; retail opens both on
// place 1. Writing over a save keeps the game's own question (state 25), which opens on NO.
class SaveScreens {
public:
  // CardC, and the subtype of the first child its screens' own object makes (state 0). That object may come from the
  // zone (Gool_ObjectSpawn), so it is known by this child, made through GOOL_CreateObject.
  static constexpr std::uint32_t kExecutable = 57u;
  static constexpr std::uint32_t kFirstChildSubtype = 35u;

  // The object `screen` runs CardC's screens and made its first child.
  void opened(Core &core, std::uint32_t screen);
  void frameStart(Core &core);

private:
  std::uint32_t screen_ = 0;     // the CardC object that runs the screens
  std::uint32_t executable_ = 0; // its executable
  std::uint32_t trans_ = 0;      // the trans code its state ran last frame
  std::uint32_t place_ = 0;      // the place the list was left on
};

} // namespace crash1
