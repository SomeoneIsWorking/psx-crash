#pragma once

class Core;
class Game;

namespace crash {

struct FrontEndFacts;

// OPTIONS in the pause menu opens the port's menu, which holds the game's own options too (psxport plan 0281).
// Retail's pause menu is a DispC object: its rows run in one state, and OPTIONS changes to the options page's, which
// changes back when it is left. That change is answered with the port's menu and the rows' state entered again, as
// leaving retail's page enters it.
class OptionsRow {
public:
  static void registerOverrides(Game &game, const FrontEndFacts &facts);

private:
  static void changeState(Core *core);
};

} // namespace crash
