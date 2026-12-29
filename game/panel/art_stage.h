// art_stage.h — models placed before a camera as an ArtScene: their texture pages in its VRAM, their polygons on its
// canvas in the order the games' ordering table draws them.
#pragma once

#include "art_scene.h"
#include "panel/mesh.h"

#include <array>
#include <optional>
#include <vector>

namespace crash {

// A model's place in view space: the rows that turn and scale it, and where its origin comes to be. x is to the right,
// y down, z away; x and y in canvas pixels per unit at depth `StageView::focal`.
struct Placement {
  std::array<std::array<float, 3>, 3> rows{};
  std::array<float, 3> at{};

  // Whether it turns the model's inside out, as a mirror does; its polygons' visible sides change with it.
  bool mirrors() const;
};

struct StageView {
  int width = 0; // the canvas
  int height = 0;
  float centreX = 0; // where the view's axis meets it
  float centreY = 0;
  float focal = 0;          // the GTE's H
  double pixelAspect = 1.0; // a canvas pixel's width over its height
};

class ArtStage {
public:
  // `level` outlives this.
  ArtStage(LevelFile &level, const StageView &view);

  // The canvas takes the lower half of VRAM's first columns and the models' pages the upper half's first
  // `kPageColumns`; a title may upload into the rest of both.
  static constexpr int kPageColumns = 768;
  static constexpr int kCanvasTop = 256;

  psx::present::ArtScene &scene() {
    return scene_;
  }
  // `nearer`: how many slots of the ordering table before its own depth the model is drawn.
  void add(const Mesh &mesh, const Placement &placement, int nearer = 0);
  // Little stars at places of the port's own, `nearer` as a model at no depth has it.
  void addStars(int nearer);
  // The finished scene; nullopt when the disc did not have everything in it.
  std::optional<psx::present::ArtScene> finish();

private:
  struct Listed {
    int slot = 0; // of the ordering table: smaller is nearer
    psx::present::ArtTriangle triangle;
  };
  // The page's place in VRAM, uploaded on first use.
  std::size_t pageSlot(EntryId page);
  void placeTexture(const MeshPolygon &polygon, psx::present::ArtTriangle &triangle);

  LevelFile &level_;
  StageView view_;
  psx::present::ArtScene scene_;
  std::vector<EntryId> pages_;
  std::vector<Listed> listed_;
};

} // namespace crash
