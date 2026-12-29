#include "crash3/panel/title_art.h"

#include "panel/art_stage.h"
#include "panel/strip_model.h"

#include <array>
#include <cstddef>

namespace crash3 {
namespace {

using crash::entryId;

// The title with its logo in place, measured in a running game (crash3-decomp docs/notes/title-scene.md).
constexpr crash::StageView kView{
    .width = 616, .height = 216, .centreX = 308, .centreY = 108, .focal = 288, .pixelAspect = 0.625};
constexpr crash::Placement kSky{.rows = {{{0.0497f, 0, 0}, {0, -0.0186f, -0.0006f}, {0, 0.0003f, -0.0498f}}}, .at = {}};
constexpr crash::Placement kLogo{.rows = {{{1, 0, 0}, {0, -0.6252f, -0.01f}, {0, 0.015f, -1}}}, .at = {0, -21, 3386}};

struct Part {
  crash::EntryId model;
  crash::EntryId animation;
  std::size_t frame;
  int nearer; // slots of the ordering table
};
constexpr std::array kParts{Part{entryId("Cl3YG"), entryId("Cl3YV"), 0, -56},
                            Part{entryId("FiHYG"), entryId("FiHYV"), 100, 50},
                            Part{entryId("ThrYG"), entryId("ThrYV"), 95, 52},
                            Part{entryId("LC3YG"), entryId("LC3YV"), 0, 54},
                            Part{entryId("Co2YG"), entryId("Co2YV"), 0, 58},
                            Part{entryId("RinYG"), entryId("RinYV"), 2, -58},
                            Part{entryId("Wa1YG"), entryId("Wa2YV"), 0, 60},
                            Part{entryId("Li1YG"), entryId("Li1YV"), 2, 60},
                            Part{entryId("Ar3YG"), entryId("Ar3YV"), 0, -60}};
constexpr int kBehindAll = -4000;

} // namespace

std::optional<psx::present::ArtScene> titleArt(psx::cd::Disc &disc) {
  crash::LevelFile level(disc, "\\S3\\S000003C");
  crash::ArtStage stage(level, kView);
  stage.add(readStripModel(level, crash::kCrash3Strips, entryId("Sk1YG"), entryId("Sk1YV"), 0), kSky, kBehindAll);
  stage.addStars(kBehindAll + 1000);
  for (const Part &part : kParts) {
    stage.add(readStripModel(level, crash::kCrash3Strips, part.model, part.animation, part.frame), kLogo, part.nearer);
  }
  return stage.finish();
}

} // namespace crash3
