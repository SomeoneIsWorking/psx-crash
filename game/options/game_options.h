#pragma once

#include "game_runtime.h"

#include <cstdint>
#include <optional>
#include <span>

class Core;

namespace crash {

// Where a title keeps its own options: words among its GOOL globals, which its card saves carry too.
struct GameOptionFacts {
  std::uint32_t mono; // 0 stereo, kMono mono
  std::uint32_t effectsVolume;
  std::uint32_t musicVolume;
  std::uint32_t fullVolume; // 100% on the options page
  // A new game's music is at three quarters (Crash 3), so its music volume is a setting of its own; the others start
  // full and share one.
  bool quieterMusic = false;
  // The routines that take a changed volume as (volume * 0x3FFF) >> 8, for a title whose sound update reads the words
  // on its title screen only (Crash 1); empty where it follows them everywhere.
  struct Appliers {
    std::uint32_t effects;
    std::uint32_t music;
  };
  std::optional<Appliers> appliers;
  // The word whose bit 0 is the jetpack's DIRECT steering (Crash 2).
  std::optional<std::uint32_t> padOptions;
  // The word that is 0 while the game may not be paused. A script that quiets the music for a speech or a game over
  // clears it first and puts both back (Crash 2 and 3).
  std::optional<std::uint32_t> pauseAllowed;
  // The game counts its boxes only on the box screen after a level (Crash 1): the port's own counter is offered.
  bool noBoxCounter = false;
};

// The game's own options, held in the port's settings file and shown as rows of its menu. The title's words follow the
// settings: a new game or a loaded save that brings other values is given the settings' at the next frame start.
class GameOptions {
public:
  explicit GameOptions(const GameOptionFacts &facts) : facts_(facts) {}

  // The menu rows of a title: the sound rows, the jetpack's and the box counter's for a title that has them.
  static std::span<const psx::game::TitleIntSetting> settings(const GameOptionFacts &facts);

  // The box counter shows the level's total (BoxCounter).
  static bool boxTotal();
  // The port's box counter shows, in a title without one (crash1::BoxHud).
  static bool boxCounter();

  // Before the guest's turn.
  void frameStart(Core &core);

private:
  // Whether a script holds the music below the setting's volume.
  [[nodiscard]] bool musicQuieted(Core &core) const;
  [[nodiscard]] std::uint32_t volumeWord(long percent) const;
  void followVolume(Core &core, const char *name, std::uint32_t word, long percent, std::uint32_t applier) const;

  const GameOptionFacts &facts_;
  // The music volume the word held on its own at a frame start: the setting's, past the boot's own.
  std::optional<std::uint32_t> settledMusic_;
};

} // namespace crash
