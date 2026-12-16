#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class Core;
class Game;

namespace crash2 {

// Crash 2's save is one 0x2A4-byte slot record (crash2-decomp src/game/800345C8.c, four of them in g_SaveState from
// 0x6F4). The warp room's card screen (CardC, scene 2) fills it: its loc_023D stores GOOL globals into record words,
// Save_StoreSlot copies the 0x200-byte progress table D_80069718 to 0x60 and Save_SetSlotName the name to 0xC; its
// loc_02D9 loads one back after Sys_ResetGameInfo, and Save_LoadSlot the table and name.
//
// Retail saves only from that screen, and g_SaveState exists only while it is up. Here the record is built the same
// way from the globals on the first frame after the warp room opens from a level (Nsf_OpenLevel 2), and kept as the
// newest host copy (psxport CardAutosave, host files only, the card untouched). CONTINUE loads it with the same steps
// as the card screen's load as the warp room opens.
class GameSave {
public:
  static constexpr std::uint32_t kRecordBytes = 0x2A4u;

  static void registerOverrides(Game &game);
  static std::optional<std::vector<std::uint8_t>> newest(Core &core);

  // The debug autosave: armed by the control channel, written at the next frame start.
  std::string armAutosave();
  void frameStart(Core &core);

private:
  static void openLevel(Core *core);
  static void autosave(Core &core);
  static void load(Core &core, const std::vector<std::uint8_t> &record);

  bool armed_ = false;
  // The warp room opened from a level since the last frame start.
  bool opened_ = false;
  std::uint32_t level_ = 0;
};

} // namespace crash2
