// spare_life.h — Infinite Lives over the player's script (WillC). Its death routine tests the count the player object
// carries: none left goes to the game over, else one is taken. While the setting is on, the resident script holds that
// routine with a test that always finds a life and a taking of zero.
#pragma once

#include <cstdint>

class Core;

namespace crash {

// The words that differ between the titles' scripts, and where the player's object is.
struct LifeScript {
  std::uint32_t player;      // the word holding the player's object
  std::uint32_t objectEntry; // the object's field holding its executable entry
  std::uint32_t noLifeLeft;  // beqz over the taking, to the game over
  std::uint32_t takeLife;    // the count less 256, left on the stack
};

class SpareLife {
public:
  explicit SpareLife(const LifeScript &script) : script_(script) {}
  // Before the frame's objects run.
  void frameStart(Core &core);
  // Guest RAM was replaced: the routine is looked for again.
  void forget() {
    entry_ = code_ = routine_ = 0;
  }

private:
  // Where the routine is in the player's script, 0 for a script without it.
  [[nodiscard]] std::uint32_t find(Core &core, std::uint32_t entry) const;
  [[nodiscard]] bool holdsRoutine(Core &core, std::uint32_t at) const;

  LifeScript script_;
  std::uint32_t entry_ = 0;
  std::uint32_t code_ = 0;
  std::uint32_t routine_ = 0;
};

} // namespace crash
