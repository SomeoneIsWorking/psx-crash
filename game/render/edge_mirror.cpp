#include "render/edge_mirror.h"

#include "core.h"
#include "emit_memory.h"
#include "host_packets.h"
#include "projected_vertex.h"
#include "runtime/warn_once.h"

#include <array>
#include <cmath>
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

// The edge a packet is mirrored across, the columns wanted past it, and which way the picture lies from it: +1 for the
// left edge and -1 for the right.
struct Edge {
  std::int32_t column = 0;
  std::int32_t reach = 0;
  std::int32_t inward = 1;

  [[nodiscard]] std::int32_t inside(std::uint32_t word) const {
    return (columnOf(word) - column) * inward;
  }
};

// Where a polygon packet's corners stand: word 1 + corner * stride, its texture word after it, its colour before it.
struct Shape {
  std::uint32_t corners = 0;
  std::uint32_t stride = 0;
  bool shaded = false;
  bool textured = false;
};

// The packet's shape; no corners when it is no polygon.
Shape shapeOf(const Packet &packet) {
  const std::uint32_t code = packet.words[0] >> kCodeShift;
  if ((code & kPolygonBits) != kPolygon) {
    return {};
  }
  Shape shape{.corners = (code & kQuad) != 0u ? 4u : 3u,
              .stride = 1u,
              .shaded = (code & kShaded) != 0u,
              .textured = (code & kTextured) != 0u};
  shape.stride += (shape.textured ? 1u : 0u) + (shape.shaded ? 1u : 0u);
  if (1u + (shape.corners - 1u) * shape.stride >= packet.count) {
    return {};
  }
  return shape;
}

// One corner's words and place, apart from its packet.
struct Corner {
  std::uint32_t colour = 0;
  std::uint32_t xy = 0;
  std::uint32_t texel = 0;
  psx::gte::WordPlace place{};
};

float between(float from, float to, float part) {
  return from + (to - from) * part;
}

// Each byte of the low `bytes` of two words blended, the rest `from`'s.
std::uint32_t blendBytes(std::uint32_t from, std::uint32_t to, float part, std::uint32_t bytes) {
  std::uint32_t out = from;
  for (std::uint32_t shift = 0; shift < bytes * 8u; shift += 8u) {
    const float value =
        between(static_cast<float>((from >> shift) & 0xFFu), static_cast<float>((to >> shift) & 0xFFu), part);
    out = (out & ~(0xFFu << shift)) | (static_cast<std::uint32_t>(std::lround(value)) << shift);
  }
  return out;
}

Corner blend(const Corner &from, const Corner &to, float part) {
  const auto high = [](std::uint32_t word) {
    return static_cast<float>(static_cast<std::int16_t>(word >> 16));
  };
  const auto x = std::lround(between(static_cast<float>(columnOf(from.xy)), static_cast<float>(columnOf(to.xy)), part));
  const auto y = std::lround(between(high(from.xy), high(to.xy), part));
  Corner out{.colour = blendBytes(from.colour, to.colour, part, 3u),
             .xy = (static_cast<std::uint32_t>(x) & 0xFFFFu) | (static_cast<std::uint32_t>(y) << 16),
             .texel = blendBytes(from.texel, to.texel, part, 2u),
             .place = from.place};
  if (from.place && to.place) {
    out.place->x = between(from.place->x, to.place->x, part);
    out.place->y = between(from.place->y, to.place->y, part);
    out.place->z = between(from.place->z, to.place->z, part);
  } else {
    out.place.reset();
  }
  return out;
}

