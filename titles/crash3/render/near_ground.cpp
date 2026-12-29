#include "crash3/render/near_ground.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "gte.h"
#include "gte_registers.h"
#include "guest_widescreen_projection.h"
#include "host_packets.h"
#include "projected_vertex.h"
#include "render/world_screen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace crash3 {
namespace {

constexpr std::uint32_t kFrameOt = 0x20u;
constexpr std::uint32_t kSceneCamera = 0x00u;
constexpr std::uint32_t kSceneCentre = 0x0Cu;
constexpr std::uint32_t kSceneTextures = 0xB4u;
constexpr std::uint32_t kSceneMap = 0xB8u;
constexpr std::uint32_t kCameraHeading = 0x10u;
constexpr std::uint32_t kCentreX = 0x14u;
constexpr std::uint32_t kCentreY = 0x18u;
constexpr std::uint32_t kCentreZ = 0x1Cu;

// The map is 64 x 64 points of (height, colour), a point 0x1000 units; the grid's points stand 0x400 projected units
// apart, the camera over the 24th.
constexpr std::uint32_t kMapOriginX = 0x39000u;
constexpr std::uint32_t kMapOriginZ = 0x38000u;
constexpr int kCell = 0x400;
constexpr int kCentre = 24;
// Only a cell nearer than this many can be too large or behind.
constexpr int kReach = 4;
constexpr int kCells = 2 * kReach;
constexpr int kFirst = kCentre - kReach;
constexpr int kDeepestSlot = 0x770;
constexpr int kLastSlot = 0x7FF;
// The largest column a packet's word holds and the largest step between two of its rows.
constexpr float kFarthestColumn = 1023.0F;
constexpr float kTallest = 511.0F;
// Each side of a cell in this many pieces, so a texel is a step across a piece.
constexpr int kPieces = 4;
constexpr float kNearest = 1.0F;
constexpr float kPictureRows = 240.0F;

struct Point {
  std::array<float, 3> view{};
  std::array<float, 3> colour{};
  std::array<float, 2> texel{};
};

float mix(float a, float b, float part) {
  return a + (b - a) * part;
}

Point between(const Point &a, const Point &b, float part) {
  Point out;
  for (std::size_t i = 0; i < 3; ++i) {
    out.view[i] = mix(a.view[i], b.view[i], part);
    out.colour[i] = mix(a.colour[i], b.colour[i], part);
  }
  for (std::size_t i = 0; i < 2; ++i) {
    out.texel[i] = mix(a.texel[i], b.texel[i], part);
  }
  return out;
}

class NearGround {
public:
  NearGround(Core &core, std::uint32_t frame, std::uint32_t scene)
      : core_(core), frame_(frame), scene_(scene), textures_(core.mem_r32(scene + kSceneTextures)),
        map_(core.mem_r32(scene + kSceneMap)) {
    const std::uint32_t centre = core.mem_r32(scene + kSceneCentre);
    const std::uint32_t x = core.mem_r32(centre + kCentreX) - kMapOriginX;
    const std::uint32_t z = core.mem_r32(centre + kCentreZ) - kMapOriginZ;
    mapX_ = static_cast<int>(x >> 12);
    mapZ_ = static_cast<int>(z >> 12);
    originX_ = -kCentre * kCell - static_cast<int>(x & 0xFFFu) / 4;
    originZ_ = -kCentre * kCell - static_cast<int>(z & 0xFFFu) / 4;
    level_ = static_cast<std::int32_t>(0u - core.mem_r32(centre + kCentreY)) >> 3;

    auto &gte = core.gte();
    const auto half = [&gte](std::uint32_t entry) {
      const std::uint32_t word = gte.readControl(psx::gte::kRotation + entry / 2u);
      return static_cast<float>(static_cast<std::int16_t>(entry % 2u == 0u ? word : word >> 16)) / 4096.0F;
    };
    for (std::uint32_t entry = 0; entry < turn_.size(); ++entry) {
      turn_[entry] = half(entry);
    }
    centreX_ = static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kOfx))) / 65536.0F;
    centreY_ = static_cast<float>(static_cast<std::int32_t>(gte.readControl(psx::gte::kOfy))) / 65536.0F;
    focal_ = static_cast<float>(gte.readControl(psx::gte::kH) & 0xFFFFu);

    const auto drawn = psx::present::frameWindows(core).drawn;
    left_ = static_cast<float>(-drawn.left);
    right_ = static_cast<float>(crash::world::kScreenColumns + drawn.right);
  }

  void draw() {
    // A missing cell's neighbours are filled too, behind the walk's own: its corners are whole pixels, so the edges
    // would not meet.
    std::array<std::array<bool, kCells + 2>, kCells + 2> missing{};
    for (int z = 0; z < kCells; ++z) {
      for (int x = 0; x < kCells; ++x) {
        missing[z + 1][x + 1] = isMissing(x + kFirst, z + kFirst);
      }
    }
    for (int z = 0; z < kCells; ++z) {
      for (int x = 0; x < kCells; ++x) {
        bool wanted = false;
        for (int row = z; row <= z + 2; ++row) {
          wanted = wanted || missing[row][x] || missing[row][x + 1] || missing[row][x + 2];
        }
        if (wanted) {
          cell(x + kFirst, z + kFirst);
        }
      }
    }
  }

