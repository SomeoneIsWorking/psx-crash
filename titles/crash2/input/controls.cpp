#include "crash2/input/controls.h"

#include "core.h"
#include "crash2/entry/executable_symbols.h"
#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstdint>

namespace crash2 {
namespace {

using namespace psx::input;

// The jetpack flies forward with Cross or R1 and back with Circle or L1, so the shoulders and triggers fly it too. The
// ids carry the game because one settings file holds the keys of all three.
constexpr std::array kLayout{
    KeyBinding{"c2_jump", "Jump, Fly Forward", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K}, {kPadSouth}},
    KeyBinding{"c2_spin", "Spin", kButtonSquare, {kMouseLeft, SDL_SCANCODE_J, SDL_SCANCODE_E}, {kPadWest}},
    // Circle goes back in the port's menu alone. Ahead of the crouch, so the menu names this key.
    KeyBinding{"c2_back", "Back", kButtonCircle, {SDL_SCANCODE_BACKSPACE}, {}},
    KeyBinding{"c2_crouch",
               "Crouch, Slide, Fly Back",
               kButtonCircle,
               {SDL_SCANCODE_LCTRL, SDL_SCANCODE_C, SDL_SCANCODE_L},
               {kPadEast}},
    KeyBinding{
        "c2_forward", "Fly Forward, Crouch", kButtonR1, {SDL_SCANCODE_LSHIFT}, {kPadRightShoulder, kPadRightTrigger}},
    KeyBinding{"c2_backward", "Fly Back", kButtonL1, {SDL_SCANCODE_X}, {kPadLeftShoulder, kPadLeftTrigger}},
    KeyBinding{"c2_counters", "Show Counters", kButtonTriangle, {SDL_SCANCODE_TAB, SDL_SCANCODE_I}, {kPadNorth}},
    KeyBinding{"c2_confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"c2_pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
    KeyBinding{"c2_leave", "Leave Level (Paused)", kButtonSelect, {SDL_SCANCODE_Q, SDL_SCANCODE_RSHIFT}, {kPadBack}},
};

// Fruit and lives show by themselves when they change, so the counters' button is the player's to add.
// The pause menu takes the stick, Jump and Pause alone.
constexpr std::uint32_t kNotInPause = 1u << 1u | 1u << 2u; // Spin, Crouch
constexpr std::array kTouch{
    TouchButton{"c2_jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.1F, 1.5F},
    TouchButton{"c2_spin", "roll", kButtonSquare, TouchCorner::BottomRight, 2.7F, 1.0F, 1.3F},
    TouchButton{"c2_crouch", "crouch", kButtonCircle, TouchCorner::BottomRight, 1.0F, 2.75F, 1.2F},
    TouchButton{"c2_pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"c2_counters", "view", kButtonTriangle, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F, false, false, true},
};

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

std::uint32_t touchButtonsShown(Core &core) {
  return core.mem_r32(exe::g_Paused) != 0u ? ~kNotInPause : ~0u;
}

} // namespace crash2
