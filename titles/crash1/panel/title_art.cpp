#include "crash1/panel/title_art.h"

#include "crash1/panel/object_model.h"
#include "crash1/panel/tile_picture.h"

#include "panel/art_stage.h"

#include <array>
#include <cstddef>

namespace crash1 {
namespace {

using crash::entryId;

// The main menu with its sign up, measured in a running game (crash-bandicoot-decomp docs/notes/title-scene.md).
constexpr crash::StageView kView{
    .width = 512, .height = 216, .centreX = 256, .centreY = 108, .focal = 500, .pixelAspect = 0.625};
// The picture has 240 lines, of which the screen's window shows those from the 13th.
constexpr int kPictureTop = -12;
constexpr crash::EntryId kBeach = entryId("5MapP");

constexpr crash::Placement kSign{.rows = {{{1, 0, 0}, {0, -0.625f, 0}, {0, 0, -1}}}, .at = {0, 0, 3603}};
constexpr crash::Placement kBoard{.rows = {{{2, 0, 0}, {0, -0.625f, 0}, {0, 0, -1}}}, .at = {0, 0, 3603}};
constexpr crash::Placement kCrash{.rows = {{{-0.94f, 0, -0.3415f}, {0, -0.625f, 0}, {0.3415f, 0, -0.94f}}},
                                  .at = {160, 440, 916}};

struct Part {
  crash::EntryId animation;
  std::size_t frame;
  const crash::Placement &placement;
  int nearer; // slots of the ordering table
};
constexpr int kLetters = 60;
constexpr std::size_t kLettersDown = 55; // the frame they have landed in
constexpr std::array kParts{Part{entryId("Lo4pV"), 11, kBoard, 40},
                            Part{entryId("Lo1pV"), 52, kSign, 0},
                            Part{entryId("Lo5pV"), kLettersDown, kSign, kLetters},
                            Part{entryId("Lo6pV"), kLettersDown, kSign, kLetters},
                            Part{entryId("Lo7pV"), kLettersDown, kSign, kLetters},
                            Part{entryId("Lo8pV"), kLettersDown, kSign, kLetters},
                            Part{entryId("Lo9pV"), kLettersDown, kSign, kLetters},
                            Part{entryId("LoapV"), kLettersDown, kSign, kLetters},
                            Part{entryId("LobpV"), kLettersDown, kSign, kLetters},
                            Part{entryId("LocpV"), kLettersDown, kSign, kLetters},
                            Part{entryId("LodpV"), kLettersDown, kSign, kLetters}};

// Crash is lit: his own light matrices, 0x1000 a unit, and the light from everywhere.
constexpr Light kCrashLight{
    .directions = {{{0.599f, 0.5f, 1.281f}, {0.476f, 0.5f, 1.237f}, {-0.94f, -0.5f, -0.341f}}},
    .colours = {{{0.0623f, 0.0623f, 0.0244f}, {0.0623f, 0.0623f, 0.0244f}, {0.0623f, 0.0623f, 0.0623f}}},
    .everywhere = {0.149f, 0.149f, 0.149f}};

} // namespace

std::optional<psx::present::ArtScene> titleArt(psx::cd::Disc &disc) {
  const std::optional<TextureShapes> shapes = TextureShapes::read(disc);
  if (!shapes) {
    return std::nullopt;
  }
  crash::LevelFile level(disc, "\\S1\\S0000019");
  crash::ArtStage stage(level, kView);
  addTilePicture(level, kBeach, 0, kPictureTop, stage.scene());
  for (const Part &part : kParts) {
    stage.add(
        readObjectModel(level, *shapes, part.animation, part.frame, VertexKind::Coloured), part.placement, part.nearer);
  }
  crash::Mesh crash = readObjectModel(level, *shapes, entryId("WiS1V"), 5, VertexKind::Lit);
  light(crash, kCrashLight);
  stage.add(crash, kCrash);
  return stage.finish();
}

} // namespace crash1
