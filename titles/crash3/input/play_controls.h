// play_controls.h — what the player's controls press in Crash 3 where a place needs other buttons than its levels on
// foot: the machines on a keyboard, and the fruit bazooka, which the mouse aims and the spin button fires.
#pragma once

#include <string>

class Core;

namespace crash3 {

// Changes this pad frame's buttons before the guest reads them, and moves the bazooka's sight by the mouse.
void playControls(Core &core);

// The bosses' powers that have a button of their own, while Crash can use them.
struct Powers {
  bool speedShoes = false;
  bool bazooka = false;
};
Powers powersNow(Core &core);
// A talking head or a boss's reward page is up: Triangle passes over it.
bool triangleGoesOn(Core &core);

// The controls a text names in words: "HOLD L2 BUTTON TO RAISE GUN," becomes "HOLD RIGHT MOUSE TO RAISE GUN,".
void nameButtons(Core &core, std::string &text);

} // namespace crash3
