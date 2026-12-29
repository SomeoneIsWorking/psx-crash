#include "crash3/render/scene_margins.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "crash3/render/near_ground.h"
#include "emit_memory.h"
#include "gte_registers.h"
#include "guest_redraw.h"
#include "guest_widescreen_projection.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/moved_margins.h"
#include "runtime/guest_calls.h"

#include <array>
#include <cstdint>
#include <lucent/log.h>
#include <span>
#include <string_view>
#include <vector>

namespace crash3 {
namespace {

using namespace psx::cpu;
using psx::present::EmitMemory;

inline constexpr const char *kChannel = "crash-scene-margins";

// The frame buffer's next free packet and its ordering table.
inline constexpr std::uint32_t kFrameOt = 0x20u;
inline constexpr std::uint32_t kOtSlots = 0x800u;

struct Routine {
  std::uint32_t entry;
  std::uint32_t frameArgument;
  std::string_view name;
};

inline constexpr Routine kStars{exe::Gfx_DrawStars, kA1, "Crash 3 stars"};
inline constexpr Routine kBuoys{exe::Gfx_DrawBuoys, kA1, "Crash 3 buoys"};
inline constexpr Routine kTerrain{exe::Gfx_DrawTerrain, kA0, "Crash 3 terrain"};

void draw(Core &core, const Routine &routine) {
  const std::array<std::uint32_t, 4> arguments{core.r[kA0], core.r[kA1], core.r[kA2], core.r[kA3]};
  const std::uint32_t ot = core.r[routine.frameArgument] + kFrameOt;
  if (!crash::completeOriginal(core, routine.entry)) {
    return;
  }
  const auto drawn = psx::present::frameWindows(core).drawn;
  if (drawn.total() == 0) {
    return;
  }
  const EmitMemory mem(core);
  std::array<std::uint32_t, kOtSlots> heads{};
  mem.readWords(ot, heads);
  std::vector<crash::MarginPacket> packets;
  for (const int moved : {drawn.left, -drawn.right}) {
    if (moved == 0) {
      continue;
    }
    psx::present::GuestRedraw redraw(core);
    core.gte().writeControl(psx::gte::kOfx,
                            core.gte().readControl(psx::gte::kOfx) + (static_cast<std::uint32_t>(moved) << 16));
    if (!redraw.run(routine.entry, arguments)) {
      return;
    }
    crash::collectMoved(
        mem,
        {.name = routine.name, .orderingTable = ot, .heads = heads, .moved = moved},
        [](std::uint32_t, std::span<const std::uint32_t> words) {
          return crash::droppedAt43(words);
        },
        packets);
  }
  lucent::debug(kChannel, "{}: {} packets in the margins", routine.name, packets.size());
  crash::insertMargins(core, ot, packets);
  if (routine.entry == exe::Gfx_DrawTerrain) {
    fillNearGround(core, arguments[0], arguments[1]);
  }
}

template <const Routine &kRoutine> void drawRoutine(Core *core) {
  draw(*core, kRoutine);
}

} // namespace

void SceneMargins::registerOverrides(Core &core) {
  installNativeOverride(core, kStars.entry, kStars.name, drawRoutine<kStars>, NativeReturn::Void);
  installNativeOverride(core, kBuoys.entry, kBuoys.name, drawRoutine<kBuoys>, NativeReturn::Void);
  installNativeOverride(core, kTerrain.entry, kTerrain.name, drawRoutine<kTerrain>, NativeReturn::Void);
}

} // namespace crash3
