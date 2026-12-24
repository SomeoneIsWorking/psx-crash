#include "crash1/input/controls.h"

#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace crash1 {
namespace {

using namespace psx::input;

// A prompt shows the first key of the first action of its button. The ids carry the game because one settings file
// holds the keys of all three.
constexpr std::array kLayout{
    KeyBinding{"c1_jump", "Jump", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K}, {kPadSouth}},
    KeyBinding{"c1_spin", "Spin", kButtonSquare, {kMouseLeft, SDL_SCANCODE_J, SDL_SCANCODE_LSHIFT}, {kPadWest}},
    // Circle spins as Square does, and on the save screen picks another place.
    KeyBinding{
        "c1_spin_2", "Spin, Pick Save Slot", kButtonCircle, {SDL_SCANCODE_E, kMouseRight, SDL_SCANCODE_L}, {kPadEast}},
    KeyBinding{"c1_back",
               "Back, Show Counters",
               kButtonTriangle,
               {SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_TAB, SDL_SCANCODE_I},
               {kPadNorth}},
    KeyBinding{"c1_confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"c1_pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
    KeyBinding{"c1_leave", "Leave Level", kButtonSelect, {SDL_SCANCODE_Q, SDL_SCANCODE_RSHIFT}, {kPadBack}},
};

// The port's menu button stands at 2.8 in the top row.
constexpr std::array kTouch{
    TouchButton{"c1_jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.1F, 1.5F},
    TouchButton{"c1_spin", "roll", kButtonSquare, TouchCorner::BottomRight, 2.7F, 1.0F, 1.35F},
    TouchButton{"c1_pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"c1_back", "back", kButtonTriangle, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
    TouchButton{"c1_leave", "map", kButtonSelect, TouchCorner::TopRight, 4.0F, 0.4F, 0.8F},
};

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

} // namespace crash1
