#include "render/object_margins.h"

#include "core.h"
#include "emit_memory.h"
#include "gp0_primitive_decode.h"
#include "gte_control.h"
#include "gte_registers.h"
#include "guest_redraw.h"
#include "guest_widescreen_projection.h"
#include "r3000.h"
#include "render/world_screen.h"
#include "runtime/guest_calls.h"

#include <algorithm>
#include <limits>
#include <lucent/log.h>
#include <utility>

namespace crash {
namespace {

inline constexpr const char *kName = "Crash objects";
inline constexpr std::uint32_t kAddressMask = 0x00FFFFFFu;
inline constexpr std::uint32_t kMainRam = 0x80000000u;
inline constexpr int kScreenRows = 0xD8;
// The scratchpad, which the drawers keep in $v1: the box's first corner, x and y packed, then z.
inline constexpr std::uint32_t kBoxCorner = 0x118u;
inline constexpr std::uint32_t kBoxDepth = 0x11Cu;
// Columns by which a box may be thought to reach a margin.
inline constexpr std::int64_t kReachSlack = 4;
// One in the GTE's rotation and in its screen offset.
inline constexpr std::int64_t kOne = 0x1000;
inline constexpr std::int64_t kOffsetOne = 0x10000;
inline constexpr std::array<std::uint32_t, 3> kScreenProjections{6u, 13u, 14u};

// The whole part of a fixed-point value, as the GTE's shift gives it.
constexpr std::int64_t floorOf(std::int64_t value, std::int64_t one) {
  return value / one - (value % one < 0 ? 1 : 0);
}

} // namespace

void ObjectMargins::open(Core &core, const Table &table) {
  nodes_.clear();
  opened_ = core.r[psx::cpu::kRa] == facts_.mainReturn && psx::present::frameWindows(core).drawn.total() != 0;
  if (!opened_) {
    return;
  }
  arguments_ = {core.r[psx::cpu::kA0], core.r[psx::cpu::kA1], core.r[psx::cpu::kA2], core.r[psx::cpu::kA3]};
  orderingTable_ = table.address;
  heads_.resize(table.slots);
}

void ObjectMargins::settleReach(const psx::present::EmitMemory &mem, Node &node, std::uint32_t end) {
  if (node.onScreen) {
    node.reach = {.left = false, .right = false};
    return;
  }
  std::uint32_t packet = node.first & kAddressMask;
  if (packet == (end & kAddressMask)) {
    return;
  }
  node.reach = {.left = false, .right = false};
  while (packet < (end & kAddressMask)) {
    words_.resize(mem.mem_r32(packet | kMainRam) >> 24);
    mem.readWords((packet | kMainRam) + 4u, words_);
    if (const psx::gpu::PacketColumns columns = psx::gpu::packetColumns(words_); !columns.empty()) {
      node.reach.left = node.reach.left || columns.left < 0;
      node.reach.right = node.reach.right || columns.right > world::kScreenColumns;
      if (droppedAt43(words_)) {
        drawn_.push_back(words_);
      }
    }
    packet += (static_cast<std::uint32_t>(words_.size()) + 1u) * 4u;
  }
}

void ObjectMargins::draw(Core &core, std::uint32_t drawObjects, std::uint32_t end) {
  if (!std::exchange(opened_, false)) {
    return;
  }
  const psx::present::EmitMemory mem(core);
  drawn_.clear();
  for (auto node = nodes_.rbegin(); node != nodes_.rend(); ++node) {
    settleReach(mem, *node, end);
    end = node->first;
  }
  std::ranges::sort(drawn_);
  mem.readWords(orderingTable_, heads_);
  packets_.clear();
  const auto margins = psx::present::frameWindows(core).drawn;
  drawMoved(core, {.drawObjects = drawObjects, .moved = margins.left});
  drawMoved(core, {.drawObjects = drawObjects, .moved = -margins.right});
  insertMargins(core, orderingTable_, packets_);
}

void ObjectMargins::drawMoved(Core &core, const MovedDraw &run) {
  const int moved = run.moved;
  wanted_.clear();
  std::ranges::copy_if(nodes_, std::back_inserter(wanted_), [moved](const Node &node) {
    return moved > 0 ? node.reach.left : node.reach.right;
  });
  if (moved == 0 || wanted_.empty()) {
    return;
  }
  psx::present::GuestRedraw redraw(core);
  core.gte().writeControl(psx::gte::kOfx,
                          core.gte().readControl(psx::gte::kOfx) + (static_cast<std::uint32_t>(moved) << 16));
  // The queue is a list through each entry's first word: only the wanted ones, in their order.
  for (std::size_t at = 0; at < wanted_.size(); ++at) {
    redraw.writeWord(wanted_[at].entry, at + 1u < wanted_.size() ? wanted_[at + 1u].entry : 0u);
  }
  std::array<std::uint32_t, 4> arguments = arguments_;
  arguments[0] = wanted_.front().entry;
  redrawn_.clear();
  moved_ = moved;
  const bool drawn = redraw.run(run.drawObjects, arguments);
  moved_ = 0;
  if (!drawn) {
    return;
  }
  const std::size_t before = packets_.size();
  collectMoved(
      psx::present::EmitMemory(core),
      {.name = kName, .orderingTable = orderingTable_, .heads = heads_, .moved = moved},
      [this](std::uint32_t address, std::span<const std::uint32_t> words) {
        const auto after = std::ranges::upper_bound(redrawn_, address, {}, [](const Node &node) {
          return node.first & kAddressMask;
        });
        if (after == redrawn_.begin()) {
          return false;
        }
        if (std::prev(after)->left) {
          return !insideOf43(words);
        }
        return droppedAt43(words) && !std::ranges::binary_search(drawn_, std::vector(words.begin(), words.end()));
      },
      packets_);
  lucent::debug("crash-object-margins",
                "{} of {} objects {}: {} packets",
                wanted_.size(),
                nodes_.size(),
                moved > 0 ? "left" : "right",
                packets_.size() - before);
}

bool ObjectMargins::nodeStart(Core &core, const Start &start) {
  if (moved_ != 0) {
    Node node = wanted_[std::min(redrawn_.size(), wanted_.size() - 1u)];
    node.first = start.first;
    redrawn_.push_back(node);
    return true;
  }
  if (opened_) {
    const std::uint32_t projection = core.mem_r8(start.object + facts_.projection);
    nodes_.push_back({.entry = start.entry,
                      .first = start.first,
                      .onScreen = std::ranges::find(kScreenProjections, projection) != kScreenProjections.end()});
  }
  return false;
}

ObjectMargins::Side ObjectMargins::boxReach(Core &core, std::uint32_t corner, std::uint32_t depth) const {
  psx::cpu::Gte &gte = core.gte();
  const auto low = [](std::uint32_t word) {
    return std::int64_t{static_cast<std::int16_t>(word & 0xFFFFu)};
  };
  const auto control = [&](std::uint32_t reg) {
    return std::int64_t{static_cast<std::int32_t>(gte.readControl(reg))};
  };
  std::array<std::uint32_t, psx::gte::kRotationWords> matrix{};
  for (std::uint32_t i = 0; i < matrix.size(); ++i) {
    matrix[i] = gte.readControl(psx::gte::kRotation + i);
  }
  const std::array<std::int64_t, 3> across{low(matrix[0]), low(matrix[0] >> 16), low(matrix[1])};
  const std::array<std::int64_t, 3> down{low(matrix[1] >> 16), low(matrix[2]), low(matrix[2] >> 16)};
  const std::array<std::int64_t, 3> away{low(matrix[3]), low(matrix[3] >> 16), low(matrix[4])};
  const std::int64_t distance = gte.readControl(psx::gte::kH) & 0xFFFFu;
  const std::int64_t extent = facts_.boxExtent;
  constexpr std::int64_t kFar = std::numeric_limits<std::int64_t>::max();
  std::int64_t left = kFar;
  std::int64_t right = -kFar;
  std::int64_t top = kFar;
  std::int64_t bottom = -kFar;
  for (std::uint32_t at = 0; at < 8u; ++at) {
    const std::array<std::int64_t, 3> place{low(corner) + ((at & 1u) != 0u ? extent : 0),
                                            low(corner >> 16) + ((at & 2u) != 0u ? extent : 0),
                                            low(depth) + ((at & 4u) != 0u ? extent : 0)};
    const auto along = [&](const std::array<std::int64_t, 3> &axis, std::uint32_t translation) {
      return control(translation) + floorOf(axis[0] * place[0] + axis[1] * place[1] + axis[2] * place[2], kOne);
    };
    const std::int64_t deep = along(away, psx::gte::kTranslationZ);
    if (deep < facts_.boxNear || deep <= 0) {
      continue;
    }
    const std::int64_t column =
        floorOf(control(psx::gte::kOfx), kOffsetOne) + along(across, psx::gte::kTranslationX) * distance / deep;
    const std::int64_t row =
        floorOf(control(psx::gte::kOfy), kOffsetOne) + along(down, psx::gte::kTranslationY) * distance / deep;
    left = std::min(left, column);
    right = std::max(right, column);
    top = std::min(top, row);
    bottom = std::max(bottom, row);
  }
  if (bottom < 0 || top >= kScreenRows) {
    return {};
  }
  const auto margins = psx::present::frameWindows(core).drawn;
  return {.left = left < kReachSlack && right >= -margins.left,
          .right = right >= world::kScreenColumns - kReachSlack && left < world::kScreenColumns + margins.right};
}

void ObjectMargins::boxTest(Core &core) {
  if (moved_ != 0) {
    core.r[psx::cpu::kT8] = 0u;
    return;
  }
  if (!completeOriginal(core, facts_.boxTest) || !opened_ || nodes_.empty()) {
    return;
  }
  const std::uint32_t scratch = core.r[psx::cpu::kV1];
  nodes_.back().left = core.r[psx::cpu::kT8] != 0u;
  nodes_.back().reach = boxReach(core, core.mem_r32(scratch + kBoxCorner), core.mem_r32(scratch + kBoxDepth));
}

} // namespace crash
