// far_mirror.h — the sky carried on past the 4:3 edges as its mirror image (render/edge_mirror.h) in the levels that
// draw no world: their sky is an object, in the ordering table's farthest slot, and ends in the margins.
#pragma once

#include <cstdint>

class Core;

namespace crash3 {

// The farthest slot's untextured polygons, once Gfx_DrawObjects has linked the sky there.
void mirrorSky(Core &core, std::uint32_t orderingTable);

} // namespace crash3
