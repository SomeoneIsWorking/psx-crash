// world_margins.h — the world in the 16:9 margins where the sort list names no polygon (crash2-decomp and
// crash3-decomp docs/notes/screen-culls.md: the SLST list is disc data for the 4:3 view). After the retail walk, the
// loaded worlds' polygons the list leaves out go through the scene's own mode inside a GuestRedraw, off the guest
// clock; those that reach the canvas's margins are drawn as margins-only host packets (never into the 4:3 picture, so
// one crossing its edge is cut there) at their depth's slot, no nearer than their world's listed polygons were linked
// (Crash 1's rule, issue 0044). At 4:3 nothing runs.
#pragma once

#include "render/world_pass.h"

#include <cstdint>

namespace crash::world {

// After `pass` walked the sort list at `list` in `mode`, its packets lying from `first` on.
void drawMargins(Pass &pass, const Mode &mode, std::uint32_t list, std::uint32_t first);

// The title's Gfx_ResetOt(ot, slots), which rebuilds a table: the margins' packets inserted into it go. A table can
// be rebuilt without a walk (a frame that draws no world).
void resetOrderingTable(Core &core, const Title &title);

} // namespace crash::world
