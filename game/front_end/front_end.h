#pragma once

#include "front_end/game_save.h"
#include "front_end/menu_continue.h"

namespace crash {

// The title scene and save owners of a title with FrontEndFacts.
struct FrontEnd {
  explicit FrontEnd(const FrontEndFacts &facts) : gameSave(facts), menuContinue(facts) {}

  GameSave gameSave;
  MenuContinue menuContinue;
  // The title menu is on screen: spawned, and no scene asked for since.
  bool menuUp = false;
  // A boot logo Start leaves is on screen.
  bool logoUp = false;
};

} // namespace crash
