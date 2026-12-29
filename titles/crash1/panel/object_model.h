// object_model.h — Crash 1's object models: polygons over one frame of a vertex animation (crash-bandicoot-decomp
// docs/notes/vertex-frames.md, object-models.md).
#pragma once

#include "panel/mesh.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace crash1 {

// g_wgeo_tex_anim_masks: the texels of a polygon's corners for each shape a texture region can have. The game keeps it
// in its executable.
class TextureShapes {
public:
  static std::optional<TextureShapes> read(psx::cd::Disc &disc);
  crash::Bytes shape(std::uint32_t index) const;

private:
  explicit TextureShapes(std::vector<std::uint8_t> table) : table_(std::move(table)) {}
  std::vector<std::uint8_t> table_;
};

// What a vertex holds beside its place: a normal to light its polygon's colour by, or a colour of its own.
enum class VertexKind : std::uint8_t { Lit, Coloured };

// Frame `frame` of `animation`, which names its model itself.
crash::Mesh readObjectModel(
    crash::LevelFile &level, const TextureShapes &shapes, crash::EntryId animation, std::size_t frame, VertexKind kind);

// The GTE's light: the normals through `directions`, what faces away dark, that through `colours`, over the light from
// everywhere; 1 leaves a colour as it is.
struct Light {
  std::array<std::array<float, 3>, 3> directions{};
  std::array<std::array<float, 3>, 3> colours{};
  std::array<float, 3> everywhere{};
};
void light(crash::Mesh &mesh, const Light &light);

} // namespace crash1