private:
  // The grid point (x, z).
  [[nodiscard]] Point point(int x, int z) const {
    const std::uint32_t at =
        (static_cast<std::uint32_t>(x + mapX_) & 63u) | ((static_cast<std::uint32_t>(z + mapZ_) & 63u) << 6);
    const std::uint32_t word = core_.mem_r32(map_ + at * 4u);
    const std::array<float, 3> place{static_cast<float>(x * kCell + originX_),
                                     static_cast<float>((static_cast<int>(word >> 24) * 4 + level_) * 2),
                                     static_cast<float>(z * kCell + originZ_)};
    Point out;
    for (std::size_t row = 0; row < 3; ++row) {
      out.view[row] = turn_[row * 3] * place[0] + turn_[row * 3 + 1] * place[1] + turn_[row * 3 + 2] * place[2];
      out.colour[row] = static_cast<float>((word >> (8u * row)) & 0xFFu);
    }
    return out;
  }

  [[nodiscard]] float column(const Point &p) const {
    return centreX_ + focal_ * p.view[0] / p.view[2];
  }
  [[nodiscard]] float row(const Point &p) const {
    return centreY_ + focal_ * p.view[1] / p.view[2];
  }

  // Whether the retail walk leaves the cell's row out: it goes from the far side to one cell past the camera.
  [[nodiscard]] bool pastWalk(int x, int z) const {
    const std::uint32_t heading = core_.mem_r32(core_.mem_r32(scene_ + kSceneCamera) + kCameraHeading) + 0x200u;
    const int along = (heading & 0x400u) != 0u ? x : z;
    return (heading & 0x800u) != 0u ? along < kCentre - 1 : along > kCentre;
  }

  // Whether a packet cannot hold the cell: a corner the GTE's division overflows on, or too far or wide a step.
  [[nodiscard]] bool tooNear(const std::array<Point, 4> &corners) const {
    float top = 1e9F;
    float bottom = -1e9F;
    float left = 1e9F;
    float right = -1e9F;
    for (const Point &corner : corners) {
      if (corner.view[2] * 2.0F <= focal_) {
        return true;
      }
      left = std::min(left, column(corner));
      right = std::max(right, column(corner));
      top = std::min(top, row(corner));
      bottom = std::max(bottom, row(corner));
    }
    return left < -kFarthestColumn || right > kFarthestColumn || top < -kFarthestColumn || bottom > kFarthestColumn ||
           right - left > kFarthestColumn || bottom - top > kTallest;
  }

  // The corners in a packet's order.
  [[nodiscard]] std::array<Point, 4> cornersOf(int x, int z) const {
    return {point(x, z), point(x, z + 1), point(x + 1, z), point(x + 1, z + 1)};
  }

  [[nodiscard]] bool isMissing(int x, int z) const {
    return pastWalk(x, z) || tooNear(cornersOf(x, z));
  }

  void cell(int x, int z) {
    std::array<Point, 4> corners = cornersOf(x, z);
    const std::uint32_t texture = textures_ + ((static_cast<std::uint32_t>(x + 1 + mapX_) & 7u) << 4) +
                                  ((static_cast<std::uint32_t>(z + mapZ_) & 7u) << 7);
    const std::uint32_t first = core_.mem_r32(texture + 4u);
    const std::uint32_t second = core_.mem_r32(texture + 8u);
    const std::uint32_t rest = core_.mem_r32(texture + 12u);
    const std::array<std::uint32_t, 4> texels{first, second, rest, rest >> 16};
    float deepest = 0.0F;
    for (std::size_t i = 0; i < corners.size(); ++i) {
      corners[i].texel = {static_cast<float>(texels[i] & 0xFFu), static_cast<float>((texels[i] >> 8) & 0xFFu)};
      deepest = std::max(deepest, corners[i].view[2]);
    }
    triangles_.clear();
    for (int down = 0; down < kPieces; ++down) {
      for (int across = 0; across < kPieces; ++across) {
        piece(corners, across, down, static_cast<std::uint16_t>(first >> 16), static_cast<std::uint16_t>(second >> 16));
      }
    }
    if (triangles_.empty()) {
      return;
    }
    // Behind what stands on the cell: the slot of its farthest corner, as the walk sorts four equal depths.
    const int slot = std::clamp(kDeepestSlot - static_cast<int>(deepest / 8.0F), 0, kLastSlot);
    const std::uint32_t table = frame_ + kFrameOt;
    core_.hostPackets.insertTrianglesAfter(
        core_, table, table + static_cast<std::uint32_t>(slot) * 4u, triangles_, exe::Gfx_DrawTerrain);
  }

  void piece(const std::array<Point, 4> &corners, int across, int down, std::uint16_t clut, std::uint16_t page) {
    const auto at = [&corners](int a, int d) {
      const float right = static_cast<float>(a) / kPieces;
      const float far = static_cast<float>(d) / kPieces;
      return between(between(corners[0], corners[1], far), between(corners[2], corners[3], far), right);
    };
    polygon_ = {at(across, down), at(across, down + 1), at(across + 1, down + 1), at(across + 1, down)};
    // Cut to the space in front of the camera and to the picture's four sides, each a plane through the eye.
    cut([](const Point &p) {
      return p.view[2] - kNearest;
    });
    cut([this](const Point &p) {
      return focal_ * p.view[0] + (centreX_ - left_) * p.view[2];
    });
    cut([this](const Point &p) {
      return (right_ - centreX_) * p.view[2] - focal_ * p.view[0];
    });
    cut([this](const Point &p) {
      return focal_ * p.view[1] + centreY_ * p.view[2];
    });
    cut([this](const Point &p) {
      return (kPictureRows - centreY_) * p.view[2] - focal_ * p.view[1];
    });
    for (std::size_t i = 2; i < polygon_.size(); ++i) {
      psx::gpu::HostTriangle triangle{.clut = clut, .texPage = page};
      const std::array<const Point *, 3> from{&polygon_[0], &polygon_[i - 1], &polygon_[i]};
      for (std::size_t corner = 0; corner < from.size(); ++corner) {
        const Point &p = *from[corner];
        const float u = std::floor(p.texel[0]);
        const float v = std::floor(p.texel[1]);
        triangle.corner[corner] = psx::gte::ProjectedVertex::nearest({.x = column(p),
                                                                      .y = row(p),
                                                                      .z = p.view[2],
                                                                      .u = p.texel[0] - u,
                                                                      .v = p.texel[1] - v,
                                                                      .focal = focal_,
                                                                      .centreX = centreX_,
                                                                      .centreY = centreY_});
        triangle.texel[corner] =
            static_cast<std::uint16_t>(static_cast<std::uint32_t>(u) | (static_cast<std::uint32_t>(v) << 8));
        for (std::size_t channel = 0; channel < 3; ++channel) {
          triangle.colour[corner] |= static_cast<std::uint32_t>(std::lround(p.colour[channel])) << (8u * channel);
        }
      }
      triangles_.push_back(triangle);
    }
  }

  // Keeps the part of the polygon where `inside` is not negative.
  template <typename Inside> void cut(Inside inside) {
    std::vector<Point> kept;
    for (std::size_t i = 0; i < polygon_.size(); ++i) {
      const Point &from = polygon_[i];
      const Point &to = polygon_[(i + 1) % polygon_.size()];
      const float a = inside(from);
      const float b = inside(to);
      if (a >= 0.0F) {
        kept.push_back(from);
      }
      if ((a >= 0.0F) != (b >= 0.0F)) {
        kept.push_back(between(from, to, a / (a - b)));
      }
    }
    polygon_ = std::move(kept);
  }

  Core &core_;
  std::uint32_t frame_;
  std::uint32_t scene_;
  std::uint32_t textures_;
  std::uint32_t map_;
  int mapX_ = 0;
  int mapZ_ = 0;
  int originX_ = 0;
  int originZ_ = 0;
  int level_ = 0;
  std::array<float, 9> turn_{};
  float centreX_ = 0.0F;
  float centreY_ = 0.0F;
  float focal_ = 0.0F;
  float left_ = 0.0F;
  float right_ = 0.0F;
  std::vector<Point> polygon_;
  std::vector<psx::gpu::HostTriangle> triangles_;
};

} // namespace

void fillNearGround(Core &core, std::uint32_t frame, std::uint32_t scene) {
  NearGround(core, frame, scene).draw();
}

} // namespace crash3
