// stick_walk.h — Crash walks where the left stick points (psxport plan 0303). Gool_ObjectPhysics takes a direction from
// a table of the d-pad's eight and turns and moves by its 12-bit angle and speed. While the stick steers, the entry it
// is about to read holds the stick's own angle and push instead; the d-pad walks as before.
#pragma once

class Core;

namespace crash1 {

class StickWalk {
public:
  static void registerOverride(Core &core);
};

} // namespace crash1
