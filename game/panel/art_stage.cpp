#include "panel/art_stage.h"

#include <lucent/log.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <random>
#include <utility>

namespace crash {
namespace {

// A texture page as the archive holds it, in halfwords, and its places in the upper half of VRAM.
constexpr int kPageWidth = 256;
constexpr int kPageHeight = 128;
constexpr std::size_t kPagesAcross = ArtStage::kPageColumns / kPageWidth;
constexpr std::size_t kPagesDown = 2;
// A texpage word counts columns by 64 halfwords, a CLUT word by 16 with its row from bit 6.
constexpr std::size_t kTexPageColumns = kPageWidth / 64;
constexpr std::size_t kClutColumns = kPageWidth / 16;
constexpr int kClutRowShift = 6;
// The ordering table's slot: the sum of the corners' depths over 32.
constexpr float kSlotDepth = 32.0f;
// A panel fills the window's height; the picture is drawn once, for a 1080-line one.
constexpr int kPictureLines = 1080;

} // namespace

ArtStage::ArtStage(LevelFile &level, const StageView &view) : level_(level), view_(view) {
  scene_.canvas = {.x = 0, .y = kCanvasTop, .width = view.width, .height = view.height};
  scene_.lines = kPictureLines;
  scene_.pixelAspect = view.pixelAspect;
  scene_.black = true;
}

std::size_t ArtStage::pageSlot(EntryId page) {
  const auto found = std::ranges::find(pages_, page);
  const auto slot = static_cast<std::size_t>(found - pages_.begin());
  if (found != pages_.end()) {
    return slot;
  }
  pages_.push_back(page);
  const Bytes texels = level_.texturePage(page);
  if (texels.size() == 0 || slot >= kPagesAcross * kPagesDown) {
    return slot;
  }
  psx::present::ArtUpload upload{.rect = {.x = static_cast<int>(slot % kPagesAcross) * kPageWidth,
                                          .y = static_cast<int>(slot / kPagesAcross) * kPageHeight,
                                          .width = kPageWidth,
                                          .height = kPageHeight},
                                 .words = {}};
  upload.words.reserve(static_cast<std::size_t>(kPageWidth) * kPageHeight);
  for (std::size_t at = 0; at < texels.size(); at += 2) {
    upload.words.push_back(texels.u16(at));
  }
  scene_.uploads.push_back(std::move(upload));
  return slot;
}

void ArtStage::placeTexture(const MeshPolygon &polygon, psx::present::ArtTriangle &triangle) {
  const std::size_t slot = pageSlot(polygon.page);
  const std::size_t column = slot % kPagesAcross;
  const std::size_t top = slot / kPagesAcross * kPageHeight;
  triangle.textured = true;
  triangle.texPage = static_cast<std::uint16_t>(polygon.texPage | (column * kTexPageColumns));
  triangle.clut = static_cast<std::uint16_t>((polygon.clut | (column * kClutColumns)) + (top << kClutRowShift));
  for (std::size_t i = 0; i < triangle.corners.size(); ++i) {
    triangle.corners[i].u = polygon.corners[i].u;
    triangle.corners[i].v = static_cast<std::uint8_t>(polygon.corners[i].v + top);
  }
}

bool Placement::mirrors() const {
  const auto &[x, y, z] = rows;
  return (x[0] * ((y[1] * z[2]) - (y[2] * z[1]))) - (x[1] * ((y[0] * z[2]) - (y[2] * z[0]))) +
             (x[2] * ((y[0] * z[1]) - (y[1] * z[0]))) <
         0;
}

void ArtStage::add(const Mesh &mesh, const Placement &placement, int nearer) {
  const float side = placement.mirrors() ? -1.0f : 1.0f;
  for (const MeshPolygon &polygon : mesh) {
    Listed listed;
    float depth = 0;
    bool inView = true;
    for (std::size_t i = 0; i < polygon.corners.size(); ++i) {
      const MeshCorner &corner = polygon.corners[i];
      std::array<float, 3> at = placement.at;
      for (std::size_t row = 0; row < at.size(); ++row) {
        for (std::size_t axis = 0; axis < at.size(); ++axis) {
          at[row] += placement.rows[row][axis] * corner.at[axis];
        }
      }
      inView = inView && at[2] > 0;
      depth += at[2];
      listed.triangle.corners[i] = {.x = view_.centreX + (view_.focal * at[0] / at[2]),
                                    .y = view_.centreY + (view_.focal * at[1] / at[2]),
                                    .depth = at[2],
                                    .colour = corner.colour};
    }
    const auto &[a, b, c] = listed.triangle.corners;
    const float turn = side * (((b.x - a.x) * (c.y - a.y)) - ((c.x - a.x) * (b.y - a.y)));
    const bool away =
        (polygon.facing == Facing::Clockwise && turn < 0) || (polygon.facing == Facing::CounterClockwise && turn > 0);
    if (!inView || away) {
      continue;
    }
    if (polygon.page != 0) {
      placeTexture(polygon, listed.triangle);
    }
    listed.triangle.blended = polygon.blended;
    listed.slot = static_cast<int>(depth / kSlotDepth) - nearer;
    listed_.push_back(listed);
  }
}

void ArtStage::addStars(int nearer) {
  constexpr int kStars = 110;
  constexpr float kStarLine = 0.7f; // its height on the canvas
  const float width = kStarLine / static_cast<float>(view_.pixelAspect);
  std::minstd_rand places;
  const auto below = [&places](int bound) {
    return static_cast<int>(places() >> 8) % bound;
  };
  for (int star = 0; star < kStars; ++star) {
    const auto x = static_cast<float>(below(view_.width));
    const auto y = static_cast<float>(below(view_.height));
    const auto grey = static_cast<std::uint8_t>(80 + below(160));
    const auto corner = [&](float across, float down) {
      return psx::present::ArtCorner{
          .x = x + (across * width), .y = y + (down * kStarLine), .colour = {grey, grey, grey}};
    };
    for (const auto &last : {corner(0, 0), corner(1, 1)}) {
      listed_.push_back({.slot = -nearer, .triangle = {.corners = {corner(1, 0), corner(0, 1), last}}});
    }
  }
}

std::optional<psx::present::ArtScene> ArtStage::finish() {
  if (pages_.size() > kPagesAcross * kPagesDown) {
    lucent::warn("panel", "the picture's {} texture pages do not fit", pages_.size());
    return std::nullopt;
  }
  if (!level_.complete()) {
    return std::nullopt;
  }
  // The farthest slot first, and of one slot what was linked last.
  std::ranges::reverse(listed_);
  std::ranges::stable_sort(listed_, std::greater(), &Listed::slot);
  for (Listed &listed : listed_) {
    scene_.triangles.push_back(listed.triangle);
  }
  return std::move(scene_);
}

} // namespace crash
