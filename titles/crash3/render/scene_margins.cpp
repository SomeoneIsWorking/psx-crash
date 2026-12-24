#include "crash3/render/scene_margins.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "emit_memory.h"
#include "gp0_primitive_decode.h"
#include "gte_registers.h"
#include "guest_redraw.h"
#include "guest_widescreen_projection.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/world_screen.h"
#include "runtime/guest_calls.h"
#include "runtime/warn_once.h"

#include <array>
#include <cstdint>
#include <lucent/log.h>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace crash3 {
namespace {

using namespace psx::cpu;
using psx::present::EmitMemory;

inline constexpr const char *kChannel = "crash-scene-margins";

// The frame buffer's next free packet and its ordering table.
inline constexpr std::uint32_t kFrameNext = 0x08u;
inline constexpr std::uint32_t kFrameOt = 0x20u;
inline constexpr std::uint32_t kOtSlots = 0x800u;
inline constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;
// The longest packet the routines link (GT4), and the commands they use.
inline constexpr std::uint32_t kPacketWords = 12u;
inline constexpr std::uint32_t kDrawMode = 0xE1u;
inline constexpr std::uint32_t kTexturedQuad = 0x2Cu;
inline constexpr std::uint32_t kGouraudQuad = 0x38u;
inline constexpr std::uint32_t kGouraudTexturedQuad = 0x3Cu;
inline constexpr std::uint32_t kCommandFamily = 0xFCu;
inline constexpr std::uint32_t kDot = 0x68u;

struct Routine {
  std::uint32_t entry;
  std::uint32_t frameArgument;
  std::string_view name;
};

inline constexpr Routine kStars{exe::Gfx_DrawStars, kA1, "Crash 3 stars"};
inline constexpr Routine kBuoys{exe::Gfx_DrawBuoys, kA1, "Crash 3 buoys"};
inline constexpr Routine kTerrain{exe::Gfx_DrawTerrain, kA0, "Crash 3 terrain"};

struct MarginPacket {
  std::uint32_t before = 0;
  std::uint32_t count = 0;
  std::uint32_t site = 0;
  std::array<std::uint32_t, kPacketWords> words{};
  std::array<psx::gte::WordPlace, kPacketWords> places{};
};

// A packet that is not what the routines were measured to link: the margin goes without it.
void leaveOut(const Routine &routine, std::string_view what, std::uint32_t node, std::uint32_t word) {
  crash::warnOnce(kChannel, "{}: {} is left out of the margins (0x{:08X}, 0x{:08X})", routine.name, what, node, word);
}

struct Corners {
  std::uint32_t count;
  std::uint32_t stride;
};

std::optional<Corners> cornersOf(std::uint32_t command) {
  const std::uint32_t op = command >> 24;
  if (op == kDot) {
    return Corners{.count = 1u, .stride = 1u};
  }
  if ((op & kCommandFamily) == kGouraudQuad || (op & kCommandFamily) == kTexturedQuad) {
    return Corners{.count = 4u, .stride = 2u};
  }
  if ((op & kCommandFamily) == kGouraudTexturedQuad) {
    return Corners{.count = 4u, .stride = 3u};
  }
  return std::nullopt;
}

// Whether the routine's own column test drops the packet once it stands where the picture has it: every corner left
// of the 4:3 picture, or every one right of it.
bool droppedAt43(std::span<const std::uint32_t> words, Corners corners) {
  bool left = true;
  bool right = true;
  for (std::uint32_t corner = 0; corner < corners.count; ++corner) {
    const auto x = static_cast<std::int16_t>(words[1u + corner * corners.stride] & 0xFFFFu);
    left = left && x < 0;
    right = right && x >= crash::world::kScreenColumns;
  }
  return left || right;
}

// What the run with the picture moved `moved` columns right linked past the 4:3 columns, back in place, in walk order.
// A draw mode goes with the first packet after it.
void collect(const EmitMemory &mem,
             const Routine &routine,
             std::uint32_t ot,
             std::span<const std::uint32_t> heads,
             int moved,
             std::vector<MarginPacket> &out) {
  for (std::uint32_t slot = 0; slot < kOtSlots; ++slot) {
    const std::uint32_t before = heads[slot] & kAddressMask;
    std::uint32_t node = mem.mem_r32(ot + slot * 4u) & kAddressMask;
    MarginPacket mode;
    while (node != before) {
      const std::uint32_t tag = mem.mem_r32(node);
      MarginPacket packet;
      packet.before = before;
      packet.count = tag >> 24;
      if (packet.count == 0u || packet.count > kPacketWords) {
        leaveOut(routine, "the rest of a slot whose chain leaves the run's packets", node, tag);
        break;
      }
      const auto words = std::span(packet.words.data(), packet.count);
      const auto places = std::span(packet.places.data(), packet.count);
      mem.readWords(node + 4u, words);
      if (words[0] >> 24 == kDrawMode) {
        mode = packet;
      } else {
        const std::optional<Corners> corners = cornersOf(words[0]);
        packet.site = mem.placingSite(node + 4u, words);
        mem.readPlaces(node + 4u, places);
        const std::array<std::uint32_t, kPacketWords> drawn = packet.words;
        if (!corners || !psx::gpu::moveVerticesX(words, -moved)) {
          leaveOut(routine, "an unknown packet", node, drawn[0]);
          node = tag & kAddressMask;
          continue;
        }
        for (std::uint32_t word = 0; word < packet.count; ++word) {
          if (words[word] != drawn[word] && places[word].has_value()) {
            places[word] = psx::gte::ProjectedVertex(drawn[word], places[word].value()).steppedTo(words[word]).place();
          }
        }
        if (droppedAt43(words, *corners)) {
          if (mode.count != 0u) {
            out.push_back(mode);
            mode.count = 0u;
          }
          out.push_back(packet);
        }
      }
      node = tag & kAddressMask;
    }
  }
}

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
  std::vector<MarginPacket> packets;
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
    collect(mem, routine, ot, heads, moved, packets);
  }
  lucent::debug(kChannel, "{}: {} packets in the margins", routine.name, packets.size());
  for (const MarginPacket &packet : packets) {
    core.hostPackets.insertBefore(core,
                                  ot,
                                  packet.before,
                                  {.words = std::span(packet.words.data(), packet.count),
                                   .places = std::span(packet.places.data(), packet.count),
                                   .marginsOnly = true},
                                  packet.site);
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
