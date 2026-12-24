// play_controls.h — what the player's controls press in Crash 3 where a place needs other buttons than its levels on
// foot: the machines on a keyboard, and the fruit bazooka, which the mouse aims and the spin button fires.
#pragma once

#include <string>

class Core;

namespace crash3 {

// Changes this pad frame's buttons before the guest reads them, and moves the bazooka's sight by the mouse.
void playControls(Core &core);

// The controls a text names in words: "HOLD L2 BUTTON TO RAISE GUN," becomes "HOLD RIGHT MOUSE TO RAISE GUN,".
void nameButtons(Core &core, std::string &text);

} // namespace crash3
