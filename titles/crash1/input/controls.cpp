#include "crash1/input/controls.h"

#include "core.h"
#include "crash1/title/title_screen.h"
#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>
#include <cstdint>
#include <optional>

namespace crash1 {
namespace {

using namespace psx::input;

// A prompt shows the first key of the first action of its button. The ids carry the game because one settings file
// holds the keys of all three.
constexpr std::array kLayout{
    KeyBinding{"c1_jump", "Jump", kButtonCross, {SDL_SCANCODE_SPACE}, {kPadSouth}},
    KeyBinding{"c1_spin", "Spin", kButtonSquare, {kMouseLeft, SDL_SCANCODE_J, SDL_SCANCODE_LSHIFT}, {kPadWest}},
    // Circle spins as Square does, and on the save screen picks another place.
    KeyBinding{"c1_spin_2", "Spin, Pick Save Slot", kButtonCircle, {SDL_SCANCODE_E, kMouseRight}, {kPadEast}},
    KeyBinding{
        "c1_back", "Back, Show Counters", kButtonTriangle, {SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_TAB}, {kPadNorth}},
    KeyBinding{"c1_confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"c1_pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
    KeyBinding{"c1_leave", "Leave Level", kButtonSelect, {SDL_SCANCODE_Q}, {kPadBack}},
};

// Back is for the save and password screens and Leave Level for the levels, so one of the two shows. The counters show
// by themselves when they change.
constexpr std::uint32_t kBack = 1u << 3u;
constexpr std::uint32_t kLeave = 1u << 4u;
// The way to the port's menu while the game is paused: Crash 1's pause has no rows.
constexpr std::uint32_t kOptions = 1u << 5u;
constexpr std::array kTouch{
    TouchButton{"c1_jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.1F, 1.5F},
    TouchButton{"c1_spin", "roll", kButtonSquare, TouchCorner::BottomRight, 2.7F, 1.0F, 1.35F},
    TouchButton{"c1_pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
    TouchButton{"c1_back", "back", kButtonTriangle, TouchCorner::TopRight, 0.4F, 1.6F, 0.8F},
    TouchButton{"c1_leave", "map", kButtonSelect, TouchCorner::TopRight, 1.6F, 0.4F, 0.8F},
    TouchButton{"c1_options", "options", 0, TouchCorner::TopRight, 1.6F, 1.6F, 0.8F},
};

// DispC's test for Select beside Crash's own state: the play flags have this bit where a level cannot be left.
constexpr std::uint32_t kPlayFlags = exe::g_game_state;
constexpr std::uint32_t kNoLeaving = 0x2000u;
// CORE_Loop's pause object (PauseStateView::pause_object): its address while Start holds a level still, else 0.
constexpr std::uint32_t kPauseObject = exe::g_pause_state + 0xACCu;

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch};
}

std::uint32_t touchButtonsShown(Core &core) {
  const std::optional<std::uint32_t> screen = title::loadedScreen(core);
  const bool back = screen && *screen != title::kIslandMap;
  const bool leave = !screen && (core.mem_r32(kPlayFlags) & kNoLeaving) == 0u;
  const bool paused = !screen && core.mem_r32(kPauseObject) != 0u;
  return ~((back ? 0u : kBack) | (leave ? 0u : kLeave) | (paused ? 0u : kOptions));
}

// A pause here is a held picture without rows, so in a level Esc opens the port's menu, which holds the game too.
psx::input::EscapeStep escapeStep(Core &core) {
  const std::optional<std::uint32_t> screen = title::loadedScreen(core);
  const bool page = screen && *screen != title::kMainMenu && *screen != title::kIslandMap;
  return page ? psx::input::EscapeStep::back(kButtonTriangle) : psx::input::EscapeStep{};
}

bool skippable(Core &core) {
  const std::optional<std::uint32_t> screen = title::loadedScreen(core);
  return screen == title::kSonyPresents || screen == title::kUniversal || screen == title::kNaughtyDog;
}

} // namespace crash1
