#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class Core;
class Game;

namespace crash {

struct FrontEndFacts;

// The save is one slot record of the card's save state. The hub's card screen (CardC) fills it: it stores GOOL
// globals into record words, its card code copies the progress table and the name in; its load puts them back after
// Sys_ResetGameInfo.
//
// Retail saves only from that screen, and the save state exists only while it is up. Here the record is built the
// same way from the globals on the first frame after the hub opens from a level, with what the level won already in it,
// and kept as the newest host copy (psxport CardAutosave, host files only, the card untouched). A save by hand is kept
// the same way, so the newest copy is the newest save of either kind. CONTINUE loads it with the same steps as the card
// screen's load as the hub opens.
class GameSave {
public:
  explicit GameSave(const FrontEndFacts &facts) : facts_(facts) {}

  static void registerOverrides(Game &game, const FrontEndFacts &facts);
  static std::optional<std::vector<std::uint8_t>> newest(Core &core, const FrontEndFacts &facts);

  // The debug autosave: armed by the control channel, written at the next frame start.
  std::string armAutosave();
  void frameStart(Core &core);

private:
  static void openLevel(Core *core);
  static void cardCommand(Core *core);
  [[nodiscard]] std::vector<std::uint8_t> record(Core &core) const;
  void keep(Core &core, bool byHand) const;
  void load(Core &core, const std::vector<std::uint8_t> &record) const;

  const FrontEndFacts &facts_;
  bool armed_ = false;
  // The hub opened from a level since the last frame start.
  bool opened_ = false;
  // The card screen filled a slot since then; its name and mark are settled once that turn ends.
  bool savedByHand_ = false;
  std::uint32_t level_ = 0;
};

} // namespace crash
