#include "crash1/panel/tile_picture.h"

#include "panel/art_stage.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace crash1 {
namespace {

using crash::Bytes;

// The map's item 0: how many columns, rows and palettes, the palettes' entry, an image entry per column.
constexpr std::size_t kColumns = 0x00;
constexpr std::size_t kRows = 0x04;
constexpr std::size_t kPalettes = 0x08;
constexpr std::size_t kPaletteEntry = 0x78;
constexpr std::size_t kColumnImages = 0x1B0;

constexpr int kTile = 16; // pixels each way, a byte each
constexpr int kMostColumns = 32;
constexpr int kMostRows = 15;
constexpr int kPaletteColours = 256;
constexpr int kMostPalettes = 256;

// Two 8-bit texture pages side by side hold the tiles as the picture has them; the palettes lie below.
constexpr int kLeft = crash::ArtStage::kPageColumns;
constexpr int kPalettesTop = crash::ArtStage::kCanvasTop;
constexpr int kPageTiles = 16;
constexpr int kPageHalfWords = 128;
constexpr std::uint16_t kEightBit = 1u << 7;

} // namespace

void addTilePicture(crash::LevelFile &level, crash::EntryId map, int x, int y, psx::present::ArtScene &scene) {
  const Bytes header = level.item(map, 0);
  const int columns = std::min<int>(header.u8(kColumns), kMostColumns);
  const int rows = std::min<int>(header.u8(kRows), kMostRows);
  const int palettes = std::min<int>(header.u16(kPalettes), kMostPalettes);

  constexpr int kWidth = kMostColumns * kTile / 2;
  psx::present::ArtUpload tiles{.rect = {.x = kLeft, .y = 0, .width = kWidth, .height = kMostRows * kTile},
                                .words = {}};
  tiles.words.resize(static_cast<std::size_t>(kWidth) * kMostRows * kTile);
  for (int column = 0; column < columns; ++column) {
    const crash::EntryId image = header.u32(kColumnImages + (static_cast<std::size_t>(column) * 4));
    for (int row = 0; row < rows; ++row) {
      const Bytes tile = level.item(image, static_cast<std::size_t>(row));
      for (int at = 0; at < kTile * kTile / 2; ++at) {
        const int line = (row * kTile) + (at / (kTile / 2));
        const int place = (column * kTile / 2) + (at % (kTile / 2));
        tiles.words[(static_cast<std::size_t>(line) * kWidth) + place] =
            tile.u16(4 + (static_cast<std::size_t>(at) * 2));
      }
      scene.sprites.push_back(
          {.x = x + (column * kTile),
           .y = y + (row * kTile),
           .u = static_cast<std::uint8_t>(column % kPageTiles * kTile),
           .v = static_cast<std::uint8_t>(row * kTile),
           .width = kTile,
           .height = kTile,
           .texPage = static_cast<std::uint16_t>(kEightBit | ((kLeft + (column / kPageTiles * kPageHalfWords)) / 64)),
           .clut = static_cast<std::uint16_t>((kLeft / 16) | ((kPalettesTop + tile.u8(0)) << 6))});
    }
  }
  scene.uploads.push_back(std::move(tiles));

  psx::present::ArtUpload colours{.rect = {.x = kLeft, .y = kPalettesTop, .width = kPaletteColours, .height = palettes},
                                  .words = {}};
  for (int palette = 0; palette < palettes; ++palette) {
    const Bytes entry = level.item(header.u32(kPaletteEntry), static_cast<std::size_t>(palette));
    for (int colour = 0; colour < kPaletteColours; ++colour) {
      colours.words.push_back(entry.u16(static_cast<std::size_t>(colour) * 2));
    }
  }
  scene.uploads.push_back(std::move(colours));
}

} // namespace crash1
