// pose_blend.h — an object's vertex-animated pose in a Crash 1 in-between. Gool_ObjectTransform hands
// Gfx_TransformSvtx one SVTX frame (Gfx_TransformCvtx one CVTX frame), the object's animation frame as the tick left
// it, so a replay would draw the later tick's pose. Each real object pass records the pose every object showed; a
// replay's call draws a pose t of the way from the object's last shown one to its newest, written over the frame for
// that call only.
//
// Many animations set a frame only every second tick or slower. Blended across the one tick it changes in, such a pose
// moves and then stands still, over and over. The guest says how long it holds each frame, so with fps60 on a held
// frame's pose moves evenly over its hold, in the real pass too, and reaches the frame on the hold's last tick.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace crash1 {

class PoseBlend {
public:
  // The real object pass starts or ends; the in-betweens replayed after it blend from the pass before it.
  void openPass();
  void closePass();
  // Gfx_TransformSvtx and Gfx_TransformCvtx(frame, ot, object), from DrawReplay.
  static void registerOverrides(Core &core);
  // Run end: frames drawn blended, and drawn as the later tick because the object drew no matching frame last tick.
  void report() const;

private:
  // The tail bytes after a vertex's position: SVTX's signed normals or CVTX's unsigned colours.
  enum class Kind : std::uint8_t { Svtx, Cvtx };
  using Bytes = std::vector<std::uint8_t>;
  struct Pose {
    std::uint32_t object = 0;
    std::uint32_t exec = 0;
    Kind kind = Kind::Svtx;
    // The scale's x is negative: the pose is drawn with its left and right swapped.
    bool mirrored = false;
    // The guest's frame, the pose shown when it was set, and the pose shown this tick.
    Bytes target;
    Bytes start;
    Bytes shown;
    // Ticks the frame is reached over, and how many of them have been shown.
    std::uint32_t ticks = 1;
    std::uint32_t tick = 1;
  };
  // `pose` follows `earlier`, the object's pose last tick: it goes on towards the same frame, or sets out for a new
  // one.
  static void follow(Pose &pose, const Pose &earlier, std::uint32_t hold);
  // Whether the two are poses of one model, whose vertices pair.
  [[nodiscard]] static bool pairs(const Pose &earlier, const Pose &later);
  static void svtxOverride(Core *core);
  static void cvtxOverride(Core *core);
  void transform(Core &core, Kind kind, std::uint32_t frame, std::uint32_t object, std::optional<float> t);
  [[nodiscard]] static const Pose *poseOf(const std::vector<Pose> &poses, std::uint32_t object);

  bool recording_ = false;
  // The poses the previous real pass showed, and the running or last one's.
  std::vector<Pose> drawn_;
  std::vector<Pose> drawing_;
  // By Kind.
  std::array<std::uint64_t, 2> blended_{};
  std::array<std::uint64_t, 2> unpaired_{};
};

} // namespace crash1
