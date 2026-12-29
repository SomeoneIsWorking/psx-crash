// near_ground.h — Crash 3's ground close to the camera (crash3-decomp docs/notes/terrain.md), in host triangles.
// `Gfx_DrawTerrain` walks the half of its grid ahead of the camera and projects each corner by itself, so a cell with
// a corner at or behind the camera, or one too large for a packet's columns, is missing: a hole with the sky's colour
// in the picture's lower corners, seen more often the wider the picture is.
#pragma once

#include <cstdint>

class Core;

namespace crash3 {

// After the retail walk of `frame` and `scene`, its GTE matrices still loaded: the cells it could not draw, cut to the
// drawn picture.
void fillNearGround(Core &core, std::uint32_t frame, std::uint32_t scene);

} // namespace crash3
