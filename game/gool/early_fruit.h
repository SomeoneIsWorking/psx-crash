// early_fruit.h — the fruit the wide picture's sides already show (Crash 2, issue 0095). A level's camera path lists at
// each of its nodes what comes to life there, chosen for the 4:3 picture, so in the wide one a fruit appears well
// inside the sides. The fruit of the next nodes either way is brought to life ahead of its list, by the game's own
// queue runner. Such fruit keeps no row in that queue, whose length the levels were made for: the list finds it alive
// and takes it over, and one the camera turns away from before that is killed, as all are at a restart. A free bit of
// the entity's flags says which fruit is early, so a state holds all there is.
#pragma once

#include <cstdint>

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
  std::uint32_t fruit; // the object type
};

class EarlyFruit {
public:
  static void registerOverrides(Core &core, const EarlyFruitFacts &facts);

private:
  static void runQueue(Core *core);
};

} // namespace crash
