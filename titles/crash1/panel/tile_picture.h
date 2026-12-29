// tile_picture.h — a full-screen picture of Crash 1's title engine: 32 columns of 16x16 tiles, 512x240 in all.
#pragma once

#include "art_scene.h"
#include "panel/level_file.h"

namespace crash1 {

// The picture `map` (a MDAT entry) lays out, uploaded to VRAM right of `crash::ArtStage`'s pages and canvas and put
// behind the scene's triangles, its left top corner at canvas pixel (`x`, `y`).
void addTilePicture(crash::LevelFile &level, crash::EntryId map, int x, int y, psx::present::ArtScene &scene);

} // namespace crash1
