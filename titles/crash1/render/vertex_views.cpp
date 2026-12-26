#include "crash1/render/vertex_views.h"

#include "crash1/render/world_sheet.h"

#include "core.h"
#include "gte.h"
#include "gte_registers.h"

#include <algorithm>

namespace crash1 {
namespace {

inline constexpr std::uint32_t kVertices = 0x1000u;
inline constexpr std::uint32_t kVertexBytes = 8u;
inline constexpr std::uint32_t kOffsetMask = 0x7FF8u;
// One in the GTE's rotation.
inline constexpr std::int64_t kOne = 0x1000;
inline constexpr std::int64_t kIrLimit = 0x7FFF;
inline constexpr std::int64_t kDeepest = 0xFFFF;
// Columns and rows left for the GTE's rounding.
inline constexpr double kSlack = 4.0;

enum Outside : std::uint8_t {
  kLeft = 0x01u,
  kRight = 0x02u,
  kAbove = 0x04u,
  kBelow = 0x08u,
  // Not past a retail column.
  kRetail = 0x10u,
};

} // namespace

VertexViews::VertexViews(const Screen &screen) : screen_(screen), views_(kVertices) {}

void VertexViews::open(psx::cpu::Gte &gte, std::uint32_t vertices) {
  for (std::uint32_t i = 0; i < 9u; ++i) {
    const std::uint32_t word = gte.readControl(psx::gte::kRotation + i / 2u);
    rotation_[i / 3u][i % 3u] = static_cast<std::int16_t>(i % 2u == 0u ? word & 0xFFFFu : word >> 16);
  }
  for (std::uint32_t axis = 0; axis < translation_.size(); ++axis) {
    translation_[axis] =
        std::int64_t{static_cast<std::int32_t>(gte.readControl(psx::gte::kTranslationX + axis))} * 4096;
  }
  constexpr double kOffsetOne = 65536.0;
  focal_ = static_cast<double>(gte.readControl(psx::gte::kH) & 0xFFFFu);
  centreX_ = static_cast<std::int32_t>(gte.readControl(psx::gte::kOfx)) / kOffsetOne;
  centreY_ = static_cast<std::int32_t>(gte.readControl(psx::gte::kOfy)) / kOffsetOne;
  vertices_ = vertices;
  ++opened_;
}

std::array<const VertexView *, 3> VertexViews::polygon(Core &core, std::uint32_t address) {
  const std::uint32_t first = core.mem_r32(address);
  const std::uint32_t second = core.mem_r32(address + 4u);
  return {at(core, (second >> 17) & kOffsetMask),
          at(core, (second >> 5) & kOffsetMask),
          at(core, (first >> 17) & kOffsetMask)};
}

const VertexView *VertexViews::at(Core &core, std::uint32_t offset) {
  VertexView &view = views_[offset / kVertexBytes];
  if (view.seen != opened_) {
    see(core, offset, view);
    view.seen = opened_;
  }
  return &view;
}

void VertexViews::see(Core &core, std::uint32_t offset, VertexView &view) const {
  const WorldVertex vertex{.first = core.mem_r32(vertices_ + offset), .second = core.mem_r32(vertices_ + offset + 4u)};
  const std::array<std::int64_t, 3> place{
      vertex.x(), static_cast<std::int16_t>((vertex.second >> 16) & 0xFFF8u), vertex.z()};
  std::array<std::int64_t, 3> sum{};
  for (std::size_t axis = 0; axis < sum.size(); ++axis) {
    const std::array<std::int64_t, 3> &row = rotation_[axis];
    sum[axis] = translation_[axis] + row[0] * place[0] + row[1] * place[1] + row[2] * place[2];
  }
  view.depth = static_cast<std::uint32_t>(std::clamp<std::int64_t>(sum[2] / kOne, 0, kDeepest));
  view.outside = 0;
  const auto saturates = [](std::int64_t value) {
    return value >= (kIrLimit + 1) * kOne || value < -kIrLimit * kOne;
  };
  if (saturates(sum[0]) || saturates(sum[1]) || sum[2] >= (kDeepest + 1) * kOne) {
    return;
  }
  // Each side of the picture is a plane through the eye, so a corner behind it is told apart too.
  constexpr auto kUnit = static_cast<double>(kOne);
  const double z = static_cast<double>(sum[2]) / kUnit;
  const double x = static_cast<double>(sum[0]) / kUnit * focal_ + centreX_ * z;
  const double y = static_cast<double>(sum[1]) / kUnit * focal_ + centreY_ * z;
  const auto past = [z](double value, double edge) {
    return value > edge * z;
  };
  const auto before = [z](double value, double edge) {
    return value < edge * z;
  };
  view.outside |= before(x, screen_.left - kSlack) ? kLeft : 0u;
  view.outside |= past(x, screen_.right + kSlack) ? kRight : 0u;
  view.outside |= before(y, -screen_.rows - kSlack) ? kAbove : 0u;
  view.outside |= past(y, screen_.rows + kSlack) ? kBelow : 0u;
  view.outside |= past(x, kSlack - screen_.retail) && before(x, screen_.retail - kSlack) ? kRetail : 0u;
}

} // namespace crash1
