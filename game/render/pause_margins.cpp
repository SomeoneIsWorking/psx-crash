#include "render/pause_margins.h"

#include "core.h"
#include "guest_widescreen_projection.h"
#include "host_packets.h"
#include "projected_vertex.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace crash {
namespace {

// The two buffers stand side by side, a 4:3 picture wide each.
constexpr std::int32_t kBufferWidth = 512;
// Columns inside each edge the sides continue from. The game leaves them black beside its window and panels, so they
// are held like the sides.
constexpr std::int32_t kLeftStrip = 9;
constexpr std::int32_t kRightStrip = 11;

// POLY_FT4 without shading, and its 15-bit texture page of a VRAM column.
constexpr std::uint32_t kTexturedQuad = 0x2D808080u;
// POLY_F4, black.
constexpr std::uint32_t kBlackQuad = 0x28000000u;
constexpr std::uint32_t kPageColumns = 64u;
constexpr std::uint32_t kDirectColour = 2u << 7;

std::uint32_t halves(std::int32_t low, std::int32_t high) {
  return (static_cast<std::uint32_t>(low) & 0xFFFFu) | (static_cast<std::uint32_t>(high) << 16);
}

std::uint32_t texel(std::int32_t u, std::int32_t v) {
  return static_cast<std::uint32_t>(u) | (static_cast<std::uint32_t>(v) << 8);
}

std::uint32_t lastEntry(const PauseFacts &facts, std::uint32_t orderingTable) {
  return orderingTable + (facts.slots - 1u) * 4u;
}

// The node after `node`; the link that ends a table has bit 23 set.
std::optional<std::uint32_t> next(Core &core, std::uint32_t node) {
  const std::uint32_t link = core.mem_r32(node) & 0x00FFFFFFu;
  return (link & 0x00800000u) != 0u ? std::nullopt : std::optional(link | 0x80000000u);
}

} // namespace

PauseWindow pauseWindow(Core &core, const PauseFacts &facts, std::uint32_t frame) {
  const auto environment = [&](std::uint32_t halfword) {
    return std::int32_t{static_cast<std::int16_t>(core.mem_r16(frame + facts.drawEnv + halfword * 2u))};
  };
  const std::int32_t top = environment(1);
  return {.left = environment(0),
          .top = top,
          .bottom = top + environment(3),
          .offsetX = environment(4),
          .offsetY = environment(5)};
}

void holdPausedMargins(Core &core, const PauseFacts &facts, const PauseWindow &window, std::uint32_t orderingTable) {
  const auto drawn = psx::present::frameWindows(core).drawn;
  const auto [left, top, bottom, offsetX, offsetY, covered] = window;
  // Before the window shrinks and once it is whole again the level itself fills the sides.
  if (core.mem_r32(facts.paused) == 0u || drawn.total() == 0 || (!covered && offsetX == left)) {
    return;
  }
  const auto held = static_cast<std::uint32_t>(left) ^ static_cast<std::uint32_t>(kBufferWidth);
  std::uint32_t last = lastEntry(facts, orderingTable);
  while (const auto node = next(core, last)) {
    last = *node;
  }
  // A texture that maps the other buffer pixel for pixel continues into its margins (psxport docs/presentation.md,
  // Displayed-buffer read).
  for (const std::int32_t inside : {0, kBufferWidth - kRightStrip}) {
    const std::int32_t strip = inside == 0 ? kLeftStrip : kRightStrip;
    const std::int32_t x0 = left + inside - offsetX;
    const std::int32_t x1 = x0 + strip;
    const std::int32_t y0 = top - offsetY;
    const std::int32_t y1 = bottom - offsetY;
    // A black texel is not drawn: without black under the held side the level shows through its black parts.
    const std::int32_t outer0 = inside == 0 ? x0 - drawn.left : x0;
    const std::int32_t outer1 = inside == 0 ? x1 : x1 + drawn.right;
    const std::array<std::uint32_t, 5> black{
        kBlackQuad, halves(outer0, y0), halves(outer1, y0), halves(outer0, y1), halves(outer1, y1)};
    const std::array<psx::gte::WordPlace, black.size()> flat{};
    core.hostPackets.insertAfter(core, orderingTable, last, {.words = std::span(black), .places = std::span(flat)}, 0u);
    const auto column = held + static_cast<std::uint32_t>(inside);
    const auto u0 = static_cast<std::int32_t>(column % kPageColumns);
    const std::int32_t u1 = u0 + strip;
    const std::uint32_t page = column / kPageColumns | kDirectColour;
    const std::array<std::uint32_t, 9> words{kTexturedQuad,
                                             halves(x0, y0),
                                             texel(u0, top),
                                             halves(x1, y0),
                                             texel(u1, top) | page << 16,
                                             halves(x0, y1),
                                             texel(u0, bottom),
                                             halves(x1, y1),
                                             texel(u1, bottom)};
    const std::array<psx::gte::WordPlace, words.size()> places{};
    core.hostPackets.insertAfter(
        core, orderingTable, last, {.words = std::span(words), .places = std::span(places)}, 0u);
  }
}

} // namespace crash
