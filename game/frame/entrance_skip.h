// entrance_skip.h — a boss's entrance (Crash 2 and 3): its end, and the button that skips it. A skip sends the event
// that puts the arena in place; an entrance that plays out does not. Tiny Tiger's platforms in Crash 2 rise by real
// time while the camera's path goes a node a tick, so at the port's steady 30 ticks a second the path ends with Crash
// still 3000 units below the arena, and he dies. The end now sends the skip's event too. Retail takes the button held,
// from the level's first tick, before the arena's objects have run. A disc's load lets go of the button that opened the
// level; without that wait it is still down, so it counts only once it was let go.
#pragma once

#include <cstdint>
#include <optional>

class Core;

namespace crash {

struct EntranceSkipFacts {
  std::uint32_t cameraUpdate; // Cam_Update, called once a tick
  std::uint32_t held;         // the first pad's held buttons
  std::uint32_t buttons;      // those of them that skip an entrance
  std::uint32_t levelId;

  // The level whose arena is late when its entrance has played out, and how Cam_Update tells its objects of a skip.
  struct LateArena {
    std::uint32_t level;
    std::uint32_t sceneFlags; // 0x400 while an entrance plays
    std::uint32_t setupScene; // Gfx_SetupScene, which sets them, between Cam_Update and the objects
    std::uint32_t broadcast;  // Gool_BroadcastEvent
  };
  std::optional<LateArena> lateArena = std::nullopt;
};

class EntranceSkip {
public:
  explicit EntranceSkip(const EntranceSkipFacts &facts) : facts_(facts) {}

  static void registerOverrides(Core &core, const EntranceSkipFacts &facts);

private:
  static void cameraUpdate(Core *core);
  static void setupScene(Core *core);
  // Cam_Update itself, without the buttons `stale`.
  void update(Core &core, std::uint32_t stale) const;
  [[nodiscard]] bool lateEntrancePlays(Core &core) const;
  void placeArena(Core &core) const;
  // The skip buttons held since the level opened.
  std::uint32_t heldSinceOpened(Core &core);

  EntranceSkipFacts facts_;
  std::optional<std::uint32_t> level_;
  std::uint32_t stale_ = 0;
};

} // namespace crash
