#include "crash1/render/screen_sprites.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "emit_memory.h"
#include "game.h"
#include "host_packets.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "render/world_screen.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace crash1 {
namespace {

using namespace psx::cpu;

inline constexpr std::string_view kOwner = "Crash 1 screen-wide sprites";

// Gte_RTransformSprite(ot, frame, texture, size; slotBase, primsTailWord, uvTable) appends one FT4 packet at the
// primitive buffer's tail, or nothing when the sprite cannot be projected.
inline constexpr std::uint32_t kTransformSprite = exe::Gte_RTransformSprite;
inline constexpr std::uint32_t kTailWordArgument = 0x14u;
inline constexpr std::uint32_t kPacketWords = 9u;
inline constexpr std::uint32_t kTranslucentQuad = 0x2Eu;
// An FT4's corners: 0 and 1 along one edge, 2 and 3 along the opposite one.
inline constexpr std::uint32_t kCorners = 4u;
constexpr std::uint32_t vertexAt(std::uint32_t corner) {
  return 1u + corner * 2u;
}
// The sprites wobble by a few columns; one that reaches this close to both retail edges is meant to cover the screen.
inline constexpr std::int32_t kEdge = crash::world::kScreenColumns / 2 - 8;

struct Quad {
  std::array<std::uint32_t, kPacketWords> words{};
  std::array<psx::gte::WordPlace, kPacketWords> places{};
};

std::int32_t columnOf(std::uint32_t word) {
  return static_cast<std::int16_t>(word & 0xFFFFu);
}

bool coversScreen(const Quad &quad) {
  if (quad.words[0] >> 24 != kTranslucentQuad) {
    return false;
  }
  const auto x = [&](std::uint32_t corner) {
    return columnOf(quad.words[vertexAt(corner)]);
  };
  const std::int32_t low = std::max(std::min(x(0), x(1)), std::min(x(2), x(3)));
  const std::int32_t high = std::min(std::max(x(0), x(1)), std::max(x(2), x(3)));
  return low <= -kEdge && high >= kEdge;
}

// The point as far past `edge` as `inner` lies before it.
psx::gte::ProjectedVertex past(const Quad &quad, std::uint32_t edge, std::uint32_t inner) {
  const std::uint32_t from = quad.words[vertexAt(edge)];
  const std::uint32_t to = quad.words[vertexAt(inner)];
  const auto beyond = [](std::uint32_t a, std::uint32_t b) {
    return static_cast<std::uint16_t>(2u * (a & 0xFFFFu) - (b & 0xFFFFu));
  };
  const std::uint32_t word = beyond(from, to) | (static_cast<std::uint32_t>(beyond(from >> 16, to >> 16)) << 16);
  const auto start = quad.places[vertexAt(edge)] ? psx::gte::ProjectedVertex(from, *quad.places[vertexAt(edge)])
                                                 : psx::gte::ProjectedVertex::whole(from);
  return start.steppedTo(word);
}

// `quad` mirrored across its side through corners `edge` and `edge + 2`: that side stays, and the other corners, with
// their texels, move past it.
Quad mirrored(const Quad &quad, std::uint32_t edge) {
  const std::uint32_t other = edge ^ 1u;
  Quad out = quad;
  for (std::uint32_t row = 0; row < kCorners; row += 2u) {
    const auto far = past(quad, edge + row, other + row);
    out.words[vertexAt(other + row)] = far.word();
    if (quad.places[vertexAt(edge + row)]) {
      out.places[vertexAt(other + row)] = far.place();
    } else {
      out.places[vertexAt(other + row)].reset();
    }
  }
  return out;
}

void transformSprite(Core *core) {
  const psx::present::CullWindow canvas =
      psx::present::recordCanvasColumns(core->game->guestDisplay.plan(), crash::world::kScreenColumns);
  const std::uint32_t ot = core->r[kA0];
  const std::uint32_t tailWord = core->mem_r32(core->r[kSp] + kTailWordArgument);
  const std::uint32_t packet = core->mem_r32(tailWord);
  if (!callOriginalOrPropagate(*core, kTransformSprite)) {
    return;
  }
  if ((canvas.left == 0 && canvas.right == crash::world::kScreenColumns) || core->mem_r32(tailWord) == packet) {
    return;
  }
  const psx::present::EmitMemory mem(*core);
  Quad quad;
  mem.readWords(packet + 4u, std::span(quad.words));
  if (!coversScreen(quad)) {
    return;
  }
  mem.readPlaces(packet + 4u, std::span(quad.places));
  const std::uint32_t site = mem.placingSite(packet + 4u, std::span(quad.words));
  for (const std::uint32_t edge : {0u, 1u}) {
    const Quad side = mirrored(quad, edge);
    core->hostPackets.insertAfter(
        *core,
        ot,
        packet,
        {.words = std::span(side.words), .places = std::span(side.places), .marginsOnly = true},
        site);
  }
}

} // namespace

void ScreenSprites::registerOverride(Core &core) {
  installNativeOverride(core, kTransformSprite, kOwner, transformSprite, NativeReturn::Void);
}

} // namespace crash1
