#include "crash3/input/controls.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "crash3/input/play_controls.h"
#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace crash3 {
namespace {

using namespace psx::input;

// PlayControls moves these on the machines and while the bazooka is aimed. The ids carry the game because one settings
// file holds the keys of all three.
constexpr std::array kLayout{
    KeyBinding{"c3_jump", "Jump, Accelerate", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K}, {kPadSouth}},
    KeyBinding{"c3_spin", "Spin, Fire, Brake", kButtonSquare, {kMouseLeft, SDL_SCANCODE_J, SDL_SCANCODE_E}, {kPadWest}},
    // Circle goes back in the port's menu alone. Ahead of the crouch, so the menu names this key.
    KeyBinding{"c3_back", "Back", kButtonCircle, {SDL_SCANCODE_BACKSPACE}, {}},
    KeyBinding{"c3_crouch",
               "Crouch, Slide, Body Slam",
               kButtonCircle,
               {SDL_SCANCODE_LCTRL, SDL_SCANCODE_C, SDL_SCANCODE_L},
               {kPadEast, kPadRightShoulder}},
    KeyBinding{"c3_run", "Run (Speed Shoes)", kButtonR2, {SDL_SCANCODE_LSHIFT}, {kPadRightTrigger}},
    KeyBinding{"c3_aim", "Aim (Fruit Bazooka)", kButtonL2, {kMouseRight, SDL_SCANCODE_V}, {kPadLeftTrigger}},
    KeyBinding{"c3_counters", "Counters, Skip Talk", kButtonTriangle, {SDL_SCANCODE_TAB, SDL_SCANCODE_I}, {kPadNorth}},
    KeyBinding{"c3_confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"c3_pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
    KeyBinding{"c3_leave", "Leave Level (Paused)", kButtonSelect, {SDL_SCANCODE_Q, SDL_SCANCODE_RSHIFT}, {kPadBack}},
};

// The pause menu takes the stick, Jump and Pause alone.
constexpr std::uint32_t kNotInPause = 1u << 1u | 1u << 2u; // Spin, Crouch
// Run, Aim and Skip Talk show while they mean something (touchButtonsShown).
constexpr std::uint32_t kRun = 1u << 3u;
constexpr std::uint32_t kAim = 1u << 4u;
constexpr std::uint32_t kSkip = 1u << 6u;
// Aim is the left thumb's, above the stick. Run and Aim stay on after a tap, so the thumb is free to jump, to move the
// sight and to fire.
constexpr std::array kTouch{
    TouchButton{"c3_jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.1F, 1.5F},
    TouchButton{"c3_spin", "roll", kButtonSquare, TouchCorner::BottomRight, 2.7F, 1.0F, 1.3F, true},
    TouchButton{"c3_crouch", "crouch", kButtonCircle, TouchCorner::BottomRight, 1.0F, 2.75F, 1.2F},
    TouchButton{"c3_run", "turbo", kButtonR2, TouchCorner::BottomRight, 2.4F, 2.4F, 1.0F, false, true},
    TouchButton{"c3_aim", "target", kButtonL2, TouchCorner::TopLeft, 0.6F, 2.3F, 0.95F, false, true},
    TouchButton{"c3_pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"c3_counters", "next", kButtonTriangle, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
};

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch, .look = true};
}

std::uint32_t touchButtonsShown(Core &core) {
  if (core.mem_r32(exe::g_Paused) != 0u) {
    return ~(kNotInPause | kRun | kAim | kSkip);
  }
  const Powers powers = powersNow(core);
  return ~((powers.speedShoes ? 0u : kRun) | (powers.bazooka ? 0u : kAim) | (triangleGoesOn(core) ? 0u : kSkip));
}

} // namespace crash3
