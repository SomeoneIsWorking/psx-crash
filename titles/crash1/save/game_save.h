#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class Core;
class Game;

namespace crash1 {

// Crash 1's save is one 128-byte record (crash-bandicoot-decomp src/main/engine/card.c): Card_SaveGlobals packs the
// progress, lives, gems, keys and audio settings into it with its checksum, Card_PartWrite writes it to the card five
// times, Card_LoadGlobals checks the checksum and unpacks it after a reset (Level_ResetGlobals).
//
// Retail saves only from its save screens. Here every record Card_SaveGlobals builds becomes the newest host copy
// (psxport CardAutosave, host files only, the card untouched): the player's card saves without the icon, and an
// autosave with it on the first frame after the title level opens on the island map, which is how a level returns
// there (Title_LoadNextState; a menu reaches the map through Title_LoadState instead).
class GameSave {
public:
  static constexpr std::uint32_t kRecordBytes = 0x80u;

  static void registerOverrides(Game &game);
  // The newest copy when Card_Checksum still holds over it.
  static std::optional<std::vector<std::uint8_t>> newest(Core &core);
  // Card_LoadGlobals over `record`; false when the game refused it.
  static bool load(Core &core, const std::vector<std::uint8_t> &record);

  // The debug autosave: armed by the control channel, written at the next frame start.
  std::string armAutosave();
  void frameStart(Core &core);

private:
  static void saveGlobals(Core *core);
  static void loadNextState(Core *core);
  void autosave(Core &core);

  bool autosaving_ = false;
  bool armed_ = false;
  // Title_LoadNextState ran since the last frame start.
  bool opened_ = false;
};

} // namespace crash1
