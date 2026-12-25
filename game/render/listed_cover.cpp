#include "render/listed_cover.h"

#include "core.h"
#include "emit_memory.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace crash {
namespace {

inline constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;
inline constexpr std::uint32_t kTableEnd = 0x00800000u;
inline constexpr std::uint32_t kMostNodes = 0x10000u;
inline constexpr std::uint32_t kPacketWords = 12u;
// The list may leave out what shows by a column or two.
inline constexpr float kSliver = 3.0F;
// Where a triangle is looked at, by the weights of its first two corners.
inline constexpr std::array<std::array<float, 2>, 7> kSamples{
    {{0.34F, 0.33F}, {0.8F, 0.1F}, {0.1F, 0.8F}, {0.1F, 0.1F}, {0.48F, 0.48F}, {0.48F, 0.04F}, {0.04F, 0.48F}}};
// And down a column's part inside it.
inline constexpr std::array<float, 5> kDownColumn{0.05F, 0.3F, 0.5F, 0.7F, 0.95F};

} // namespace

void ListedCover::trianglesOf(std::span<const std::uint32_t> words, std::uint32_t slot, std::vector<Triangle> &out) {
  const std::uint32_t op = words.empty() ? 0u : words[0] >> 24;
  if ((op & 0xE0u) != 0x20u) {
    return;
  }
  const std::uint32_t corners = (op & 0x08u) != 0u ? 4u : 3u;
  const std::uint32_t stride = 1u + ((op & 0x04u) != 0u ? 1u : 0u) + ((op & 0x10u) != 0u ? 1u : 0u);
  if (1u + (corners - 1u) * stride >= words.size()) {
    return;
  }
  std::array<Point, 4> at{};
  for (std::uint32_t corner = 0; corner < corners; ++corner) {
    const std::uint32_t word = words[1u + corner * stride];
    at[corner] = {.x = static_cast<float>(static_cast<std::int16_t>(word & 0xFFFFu)),
                  .y = static_cast<float>(static_cast<std::int16_t>(word >> 16))};
  }
  out.push_back({.at = {at[0], at[1], at[2]}, .slot = slot});
  if (corners == 4u) {
    out.push_back({.at = {at[1], at[2], at[3]}, .slot = slot});
  }
}

bool ListedCover::covers(const Triangle &triangle, Point point) {
  bool negative = false;
  bool positive = false;
  for (std::size_t i = 0; i < 3; ++i) {
    const Point &from = triangle.at[i];
    const Point &to = triangle.at[(i + 1) % 3];
    const float side = (to.x - from.x) * (point.y - from.y) - (to.y - from.y) * (point.x - from.x);
    negative = negative || side < 0.0F;
    positive = positive || side > 0.0F;
  }
  return negative != positive;
}

void ListedCover::read() {
  read_ = true;
  const psx::present::EmitMemory mem(core_);
  const std::uint32_t table = listed_.orderingTable & kAddressMask;
  const std::uint32_t first = listed_.first & kAddressMask;
  const std::uint32_t end = listed_.end & kAddressMask;
  std::uint32_t slot = 0;
  std::uint32_t node = table;
  for (std::uint32_t nodes = 0; (node & kTableEnd) == 0u && nodes < kMostNodes; ++nodes) {
    const std::uint32_t tag = mem.mem_r32(node);
    const std::uint32_t count = tag >> 24;
    if (node >= table && node < table + listed_.slots * 4u) {
      slot = (node - table) / 4u;
    } else if (node >= first && node < end && count != 0u && count <= kPacketWords) {
      std::array<std::uint32_t, kPacketWords> words{};
      mem.readWords(node + 4u, std::span(words.data(), count));
      trianglesOf(std::span(words.data(), count), slot, triangles_);
    }
    node = tag & kAddressMask;
  }
  share();
}

