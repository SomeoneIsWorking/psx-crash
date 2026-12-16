#pragma once

#include <cstdint>

class Core;
class Game;

namespace crash1 {

// The main menu's CONTINUE. Retail's menu is GamOC state 8 (subtype 21, crash-bandicoot-decomp src/gool/GamOC.gool
// loc_049E): it spawns one text row per item, START, LOAD GAME, PASSWORD, OPTIONS, and a fifth, TEST SAVE SYSTEM,
// when debug global 68 is set; Start on row a0 stores the screen that row leads to (START the island map, 15).
//
// With a held save, the menu's executable is changed for that screen only: five rows, CONTINUE (the game-over
// prompt's "CONTINUE?" with its mark blanked), START, LOAD GAME, PASSWORD, OPTIONS, the cursor on CONTINUE; rows
// 0 and 1 both take START's store, the others their own. CONTINUE then puts the newest save in with
// Card_LoadGlobals before the island map loads, as LOAD GAME's card load does before the same store.
class MenuContinue {
public:
  static void registerOverrides(Game &game);
  // At a frame start: the menu row the map was asked from.
  void frameStart(Core &core);

private:
  static void createObject(Core *core);
  static void loadState(Core *core);
  void menuCreated(Core &core, std::uint32_t menu);
  void restore(Core &core);

  // The menu object and its executable while the change is in force.
  std::uint32_t menu_ = 0;
  std::uint32_t executable_ = 0;
  bool chosen_ = false;
};

} // namespace crash1
