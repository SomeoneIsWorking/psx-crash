#include "crash1/render/near_clip.h"

#include "gte.h"
#include "gte_registers.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace crash1 {
namespace {

// The screen a cut triangle is kept to, wide of any canvas and inside the GPU's largest triangle.
inline constexpr float kScreenX = 500.0F;
inline constexpr float kScreenY = 250.0F;
inline constexpr float kRotationOne = 4096.0F;
inline constexpr float kOffsetOne = 65536.0F;

struct Corner {
  ViewPoint view;
  std::array<float, 2> texel{};
  std::array<float, 3> colour{};
};

Corner mix(const Corner &a, const Corner &b, float t) {
  const auto lerp = [t](float from, float to) {
    return from + (to - from) * t;
  };
  Corner out;
  out.view = {.x = lerp(a.view.x, b.view.x), .y = lerp(a.view.y, b.view.y), .z = lerp(a.view.z, b.view.z)};
  for (std::size_t i = 0; i < out.texel.size(); ++i) {
    out.texel[i] = lerp(a.texel[i], b.texel[i]);
  }
  for (std::size_t i = 0; i < out.colour.size(); ++i) {
    out.colour[i] = lerp(a.colour[i], b.colour[i]);
  }
  return out;
}

// The part of `shape` where `inside` is not negative.
template <typename Plane> std::vector<Corner> cut(const std::vector<Corner> &shape, Plane inside) {
  std::vector<Corner> out;
  for (std::size_t i = 0; i < shape.size(); ++i) {
    const Corner &from = shape[i];
    const Corner &to = shape[(i + 1) % shape.size()];
    const float a = inside(from.view);
    const float b = inside(to.view);
    if (a >= 0.0F) {
      out.push_back(from);
    }
    if ((a >= 0.0F) != (b >= 0.0F)) {
      out.push_back(mix(from, to, a / (a - b)));
    }
  }
  return out;
}

// The GTE divides truly down to H / 2.
std::vector<Corner> visible(const std::vector<Corner> &shape, const Lens &lens) {
  const float slopeX = kScreenX / lens.focal;
  const float slopeY = kScreenY / lens.focal;
  std::vector<Corner> out = cut(shape, [&](const ViewPoint &p) {
    return p.z - lens.focal * 0.5F - 1.0F;
  });
  out = cut(out, [&](const ViewPoint &p) {
    return p.z * slopeX - p.x;
  });
  out = cut(out, [&](const ViewPoint &p) {
    return p.z * slopeX + p.x;
  });
  out = cut(out, [&](const ViewPoint &p) {
    return p.z * slopeY - p.y;
  });
  return cut(out, [&](const ViewPoint &p) {
    return p.z * slopeY + p.y;
  });
}

// Where each corner's words are in a packet.
struct Layout {
  std::uint32_t stride = 0; // words from one corner to the next
  std::uint32_t first = 1;  // the first corner's vertex word
  bool textured = false;
  bool shaded = false;
};

std::optional<Layout> layoutOf(const TrianglePacket &packet) {
  const std::uint32_t code = packet.words[0] >> 24;
  if ((code & 0xE8u) != 0x20u) { // a triangle, not a quad
    return std::nullopt;
  }
  const bool textured = (code & 0x04u) != 0u;
  const bool shaded = (code & 0x10u) != 0u;
  const Layout layout{.stride = 1u + (textured ? 1u : 0u) + (shaded ? 1u : 0u), .textured = textured, .shaded = shaded};
  const std::uint32_t words = layout.first + 2u * layout.stride + (textured ? 2u : 1u);
  return packet.count == words ? std::optional(layout) : std::nullopt;
}

std::uint32_t byteOf(float value) {
  return static_cast<std::uint32_t>(std::clamp(std::lround(value), 0L, 255L));
}

} // namespace

