#include "crash1/panel/object_model.h"

#include "disc_file.h"

#include <algorithm>
#include <array>
#include <utility>

namespace crash1 {
namespace {

using crash::Bytes;

constexpr const char *kExecutable = "\\SCUS_949.00;1";
constexpr std::uint32_t kExecutableHeader = 0x800;
constexpr std::uint32_t kTextAddress = 0x80010000u;
constexpr std::uint32_t kShapes = 0x80051774u;
constexpr std::uint32_t kShapeCount = 1024;
constexpr std::uint32_t kShapeBytes = 8;

// A vertex frame.
constexpr std::size_t kFrameModel = 4;
constexpr std::size_t kFrameOrigin = 8;
constexpr std::size_t kFrameVertices = 0x38;
constexpr int kVertexCentre = 0x80;
constexpr int kVertexStep = 4;

// A model: its header and materials, then its polygons.
constexpr std::size_t kModelScale = 4;
constexpr std::size_t kMaterials = 0x14;
constexpr std::size_t kPolygonBytes = 8;
constexpr std::uint16_t kMaterialIndex = 0x7FFF;
constexpr std::uint16_t kUnlit = 0x8000;
constexpr float kScaleOne = 4096.0f;
// The GTE's intensities end just short of this.
constexpr float kBrightest = 8.0f;

// A material's flags, over its colour.
constexpr int kFlagsShift = 24;
constexpr std::uint32_t kTextured = 0x80;
constexpr std::uint32_t kBlendBits = 0x60; // as in a texpage word; all set is opaque
constexpr std::uint32_t kTwoSided = 0x10;
constexpr std::uint32_t kClutColumn = 0x0F;

// The vertex colour moved to black under a material channel below 0x80, to white from there up.
std::uint8_t shaded(std::uint8_t colour, std::uint8_t material) {
  constexpr int kMiddle = 0x80;
  constexpr int kStep = 32;
  constexpr int kOne = 4096;
  const bool darker = material < kMiddle;
  const int target = darker ? 0 : 0xFF;
  const int part = (darker ? kMiddle - 1 - material : material - kMiddle) * kStep;
  return static_cast<std::uint8_t>(colour + ((target - colour) * part / kOne));
}

void texture(crash::MeshPolygon &polygon, const TextureShapes &shapes, const Bytes &material, std::uint32_t flags) {
  const std::uint32_t region = material.u32(8);
  const std::uint32_t depth = (region >> 20) & 3;
  polygon.page = material.u32(4);
  polygon.texPage = static_cast<std::uint16_t>((depth << 7) | ((region >> 18) & 3) | (flags & kBlendBits));
  polygon.clut = static_cast<std::uint16_t>((flags & kClutColumn) | (region & 0x1FC0));
  const std::uint32_t corner = (((region >> 10) & 0xF8) >> depth) | ((region & 0x1F) << 10);
  const Bytes shape = shapes.shape(region >> 22);
  for (std::size_t i = 0; i < polygon.corners.size(); ++i) {
    const std::uint32_t texel = shape.u16(i * 2) + corner;
    polygon.corners[i].u = static_cast<std::uint8_t>(texel);
    polygon.corners[i].v = static_cast<std::uint8_t>(texel >> 8);
  }
}

} // namespace

std::optional<TextureShapes> TextureShapes::read(psx::cd::Disc &disc) {
  std::vector<std::uint8_t> table;
  if (!psx::cd::readDiscFileRange(
          disc, kExecutable, kExecutableHeader + (kShapes - kTextAddress), kShapeCount * kShapeBytes, table)) {
    return std::nullopt;
  }
  return TextureShapes(std::move(table));
}

Bytes TextureShapes::shape(std::uint32_t index) const {
  return Bytes(table_).from(static_cast<std::size_t>(index) * kShapeBytes, kShapeBytes);
}

crash::Mesh readObjectModel(crash::LevelFile &level,
                            const TextureShapes &shapes,
                            crash::EntryId animation,
                            std::size_t frame,
                            VertexKind kind) {
  const Bytes pose = level.item(animation, frame);
  const crash::EntryId model = pose.u32(kFrameModel);
  const Bytes header = level.item(model, 0);
  const Bytes polygons = level.item(model, 1);
  const std::size_t count = std::min<std::size_t>(header.u32(0), polygons.size() / kPolygonBytes);
  crash::Mesh mesh(count);
  for (std::size_t i = 0; i < count; ++i) {
    crash::MeshPolygon &polygon = mesh[i];
    const Bytes words = polygons.from(i * kPolygonBytes, kPolygonBytes);
    const Bytes material = header.from(kMaterials + (static_cast<std::size_t>(words.u16(6) & kMaterialIndex) * 4), 12);
    const std::uint32_t flags = material.u32(0) >> kFlagsShift;
    for (std::size_t c = 0; c < polygon.corners.size(); ++c) {
      crash::MeshCorner &corner = polygon.corners[c];
      const Bytes vertex = pose.from(kFrameVertices + words.u16(c * 2), 6);
      for (std::size_t axis = 0; axis < corner.at.size(); ++axis) {
        const int place = vertex.u8(axis) + pose.s32(kFrameOrigin + (axis * 4)) - kVertexCentre;
        corner.at[axis] = static_cast<float>(place * kVertexStep) *
                          static_cast<float>(header.s32(kModelScale + (axis * 4))) / kScaleOne;
        const std::uint8_t own = vertex.u8(axis + 3);
        corner.normal[axis] = static_cast<std::int8_t>(own);
        corner.colour[axis] = kind == VertexKind::Lit ? material.u8(axis) : shaded(own, material.u8(axis));
      }
    }
    polygon.lit = kind == VertexKind::Lit && (words.u16(6) & kUnlit) == 0;
    polygon.facing = (flags & kTwoSided) != 0 ? crash::Facing::Both : crash::Facing::Clockwise;
    if ((flags & kTextured) != 0) {
      polygon.blended = (flags & kBlendBits) != kBlendBits;
      texture(polygon, shapes, material, flags);
    }
  }
  return mesh;
}

void light(crash::Mesh &mesh, const Light &light) {
  constexpr float kNormalOne = 16.0f; // the byte is a GTE halfword's upper half
  constexpr float kWhite = 255.0f;
  for (crash::MeshPolygon &polygon : mesh) {
    if (!polygon.lit) {
      continue;
    }
    for (crash::MeshCorner &corner : polygon.corners) {
      std::array<float, 3> reached{};
      for (std::size_t from = 0; from < reached.size(); ++from) {
        for (std::size_t axis = 0; axis < reached.size(); ++axis) {
          reached[from] += light.directions[from][axis] * static_cast<float>(corner.normal[axis]) / kNormalOne;
        }
        reached[from] = std::clamp(reached[from], 0.0f, kBrightest);
      }
      for (std::size_t channel = 0; channel < corner.colour.size(); ++channel) {
        float part = light.everywhere[channel];
        for (std::size_t from = 0; from < reached.size(); ++from) {
          part += light.colours[channel][from] * reached[from];
        }
        corner.colour[channel] = static_cast<std::uint8_t>(
            std::min(static_cast<float>(corner.colour[channel]) * std::min(part, kBrightest), kWhite));
      }
    }
  }
}

} // namespace crash1
