#pragma once

#include "crash1/entry/executable_symbols.h"

#include <cstdint>
#include <optional>

class Core;

// Crash 1's title engine (crash-bandicoot-decomp src/main/engine/state.c): the screens of level 0x19 (logos, menus,
// the island map), each loaded by Title_LoadState and left when a screen's GOOL object stores the next one's number.
namespace crash1::title {

// gp_pbak_mode: 0x19 while the title level runs.
inline constexpr std::uint32_t kLevelMode = exe::gp_pbak_mode;
inline constexpr std::uint32_t kTitleLevel = 0x19u;
// Title_Init's state; word35D0 the loaded screen, word35D4 the one requested.
inline constexpr std::uint32_t kStatePointer = exe::gp_title;
inline constexpr std::uint32_t kLoadedScreen = 0x35D0u;
inline constexpr std::uint32_t kRequestedScreen = 0x35D4u;
// g_island_cam_state, GOOL global 18: the screen an object asks for; Title_Update requests it when it differs.
inline constexpr std::uint32_t kScreenRequest = exe::g_island_cam_state;

inline constexpr std::uint32_t kLoadState = exe::Title_LoadState;
inline constexpr std::uint32_t kLoadNextState = exe::Title_LoadNextState; // the title level's open

// g_pad_driver_state.slots[0].word00: the buttons Pad_Update saw pressed this frame, in the BIOS word's byte order.
inline constexpr std::uint32_t kPadPressed = exe::g_gool_pads;
inline constexpr std::uint32_t kStartButton = 0x0800u;
inline constexpr std::uint32_t kCrossButton = 0x0040u;

enum Screen : std::uint32_t {
  kMainMenu = 5,
  kUniversal = 7,
  kNaughtyDog = 8,
  kSonyPresents = 10,
  kIslandMap = 15,
};

// The screen Title_LoadState loaded (or is loading); none outside the title level.
std::optional<std::uint32_t> loadedScreen(Core &core);
// The loaded screen with no other one asked for.
bool settledOn(Core &core, std::uint32_t screen);

} // namespace crash1::title