// The packet's triangles cut to the `depth` columns inside `edge`, for a packet reaching too far to be mirrored whole.
void cutInto(const Packet &packet, const Shape &shape, const Edge &edge, std::int32_t depth, std::vector<Packet> &out) {
  std::array<Corner, 4> corners{};
  for (std::uint32_t corner = 0; corner < shape.corners; ++corner) {
    const std::uint32_t at = 1u + corner * shape.stride;
    corners[corner] = {.colour = packet.words[shape.shaded ? at - 1u : 0u],
                       .xy = packet.words[at],
                       .texel = shape.textured ? packet.words[at + 1u] : 0u,
                       .place = packet.places[at]};
  }
  for (std::uint32_t first = 0; first + 2u < shape.corners; ++first) {
    std::vector<Corner> kept;
    for (std::uint32_t side = 0; side < 3u; ++side) {
      const Corner &from = corners[first + side];
      const Corner &to = corners[first + (side + 1u) % 3u];
      const std::int32_t a = edge.inside(from.xy);
      const std::int32_t b = edge.inside(to.xy);
      if (a <= depth) {
        kept.push_back(from);
      }
      if ((a <= depth) != (b <= depth)) {
        kept.push_back(blend(from, to, static_cast<float>(depth - a) / static_cast<float>(b - a)));
      }
    }
    for (std::uint32_t third = 2; third < kept.size(); ++third) {
      Packet piece{.count = 3u * shape.stride + (shape.shaded ? 0u : 1u), .site = packet.site};
      const std::array<const Corner *, 3> of{&kept[0], &kept[third - 1u], &kept[third]};
      for (std::uint32_t corner = 0; corner < of.size(); ++corner) {
        const std::uint32_t at = 1u + corner * shape.stride;
        if (shape.shaded || corner == 0u) {
          piece.words[at - 1u] = of[corner]->colour;
        }
        piece.words[at] = of[corner]->xy;
        piece.places[at] = of[corner]->place;
        if (shape.textured) {
          // The palette and the page stand in the first two corners' words, whoever they are now.
          const std::uint32_t names = corner < 2u ? packet.words[2u + corner * shape.stride] & 0xFFFF0000u : 0u;
          piece.words[at + 1u] = names | (of[corner]->texel & 0xFFFFu);
        }
      }
      piece.words[0] = (piece.words[0] & 0x00FFFFFFu) | (packet.words[0] & ~(kQuad << kCodeShift) & 0xFF000000u);
      out.push_back(piece);
    }
  }
}

// Mirrors `packet` across the edge in place.
void flip(Packet &packet, const Shape &shape, const Edge &edge) {
  for (std::uint32_t corner = 0; corner < shape.corners; ++corner) {
    const std::uint32_t at = 1u + corner * shape.stride;
    const std::uint32_t from = packet.words[at];
    packet.words[at] = (from & 0xFFFF0000u) | (static_cast<std::uint32_t>(2 * edge.column - columnOf(from)) & 0xFFFFu);
    if (packet.places[at]) {
      GtePlace place = *packet.places[at];
      place.x = 2.0F * static_cast<float>(edge.column) - place.x;
      // Its view position is another's now, so nothing may read one from the projection.
      place.focal = 0.0F;
      packet.places[at] = place;
    }
  }
}

// `packet` mirrored across `edge` into `out`, unless it does not show within the edge's reach inside it. One with a
// corner that would lie past what GP0 can name is cut to that reach first.
void addMirrored(const Packet &packet, const Edge &edge, std::vector<Packet> &out) {
  const Shape shape = shapeOf(packet);
  std::int32_t nearest = std::numeric_limits<std::int32_t>::max();
  std::int32_t deepest = std::numeric_limits<std::int32_t>::min();
  bool whole = true;
  for (std::uint32_t corner = 0; corner < shape.corners; ++corner) {
    const std::uint32_t word = packet.words[1u + corner * shape.stride];
    nearest = std::min(nearest, edge.inside(word));
    deepest = std::max(deepest, edge.inside(word));
    whole = whole && std::abs(2 * edge.column - columnOf(word)) <= kFarthest;
  }
  if (shape.corners == 0u || nearest >= edge.reach || deepest <= 0) {
    return;
  }
  const std::size_t from = out.size();
  if (whole) {
    out.push_back(packet);
  } else {
    cutInto(packet, shape, edge, edge.reach + 1, out);
  }
  for (std::size_t i = from; i < out.size(); ++i) {
    flip(out[i], shapeOf(out[i]), edge);
  }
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
  const std::uint32_t from = mirror.from != 0u ? mirror.from : mirror.root;
  std::uint32_t node = from & kAddressMask;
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
      addMirrored(packet, {.column = mirror.retail.left, .reach = left, .inward = 1}, drawn);
      addMirrored(packet, {.column = mirror.retail.right, .reach = right, .inward = -1}, drawn);
    }
    node = tag & kAddressMask;
  }
  lucent::debug(kChannel, "{} polygons mirrored past the edges", drawn.size());
  // The screen's clear may be linked at the root itself, later.
  const std::uint32_t before = mem.mem_r32(from) & kAddressMask;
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
