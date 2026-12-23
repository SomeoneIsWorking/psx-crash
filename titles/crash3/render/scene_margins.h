// scene_margins.h — Crash 3's ground, stars and buoys in the widescreen margins (crash3-decomp docs/notes/terrain.md).
// The guest routines drop what lies outside the 4:3 columns, so each is run again off the guest clock with the
// picture moved a margin right and a margin left; what only those runs drew goes into the margins.
#pragma once

class Core;

namespace crash3 {

class SceneMargins {
public:
  static void registerOverrides(Core &core);
};

} // namespace crash3
