#include "render/edge_mirror.h"

#include "core.h"
#include "emit_memory.h"
#include "host_packets.h"
#include "projected_vertex.h"
#include "runtime/warn_once.h"

#include <array>
#include <limits>
#include <lucent/log.h>
#include <vector>

namespace crash {
namespace {

constexpr const char *kChannel = "crash-edge-mirror";

constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;
constexpr std::uint32_t kTableEnd = 0x00800000u;
constexpr std::uint32_t kMostNodes = 0x10000u;
// The longest polygon packet (a shaded, textured quad).
constexpr std::uint32_t kPacketWords = 12u;
// The farthest column a GP0 vertex names.
constexpr std::int32_t kFarthest = 1023;

// GP0 polygon commands: 001 and the shaded, quad and textured bits.
constexpr std::uint32_t kCodeShift = 24u;
constexpr std::uint32_t kPolygonBits = 0xE0u;
constexpr std::uint32_t kPolygon = 0x20u;
constexpr std::uint32_t kShaded = 0x10u;
constexpr std::uint32_t kQuad = 0x08u;
constexpr std::uint32_t kTextured = 0x04u;

struct Packet {
  std::uint32_t count = 0;
  std::uint32_t site = 0;
  std::array<std::uint32_t, kPacketWords> words{};
  std::array<psx::gte::WordPlace, kPacketWords> places{};
};

std::int32_t columnOf(std::uint32_t word) {
  return static_cast<std::int16_t>(word & 0xFFFFu);
}

// `packet` mirrored across the column `edge`; false when it does not show within `reach` columns inside the edge or a
// corner would lie past what GP0 can name. `inward` is +1 for the left edge and -1 for the right.
bool mirrored(Packet &packet, std::int32_t edge, std::int32_t reach, std::int32_t inward) {
  const std::uint32_t code = packet.words[0] >> kCodeShift;
  if ((code & kPolygonBits) != kPolygon) {
    return false;
  }
  const std::uint32_t corners = (code & kQuad) != 0u ? 4u : 3u;
  const std::uint32_t stride = 1u + ((code & kTextured) != 0u ? 1u : 0u) + ((code & kShaded) != 0u ? 1u : 0u);
  if (1u + (corners - 1u) * stride >= packet.count) {
    return false;
  }
  std::int32_t nearest = std::numeric_limits<std::int32_t>::max();
  std::int32_t deepest = std::numeric_limits<std::int32_t>::min();
  for (std::uint32_t corner = 0; corner < corners; ++corner) {
    const std::int32_t column = columnOf(packet.words[1u + corner * stride]);
    const std::int32_t inside = (column - edge) * inward;
    nearest = std::min(nearest, inside);
    deepest = std::max(deepest, inside);
    if (std::abs(2 * edge - column) > kFarthest) {
      return false;
    }
  }
  if (nearest >= reach || deepest <= 0) {
    return false;
  }
  for (std::uint32_t corner = 0; corner < corners; ++corner) {
    const std::uint32_t at = 1u + corner * stride;
    const std::uint32_t from = packet.words[at];
    const std::uint32_t to = (from & 0xFFFF0000u) | (static_cast<std::uint32_t>(2 * edge - columnOf(from)) & 0xFFFFu);
    packet.words[at] = to;
    if (packet.places[at]) {
      GtePlace place = *packet.places[at];
      place.x = 2.0F * static_cast<float>(edge) - place.x;
      // Its view position is another's now, so nothing may read one from the projection.
      place.focal = 0.0F;
      packet.places[at] = place;
    }
  }
  return true;
}

} // namespace

bool isLevelIn(Core &core, std::uint32_t levelId, std::span<const std::uint32_t> levels) {
  return std::ranges::find(levels, core.mem_r32(levelId)) != levels.end();
}

void mirrorEdges(Core &core, const EdgeMirror &mirror) {
  const std::int32_t left = mirror.retail.left - mirror.canvas.left;
  const std::int32_t right = mirror.canvas.right - mirror.retail.right;
  if (left <= 0 && right <= 0) {
    return;
  }
  const psx::present::EmitMemory mem(core);
  const std::uint32_t first = mirror.first & kAddressMask;
  const std::uint32_t end = mirror.end & kAddressMask;
  std::vector<Packet> drawn;
  std::uint32_t node = mirror.root & kAddressMask;
  const std::uint32_t stop = mirror.slots == 0u ? kTableEnd : node + mirror.slots * 4u;
  for (std::uint32_t nodes = 0; (node & kTableEnd) == 0u && node != stop; ++nodes) {
    if (nodes == kMostNodes) {
      warnOnce(kChannel, "the table at 0x{:08X} does not end: no edge is mirrored", mirror.root);
      return;
    }
    const std::uint32_t tag = mem.mem_r32(node);
    const std::uint32_t count = tag >> 24;
    if (node >= first && node < end && count != 0u && count <= kPacketWords) {
      Packet packet{.count = count};
      const auto words = std::span(packet.words.data(), count);
      mem.readWords(node + 4u, words);
      if (mirror.untexturedOnly && (words[0] >> kCodeShift & kTextured) != 0u) {
        node = tag & kAddressMask;
        continue;
      }
      mem.readPlaces(node + 4u, std::span(packet.places.data(), count));
      packet.site = mem.placingSite(node + 4u, words);
      Packet other = packet;
      if (mirrored(packet, mirror.retail.left, left, 1)) {
        drawn.push_back(packet);
      }
      if (mirrored(other, mirror.retail.right, right, -1)) {
        drawn.push_back(other);
      }
    }
    node = tag & kAddressMask;
  }
  lucent::debug(kChannel, "{} polygons mirrored past the edges", drawn.size());
  // The screen's clear may be linked at the root itself, later.
  const std::uint32_t before = mem.mem_r32(mirror.root) & kAddressMask;
  for (const Packet &packet : drawn) {
    core.hostPackets.insertBefore(core,
                                  mirror.root,
                                  before,
                                  {.words = std::span(packet.words.data(), packet.count),
                                   .places = std::span(packet.places.data(), packet.count),
                                   .marginsOnly = true},
                                  packet.site);
  }
}

} // namespace crash
