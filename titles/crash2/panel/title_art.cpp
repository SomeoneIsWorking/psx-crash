#include "crash2/panel/title_art.h"

#include "panel/art_stage.h"
#include "panel/strip_model.h"

#include <array>
#include <cstddef>

namespace crash2 {
namespace {

using crash::entryId;

// The title with its logo in place, measured in a running game (crash2-decomp docs/notes/title-scene.md).
constexpr crash::StageView kView{
    .width = 616, .height = 216, .centreX = 308, .centreY = 108, .focal = 491, .pixelAspect = 0.625};
constexpr crash::Placement kSky{.rows = {{{-0.0838f, -0.1243f, 0}, {-0.0777f, 0.0524f, 0}, {0, 0, -1}}},
                                .at = {0, 0, 491}};
constexpr crash::Placement kLogo{.rows = {{{1.0498f, 0, 0}, {0, 0.1293f, 0.6417f}, {0, -0.9782f, 0.2173f}}},
                                 .at = {0, 36, 2400}};

struct Part {
  crash::EntryId model;
  crash::EntryId animation;
  std::size_t frame;
  int nearer; // slots of the ordering table
};
constexpr std::array kParts{Part{entryId("PL1YG"), entryId("PL2YV"), 40, -140},
                            Part{entryId("TC1YG"), entryId("TC2YV"), 20, -100},
                            Part{entryId("BA5YG"), entryId("BA5YV"), 0, 100},
                            Part{entryId("CS3YG"), entryId("CS3YV"), 0, -80},
                            Part{entryId("HO1YG"), entryId("HO1YV"), 40, -130},
                            Part{entryId("MO1YG"), entryId("MO1YV"), 36, -120},
                            Part{entryId("TW1YG"), entryId("TW1YV"), 40, -90}};
constexpr int kBehindAll = -2048;

} // namespace

std::optional<psx::present::ArtScene> titleArt(psx::cd::Disc &disc) {
  crash::LevelFile level(disc, "\\S3\\S000003C");
  crash::ArtStage stage(level, kView);
  stage.add(readStripModel(level, crash::kCrash2Strips, entryId("NE1YG"), entryId("NE1YV"), 0), kSky, kBehindAll);
  stage.addStars(kBehindAll + 1000);
  for (const Part &part : kParts) {
    stage.add(readStripModel(level, crash::kCrash2Strips, part.model, part.animation, part.frame), kLogo, part.nearer);
  }
  return stage.finish();
}

} // namespace crash2
