// linked_worlds.h — the worlds of the zones a side path's zone links to. A zone names the worlds its 4:3 view needs, so
// the wide picture's edge lacks the next one until the camera's zone changes, and it then appears whole. The game reads
// the linked zones' worlds ahead; those in memory are drawn in the margins with the zone's own (world_margins.h).
#pragma once

#include "render/world_pass.h"

#include <array>
#include <cstdint>
#include <vector>

namespace crash::world {

// A world in the scratchpad's form: the address of its WGEO header and its block's eight words.
struct LinkedWorld {
  std::uint32_t header = 0;
  std::array<std::uint32_t, kWorldBlockBytes / 4u> block{};
};

// Whether the camera is in a bonus stage or side path (Title::pathZones).
[[nodiscard]] bool onSidePath(Core &core, const Title &title);

// The loaded worlds the current zone, whose header is at `records`, does not name but the zones around it do, at most
// as many as the scratchpad has blocks left. No backdrops. Empty away from side paths.
[[nodiscard]] std::vector<LinkedWorld> linkedWorlds(Pass &pass, std::uint32_t records);

// The entry an NSF reference names (an EID, or the NSD record the game resolved it to), 0 while it is not in memory.
[[nodiscard]] std::uint32_t loadedEntry(Core &core, const Title &title, std::uint32_t reference);

} // namespace crash::world
