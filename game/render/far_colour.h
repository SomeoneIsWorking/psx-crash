// far_colour.h — the far colour of a shiny model's packet (Crash 2). Gfx_QueueObject stores a model's far colour only
// for an object with a tint of its own, but the shiny models' step darkens their far side toward that word whatever the
// tint: without one it takes the colour an earlier object left at the packet's place, and Road to Ruin's turning
// platforms come out blue. The object's own colour goes there instead.
#pragma once

#include <cstdint>

class Core;

namespace crash {

struct FarColourFacts {
  std::uint32_t shade;      // the object's byte that picks its shading, 4 and 5 the shiny ones
  std::uint32_t tint;       // its tint, a halfword of its colours
  std::uint32_t farColour;  // three halfwords of its colours
  std::uint32_t packetWord; // the packet's far colour
};

// Once `object` got the model packet `packet`.
void setFarColour(Core &core, const FarColourFacts &facts, std::uint32_t object, std::uint32_t packet);

} // namespace crash
