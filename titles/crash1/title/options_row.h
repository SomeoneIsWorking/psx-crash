#pragma once

#include <cstdint>

class Core;

namespace crash1 {

// OPTIONS on the main menu opens the port's menu, which holds the game's own options too (psxport plan 0281).
// Retail's row stores screen 6, Opt0C's options screen, in the screen request and stops the menu's loop
// (crash-bandicoot-decomp src/gool/GamOC.gool loc_0537). Its two words are changed while the menu's screen is up: the
// screen number goes to a register of the menu object that its state does not use, and the loop goes on.
class OptionsRow {
public:
  // GOOL_CreateObject made the main menu's object.
  void menuCreated(Core &core, std::uint32_t menu);
  // Before the guest's turn: opens the port's menu when the row was chosen, and holds the demo's wait while it is up.
  void frameStart(Core &core) const;
  // The menu's screen is being replaced.
  void menuClosed(Core &core);

private:
  std::uint32_t menu_ = 0;
  std::uint32_t executable_ = 0;
};

} // namespace crash1
