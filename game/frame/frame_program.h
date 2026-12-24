#pragma once

#include "runtime/guest_function_range.h"

#include <cstdint>
#include <optional>
#include <span>

namespace crash {

// A title's scene table in guest RAM: `rows` rows of `rowBytes`, indexed by scene id; word 1 of a row masked by
// `sizeMask` is the scene header's byte size, zero for an id the title never loads.
struct SceneTable {
  std::uint32_t address;
  std::uint32_t rows;
  std::uint32_t rowBytes;
  std::uint32_t sizeMask;
  // Scenes whose files on the disc the game cannot load and never asks for.
  std::span<const std::uint32_t> leftovers{};
};

// The level's spawn points: `*levelHeader` is the resident level header, whose first word is the spawn count; the
// level load starts the player at the spawn `spawnIndex` names. A level whose id (the header word at `levelIdOffset`)
// is `warpRoomLevel` picks its own spawn from the level left; any other starts at the index the game left there,
// which it only ever sets below `carriedSpawns`.
struct SpawnPoints {
  std::uint32_t levelHeader;
  std::uint32_t spawnIndex;
  std::uint32_t levelIdOffset;
  std::uint32_t warpRoomLevel;
  std::uint32_t carriedSpawns;
};

// GpuUpdate's frame limiter: it skips both display waits once the VBlank counter its VSync callback bumps
// is `skipAfterFields` past the stamp in the displayed frame record (`*displayedFrame + stampOffset`).
struct FrameLimiter {
  std::uint32_t vblankCounter;
  std::uint32_t displayedFrame;
  std::uint32_t stampOffset;
  std::uint32_t skipAfterFields;
};

// A buffer swap outside GpuUpdate whose own VSync(0) is a display wait: Crash 1's scene loader shows its loading
// picture through one, twice per load.
struct DisplaySwap {
  GuestFunctionRange body;
  std::uint32_t afterVSync;
};

// A level loader's wait that draws its next loading frame only once the VBlank counter has moved past the displayed
// frame's stamp (the `limiter` words); between checks it calls `service`, which returns to `afterService`. The
// loading screen is up while the word at `loadingFrames` is non-negative.
struct LoaderPoll {
  std::uint32_t service;
  std::uint32_t afterService;
  std::uint32_t loadingFrames;
};

// One title's measured frame loop: where a host frame starts and ends, and the display waits between.
struct FrameProgram {
  GuestFunctionRange coreLoop;
  // CoreLoop's argument on its first entry: the scene it starts in.
  std::uint32_t initialScene;
  // Each host frame after the first resumes at `iteration.begin`.
  GuestFunctionRange iteration;
  // The override that ends a host frame, reached by the guest returning to `transitionReturn`: an empty
  // stub call (Crash 2) or the GpuUpdate return inside CoreLoop (Crash 1 and 3).
  GuestFunctionRange transition;
  std::uint32_t transitionReturn;
  GuestFunctionRange gpuUpdate;
  std::uint32_t firstVSync;
  std::uint32_t afterFirstVSync;
  std::uint32_t secondVSync;
  std::uint32_t afterVSync;
  // Empty when GpuUpdate always reaches at least one display wait.
  std::optional<FrameLimiter> limiter;
  // Empty when every display wait is inside GpuUpdate.
  std::optional<DisplaySwap> loadingSwap;
  // Empty when no loader polls the VBlank counter; needs `limiter`.
  std::optional<LoaderPoll> loaderPoll;
  std::uint32_t doneAddress;
  std::uint32_t sceneIdAddress;
  std::uint32_t sceneRequestAddress;
  SceneTable sceneTable;
  // Empty when the spawn points are not measured.
  std::optional<SpawnPoints> spawns;
  std::uint32_t rootCounterIncrement;
  std::uint32_t setRootCounter;
  std::uint32_t startRootCounter;
  std::uint32_t stopRootCounter;
};

} // namespace crash
