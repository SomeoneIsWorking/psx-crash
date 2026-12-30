// early_fruit.h — the fruit the wide picture's sides already show (Crash 2). A level's camera path lists at each of its
// nodes what comes to life there, chosen for the 4:3 picture, so in the wide one a fruit appears well inside the sides.
// The fruit of the next nodes either way is spawned ahead of its list; the list then finds it alive and takes it over,
// and one the camera turns away from before that is taken out again.
#pragma once

#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace crash {

struct EarlyFruitFacts {
  std::uint32_t runQueue; // Zone_RunEntityQueue, once the camera has queued its new nodes' lists
  std::uint32_t queue;    // what the lists spawned and still hold
  std::uint32_t queueCount;
  std::uint32_t entityFlags;
  std::uint32_t currentZone;
  std::uint32_t cameraPath;
  std::uint32_t cameraNode;
  std::uint32_t freeList; // the first free object of the pool
  std::uint32_t openEntry;
  std::uint32_t closeEntry;
  std::uint32_t spawnEntity;
  std::uint32_t kill;
  std::uint32_t fruit; // the object type
};

class EarlyFruit {
public:
  explicit EarlyFruit(const EarlyFruitFacts &facts) : facts_(facts) {}

  static void registerOverrides(Core &core, const EarlyFruitFacts &facts);

private:
  struct Spawned {
    std::uint32_t entity; // the word a list names it by
    std::uint32_t object;
  };

  static void runQueue(Core *core);
  void lookAhead(Core &core);
  // The entities the camera path's lists give to the next nodes ahead and behind.
  [[nodiscard]] std::vector<std::uint32_t> soon(Core &core) const;
  void retire(Core &core, std::span<const std::uint32_t> soon);
  // Spawns the entity when it is fruit of a loaded zone. False once the pool has no room to spare.
  bool spawn(Core &core, std::uint32_t entity);

  EarlyFruitFacts facts_;
  std::vector<Spawned> early_;
};

} // namespace crash