void ListedCover::share() {
  across_ = (listed_.columns.right - listed_.columns.left + kSquare - 1) / kSquare;
  const int down = (listed_.bottom - listed_.top + kSquare - 1) / kSquare;
  squares_.resize(static_cast<std::size_t>(across_ * down));
  // The squares from `least` to `most`, counted from `origin`; none of them past the picture.
  const auto reach = [](float least, float most, int origin, int count) {
    return std::pair(std::max(0, (static_cast<int>(least) - origin) / kSquare),
                     std::min(count - 1, (static_cast<int>(most) - origin) / kSquare));
  };
  for (std::uint32_t i = 0; i < triangles_.size(); ++i) {
    const auto &[a, b, c] = triangles_[i].at;
    const auto [left, right] = std::minmax({a.x, b.x, c.x});
    const auto [top, bottom] = std::minmax({a.y, b.y, c.y});
    const auto columns = reach(left, right, listed_.columns.left, across_);
    const auto rows = reach(top, bottom, listed_.top, down);
    for (int row = rows.first; bottom >= static_cast<float>(listed_.top) && row <= rows.second; ++row) {
      for (int column = columns.first; right >= static_cast<float>(listed_.columns.left) && column <= columns.second;
           ++column) {
        squares_[static_cast<std::size_t>(row * across_ + column)].push_back(i);
      }
    }
  }
}

// The slot shown at `point` of the 4:3 picture, if nearer than the backdrops' and farther than `slot`; else `slot`.
std::uint32_t ListedCover::slotAt(Point point, std::uint32_t slot) {
  if (point.x < static_cast<float>(listed_.columns.left) + kSliver ||
      point.x >= static_cast<float>(listed_.columns.right) - kSliver || point.y < static_cast<float>(listed_.top) ||
      point.y >= static_cast<float>(listed_.bottom)) {
    return slot;
  }
  if (!read_) {
    read();
  }
  const int column = (static_cast<int>(point.x) - listed_.columns.left) / kSquare;
  const int row = (static_cast<int>(point.y) - listed_.top) / kSquare;
  const auto &square = squares_[static_cast<std::size_t>(row * across_ + column)];
  const auto shown = std::find_if(square.rbegin(), square.rend(), [&](std::uint32_t listed) {
    return covers(triangles_[listed], point);
  });
  if (shown == square.rend() || triangles_[*shown].slot < listed_.pastBackdrops) {
    return slot;
  }
  return std::min(slot, triangles_[*shown].slot);
}

std::uint32_t ListedCover::slotFor(std::span<const std::uint32_t> words, std::uint32_t slot) {
  asked_.clear();
  trianglesOf(words, slot, asked_);
  for (const Triangle &triangle : asked_) {
    for (const auto &[a, b] : kSamples) {
      const float c = 1.0F - a - b;
      slot = slotAt({.x = triangle.at[0].x * a + triangle.at[1].x * b + triangle.at[2].x * c,
                     .y = triangle.at[0].y * a + triangle.at[1].y * b + triangle.at[2].y * c},
                    slot);
    }
    // And down the columns just inside both edges, for one that hardly crosses.
    for (const float column : {static_cast<float>(listed_.columns.left) + kSliver,
                               static_cast<float>(listed_.columns.right) - kSliver - 1.0F}) {
      std::array<float, 2> ends{std::numeric_limits<float>::max(), std::numeric_limits<float>::lowest()};
      for (std::size_t side = 0; side < 3; ++side) {
        const Point &from = triangle.at[side];
        const Point &to = triangle.at[(side + 1) % 3];
        if ((from.x <= column) != (to.x <= column)) {
          const float y = from.y + (to.y - from.y) * (column - from.x) / (to.x - from.x);
          ends = {std::min(ends[0], y), std::max(ends[1], y)};
        }
      }
      if (ends[0] >= ends[1]) {
        continue;
      }
      ends = {std::max(ends[0], static_cast<float>(listed_.top)),
              std::min(ends[1], static_cast<float>(listed_.bottom) - 1.0F)};
      for (const float part : kDownColumn) {
        slot = slotAt({.x = column, .y = ends[0] + (ends[1] - ends[0]) * part}, slot);
      }
    }
  }
  return slot;
}

} // namespace crash
