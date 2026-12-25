#include "crash3/render/far_mirror.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "guest_widescreen_projection.h"
#include "render/edge_mirror.h"
#include "render/world_screen.h"

#include <array>

namespace crash3 {
namespace {

// N. Gin, the jet-ski levels and the plane levels.
constexpr std::array<std::uint32_t, 8> kSkies{0x05u, 0x0Du, 0x13u, 0x17u, 0x19u, 0x1Fu, 0x21u, 0x27u};
constexpr std::uint32_t kAllMemory = 0x00FFFFFFu;

} // namespace

void mirrorSky(Core &core, std::uint32_t orderingTable) {
  if (!crash::isLevelIn(core, exe::g_LevelId, kSkies)) {
    return;
  }
  const auto drawn = psx::present::frameWindows(core).drawn;
  crash::mirrorEdges(core,
                     {.root = orderingTable,
                      .first = 0u,
                      .end = kAllMemory,
                      .slots = 1u,
                      .untexturedOnly = true,
                      .retail = {.right = crash::world::kScreenColumns},
                      .canvas = {.left = -drawn.left, .right = crash::world::kScreenColumns + drawn.right}});
}

} // namespace crash3
