#pragma once

#include <cstdint>
#include <optional>

class Core;

// Crash 1's title engine (crash-bandicoot-decomp src/main/engine/state.c): the screens of level 0x19 (logos, menus,
// the island map), each loaded by Title_LoadState and left when a screen's GOOL object stores the next one's number.
namespace crash1::title {

// gp_pbak_mode: 0x19 while the title level runs.
inline constexpr std::uint32_t kLevelMode = 0x80056710u;
inline constexpr std::uint32_t kTitleLevel = 0x19u;
// gp_title (gp 0x800563FC + 0x2E4): Title_Init's state; word35D0 the loaded screen, word35D4 the one requested.
inline constexpr std::uint32_t kStatePointer = 0x800566E0u;
inline constexpr std::uint32_t kLoadedScreen = 0x35D0u;
inline constexpr std::uint32_t kRequestedScreen = 0x35D4u;
// g_island_cam_state, GOOL global 18: the screen an object asks for; Title_Update requests it when it differs.
inline constexpr std::uint32_t kScreenRequest = 0x800618D4u;

inline constexpr std::uint32_t kLoadState = 0x80031EB4u;     // Title_LoadState
inline constexpr std::uint32_t kLoadNextState = 0x80031BF8u; // Title_LoadNextState, the title level's open

// g_pad_driver_state.slots[0].word00: the buttons Pad_Update saw pressed this frame, in the BIOS word's byte order.
inline constexpr std::uint32_t kPadPressed = 0x8005E71Cu;
inline constexpr std::uint32_t kStartButton = 0x0800u;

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