ViewTriangle viewTriangle(psx::cpu::Gte &gte) {
  std::array<float, 9> rotation{};
  for (std::uint32_t i = 0; i < rotation.size(); ++i) {
    const std::uint32_t word = gte.readControl(psx::gte::kRotation + i / 2u);
    rotation[i] =
        static_cast<float>(static_cast<std::int16_t>(i % 2u == 0u ? word & 0xFFFFu : word >> 16)) / kRotationOne;
  }
  std::array<float, 3> translation{};
  for (std::uint32_t i = 0; i < translation.size(); ++i) {
    translation[i] = static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kTranslationX + i)));
  }
  ViewTriangle out;
  for (std::uint32_t corner = 0; corner < out.size(); ++corner) {
    const std::uint32_t xy = gte.readData(psx::gte::kVxy0 + corner * 2u);
    const std::array<float, 3> at{
        static_cast<float>(static_cast<std::int16_t>(xy & 0xFFFFu)),
        static_cast<float>(static_cast<std::int16_t>(xy >> 16)),
        static_cast<float>(static_cast<std::int16_t>(gte.readData(psx::gte::kVz0 + corner * 2u)))};
    const auto row = [&](std::size_t r) {
      return rotation[r * 3] * at[0] + rotation[r * 3 + 1] * at[1] + rotation[r * 3 + 2] * at[2] + translation[r];
    };
    out[corner] = {.x = row(0), .y = row(1), .z = row(2)};
  }
  return out;
}

Lens lensOf(psx::cpu::Gte &gte) {
  return {.focal = static_cast<float>(gte.readControl(psx::gte::kH) & 0xFFFFu),
          .centreX = static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kOfx))) / kOffsetOne,
          .centreY = static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kOfy))) / kOffsetOne};
}

void clipNear(const TrianglePacket &packet,
              const ViewTriangle &triangle,
              const Lens &lens,
              std::vector<TrianglePacket> &out) {
  const std::optional<Layout> layout = layoutOf(packet);
  if (!layout) {
    return;
  }
  std::vector<Corner> shape(3);
  for (std::uint32_t i = 0; i < 3u; ++i) {
    const std::uint32_t at = layout->first + i * layout->stride;
    shape[i].view = triangle[i];
    if (layout->textured) {
      shape[i].texel = {static_cast<float>(packet.words[at + 1u] & 0xFFu),
                        static_cast<float>((packet.words[at + 1u] >> 8) & 0xFFu)};
    }
    const std::uint32_t colour = packet.words[layout->shaded ? at - 1u : 0u];
    shape[i].colour = {static_cast<float>(colour & 0xFFu),
                       static_cast<float>((colour >> 8) & 0xFFu),
                       static_cast<float>((colour >> 16) & 0xFFu)};
  }
  shape = visible(shape, lens);
  for (std::size_t last = 2; last < shape.size(); ++last) {
    TrianglePacket piece = packet;
    const std::array<const Corner *, 3> corners{&shape[0], &shape[last - 1], &shape[last]};
    for (std::uint32_t i = 0; i < 3u; ++i) {
      const Corner &corner = *corners[i];
      const std::uint32_t at = layout->first + i * layout->stride;
      GtePlace place{};
      place.x = lens.centreX + corner.view.x * lens.focal / corner.view.z;
      place.y = lens.centreY + corner.view.y * lens.focal / corner.view.z;
      place.z = corner.view.z;
      if (packet.places[at]) {
        place.model = packet.places[at]->model;
        place.site = packet.places[at]->site;
      }
      place.focal = lens.focal;
      place.centreX = lens.centreX;
      place.centreY = lens.centreY;
      const auto vertex = psx::gte::ProjectedVertex::nearest(place);
      piece.words[at] = vertex.word();
      piece.places[at] = vertex.place();
      if (layout->textured) {
        piece.words[at + 1u] =
            (packet.words[at + 1u] & 0xFFFF0000u) | (byteOf(corner.texel[1]) << 8) | byteOf(corner.texel[0]);
      }
      if (layout->shaded) {
        piece.words[at - 1u] = (packet.words[at - 1u] & 0xFF000000u) | (byteOf(corner.colour[2]) << 16) |
                               (byteOf(corner.colour[1]) << 8) | byteOf(corner.colour[0]);
      }
    }
    out.push_back(piece);
  }
}

bool reachesMargin(const ViewTriangle &triangle, const Lens &lens, float left, float right, float retail) {
  std::vector<Corner> shape(3);
  for (std::size_t i = 0; i < shape.size(); ++i) {
    shape[i].view = triangle[i];
  }
  shape = visible(shape, lens);
  if (shape.empty()) {
    return false;
  }
  float low = kScreenX;
  float high = -kScreenX;
  for (const Corner &corner : shape) {
    const float x = corner.view.x * lens.focal / corner.view.z;
    low = std::min(low, x);
    high = std::max(high, x);
  }
  return high >= left && low < right && (low < -retail || high >= retail);
}

} // namespace crash1
