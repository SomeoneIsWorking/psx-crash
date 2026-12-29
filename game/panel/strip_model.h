// strip_model.h — Crash 2 and 3's models: packed strips of triangles over a vertex animation's frames.
#pragma once

#include "panel/mesh.h"

#include <cstddef>

namespace crash {

// Where the two games' vertex frames differ (crash2-decomp docs/notes/models.md).
struct StripFormat {
  std::size_t dataOffset = 0; // of the frame's word that names its vertices
  int step = 0;               // units a vertex byte counts
};
inline constexpr StripFormat kCrash2Strips{.dataOffset = 0x14, .step = 4};
inline constexpr StripFormat kCrash3Strips{.dataOffset = 0x18, .step = 32};

// `model` posed by frame `frame` of `animation`; an animated texture shows its first picture.
Mesh readStripModel(LevelFile &level, const StripFormat &format, EntryId model, EntryId animation, std::size_t frame);

} // namespace crash
