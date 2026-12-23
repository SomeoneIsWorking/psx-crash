// beach_dunes.h — the port's own sand beside N. Sanity Beach's start. The disc's beach, its statue and its sky end just
// past the 4:3 view, so a wider picture showed the clear colour there (docs/issues/0044). Two sheets of dune carry on
// from the beach's borders, in the beach's own sand texture and its vertex format; WorldMargins draws them in the
// margins only, right after the sky, so the level's scenery is always in front of them.
#pragma once

#include "crash1/render/world_sheet.h"

#include <cstdint>

class Core;

namespace crash1::beach_dunes {

// Whether the world with this WGEO header is the beach the sheets belong to.
[[nodiscard]] bool isBeach(Core &core, std::uint32_t worldHeader);
[[nodiscard]] WorldSheet sheet();

} // namespace crash1::beach_dunes
