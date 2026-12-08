// world_margins.h — Crash 1's world in the 16:9 margins (crash-bandicoot-decomp docs/notes/screen-culls.md). The
// world has no screen test: Gte_RTransformWorlds (0x80035438) draws exactly the polygons the camera path's sort list
// names, and that list was built for the 4:3 view. After the retail call, the loaded worlds' polygons the list leaves
// out that reach the canvas's margins are drawn by the same routine, from a list of their own sorted far to near,
// inside a GuestRedraw that keeps only their packets, off the guest clock. At 4:3 the retail routine runs alone.
#pragma once

class Core;

namespace crash1 {

class WorldMargins {
public:
  static void registerOverride(Core &core);
};

} // namespace crash1
