#include "render/moved_margins.h"

#include "core.h"
#include "emit_memory.h"
#include "gp0_primitive_decode.h"
#include "render/world_screen.h"
#include "runtime/warn_once.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace crash {
namespace {

inline constexpr const char *kChannel = "crash-moved-margins";
inline constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;
inline constexpr std::uint32_t kTableEnd = 0x00800000u;
inline constexpr std::uint32_t kDrawMode = 0xE1u;
// GP0 polygons, 001 and the shaded, quad and textured bits, and the dot.
inline constexpr std::uint32_t kPolygonBits = 0xE0u;
inline constexpr std::uint32_t kPolygon = 0x20u;
inline constexpr std::uint32_t kShaded = 0x10u;
inline constexpr std::uint32_t kQuad = 0x08u;
inline constexpr std::uint32_t kTextured = 0x04u;
inline constexpr std::uint32_t kDot = 0x68u;

// A draw mode by itself, with or without the empty word after it.
bool isModeAlone(std::span<const std::uint32_t> words) {
  return !words.empty() && words[0] >> 24 == kDrawMode && words.size() <= 2u;
}

// The leftmost and rightmost corner; none for a packet that draws neither polygon nor dot.
std::optional<std::pair<int, int>> columnsOf(std::span<const std::uint32_t> words) {
  if (words.size() < 2u) {
    return std::nullopt;
  }
  const std::uint32_t op = words[0] >> 24;
  if (op == kDrawMode) {
    const psx::gpu::PacketColumns drawn = psx::gpu::packetColumns(words);
    return drawn.empty() ? std::nullopt : std::optional(std::pair(drawn.left, drawn.right - 1));
  }
  std::uint32_t corners = 1u;
  std::uint32_t stride = 1u;
  if ((op & kPolygonBits) == kPolygon) {
    corners = (op & kQuad) != 0u ? 4u : 3u;
    stride = 1u + ((op & kTextured) != 0u ? 1u : 0u) + ((op & kShaded) != 0u ? 1u : 0u);
  } else if (op != kDot) {
    return std::nullopt;
  }
  if (1u + (corners - 1u) * stride >= words.size()) {
    return std::nullopt;
  }
  std::pair<int, int> columns{static_cast<std::int16_t>(words[1] & 0xFFFFu), 0};
  columns.second = columns.first;
  for (std::uint32_t corner = 1; corner < corners; ++corner) {
    const int x = static_cast<std::int16_t>(words[1u + corner * stride] & 0xFFFFu);
    columns.first = std::min(columns.first, x);
    columns.second = std::max(columns.second, x);
  }
  return columns;
}

// The word of a corner moved from `drawn` to `moved`. One the GTE stopped at its last column lies at `x`, not a margin
// inside it: its word goes back to that column, or as near as the corner is.
std::uint32_t unsaturated(std::uint32_t drawn, std::uint32_t moved, float x) {
  constexpr float kFirst = -1024.0f;
  constexpr float kLast = 1023.0f;
  const auto column = static_cast<float>(static_cast<std::int16_t>(drawn & 0xFFFFu));
  if (column != kFirst && column != kLast) {
    return moved;
  }
  const auto nearest = static_cast<std::int16_t>(std::lround(std::clamp(x, kFirst, kLast)));
  return (moved & 0xFFFF0000u) | static_cast<std::uint16_t>(nearest);
}

// A packet that is not what the drawers were measured to link: the margin goes without it.
void leaveOut(const MovedRun &run, std::string_view what, std::uint32_t node, std::uint32_t word) {
  warnOnce(kChannel, "{}: {} is left out of the margins (0x{:08X}, 0x{:08X})", run.name, what, node, word);
}

} // namespace

bool droppedAt43(std::span<const std::uint32_t> words) {
  const auto columns = columnsOf(words);
  return columns && (columns->second < 0 || columns->first >= world::kScreenColumns);
}

bool insideOf43(std::span<const std::uint32_t> words) {
  const auto columns = columnsOf(words);
  return columns && columns->first >= 0 && columns->second < world::kScreenColumns;
}

void collectMoved(const psx::present::EmitMemory &mem,
                  const MovedRun &run,
                  const Wanted &wanted,
                  std::vector<MarginPacket> &out) {
  std::vector<std::uint32_t> linked(run.heads.size());
  mem.readWords(run.orderingTable, linked);
  for (std::size_t slot = 0; slot < linked.size(); ++slot) {
    const std::uint32_t before = run.heads[slot] & kAddressMask;
    std::uint32_t node = linked[slot] & kAddressMask;
    MarginPacket mode;
    while (node != before) {
      const std::uint32_t tag = mem.mem_r32(node);
      MarginPacket packet;
      packet.before = before;
      packet.slot = run.orderingTable + static_cast<std::uint32_t>(slot) * 4u;
      packet.count = tag >> 24;
      if (packet.count == 0u || packet.count > kMarginPacketWords) {
        leaveOut(run, "the rest of a slot whose chain leaves the run's packets", node, tag);
        break;
      }
      const auto words = std::span(packet.words.data(), packet.count);
      const auto places = std::span(packet.places.data(), packet.count);
      mem.readWords(node + 4u, words);
      if (isModeAlone(words)) {
        mode = packet;
      } else {
        const std::array<std::uint32_t, kMarginPacketWords> drawn = packet.words;
        if (!columnsOf(words) || !psx::gpu::moveVerticesX(words, -run.moved)) {
          leaveOut(run, "an unknown packet", node, drawn[0]);
          node = tag & kAddressMask;
          continue;
        }
        if (wanted(node, words)) {
          packet.site = mem.placingSite(node + 4u, std::span(drawn.data(), packet.count));
          mem.readPlaces(node + 4u, places);
          for (std::uint32_t word = 0; word < packet.count; ++word) {
            psx::gte::WordPlace &place = places[word];
            if (words[word] != drawn[word] && place.has_value()) {
              place = psx::gte::ProjectedVertex(drawn[word], *place).steppedTo(words[word]).place();
              words[word] = unsaturated(drawn[word], words[word], place->x);
            }
          }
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

void insertMargins(Core &core, std::uint32_t orderingTable, std::span<const MarginPacket> packets) {
  for (const MarginPacket &packet : packets) {
    const psx::gpu::PacketView view{
        .words = packet.view(), .places = std::span(packet.places.data(), packet.count), .marginsOnly = true};
    // The nearest slot, empty, has no packet to draw ahead of.
    if ((packet.before & kTableEnd) != 0u) {
      core.hostPackets.insertAfter(core, orderingTable, packet.slot, view, packet.site);
    } else {
      core.hostPackets.insertBefore(core, orderingTable, packet.before, view, packet.site);
    }
  }
}

} // namespace crash
