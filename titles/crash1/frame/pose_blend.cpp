#include "crash1/frame/pose_blend.h"

#include "blend.h"
#include "core.h"
#include "crash1/entry/session.h"
#include "crash1/frame/frame_facts.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/guest_calls.h"

#include <algorithm>
#include <lucent/log.h>
#include <utility>

namespace crash1 {
namespace {

namespace svtx = frame_facts::svtx;
using psx::present::lerpInt;

// A frame held longer than this is a pose the animation rests in, not a step of its motion: it is reached in one tick.
inline constexpr std::uint32_t kLongestGlide = 4u;

std::uint32_t frameBytes(Core &core, std::uint32_t frame) {
  return svtx::kVertices + core.mem_r32(frame + svtx::kVertexCount) * svtx::kVertexBytes;
}

std::uint32_t wordAt(const std::vector<std::uint8_t> &bytes, std::uint32_t offset) {
  return static_cast<std::uint32_t>(bytes[offset]) | static_cast<std::uint32_t>(bytes[offset + 1u]) << 8 |
         static_cast<std::uint32_t>(bytes[offset + 2u]) << 16 | static_cast<std::uint32_t>(bytes[offset + 3u]) << 24;
}

std::vector<std::uint8_t> readFrame(Core &core, std::uint32_t frame, std::uint32_t size) {
  std::vector<std::uint8_t> bytes(size);
  for (std::uint32_t i = 0; i < size; ++i) {
    bytes[i] = core.mem_r8(frame + i);
  }
  return bytes;
}

void writeFrame(Core &core, std::uint32_t frame, const std::vector<std::uint8_t> &bytes) {
  for (std::uint32_t i = 0; i < bytes.size(); ++i) {
    core.mem_w8(frame + i, bytes[i]);
  }
}

// The origin, box and collision point move linearly; a vertex's position bytes are unsigned, its normal bytes signed
// and its colour bytes unsigned.
std::vector<std::uint8_t>
blendFrames(const std::vector<std::uint8_t> &from, const std::vector<std::uint8_t> &to, float t, bool signedTail) {
  std::vector<std::uint8_t> out = to;
  for (std::uint32_t offset = svtx::kOrigin; offset < svtx::kVertices; offset += 4u) {
    const auto word = static_cast<std::uint32_t>(
        lerpInt(static_cast<std::int32_t>(wordAt(from, offset)), static_cast<std::int32_t>(wordAt(to, offset)), t));
    for (std::uint32_t i = 0; i < 4u; ++i) {
      out[offset + i] = static_cast<std::uint8_t>(word >> (8u * i));
    }
  }
  for (std::uint32_t offset = svtx::kVertices; offset < out.size(); ++offset) {
    const bool normal = signedTail && (offset - svtx::kVertices) % svtx::kVertexBytes >= svtx::kPositionBytes;
    const std::int32_t a = normal ? static_cast<std::int8_t>(from[offset]) : from[offset];
    const std::int32_t b = normal ? static_cast<std::int8_t>(to[offset]) : to[offset];
    out[offset] = static_cast<std::uint8_t>(lerpInt(a, b, t));
  }
  return out;
}

} // namespace

void PoseBlend::openPass() {
  recording_ = true;
  drawn_.swap(drawing_);
  drawing_.clear();
}

void PoseBlend::closePass() {
  recording_ = false;
}

void PoseBlend::report() const {
  lucent::info("crash1-replay",
               "poses: SVTX {} drawn blended, {} drawn as the later tick (no matching frame last tick); CVTX {}, {}",
               blended_[0],
               unpaired_[0],
               blended_[1],
               unpaired_[1]);
}

const PoseBlend::Pose *PoseBlend::poseOf(const std::vector<Pose> &poses, std::uint32_t object) {
  const auto it = std::ranges::find(poses, object, &Pose::object);
  return it == poses.end() ? nullptr : &*it;
}

bool PoseBlend::pairs(const Pose &earlier, const Pose &later) {
  return earlier.exec == later.exec && earlier.mirrored == later.mirrored && earlier.kind == later.kind &&
         earlier.shown.size() == later.target.size() &&
         wordAt(earlier.shown, svtx::kModel) == wordAt(later.target, svtx::kModel);
}

void PoseBlend::follow(Pose &pose, const Pose &earlier, std::uint32_t hold) {
  if (pose.target == earlier.target) {
    pose.start = earlier.start;
    pose.ticks = earlier.ticks;
    pose.tick = std::min(earlier.tick + 1u, earlier.ticks);
  } else {
    pose.start = earlier.shown;
    pose.ticks = hold >= 1u && hold <= kLongestGlide ? hold : 1u;
    pose.tick = 1u;
  }
  if (pose.tick < pose.ticks) {
    const float t = static_cast<float>(pose.tick) / static_cast<float>(pose.ticks);
    pose.shown = blendFrames(pose.start, pose.target, t, pose.kind == Kind::Svtx);
  }
}

void PoseBlend::transform(Core &core, Kind kind, std::uint32_t frame, std::uint32_t object, std::optional<float> t) {
  const auto draw = [&core, kind, frame](const Bytes &target, const Bytes &shown) {
    if (shown != target) {
      writeFrame(core, frame, shown);
    }
    // One that stopped is finished by the frame loop's turns, over the game's own pose.
    (void)crash::completeOriginal(core, kind == Kind::Svtx ? frame_facts::kTransformSvtx : frame_facts::kTransformCvtx);
    if (shown != target) {
      // Another object may draw the same frame later.
      writeFrame(core, frame, target);
    }
  };
  const Pose *earlier = poseOf(drawn_, object);
  if (t) {
    // The pose the real pass before this replay showed.
    const Pose *later = poseOf(drawing_, object);
    const Bytes target = readFrame(core, frame, frameBytes(core, frame));
    const bool same = later != nullptr && later->target == target;
    if (!same || earlier == nullptr || !pairs(*earlier, *later)) {
      ++unpaired_[static_cast<std::size_t>(kind)];
      draw(target, same ? later->shown : target);
      return;
    }
    ++blended_[static_cast<std::size_t>(kind)];
    draw(target, blendFrames(earlier->shown, later->shown, *t, kind == Kind::Svtx));
    return;
  }
  Pose pose{.object = object,
            .exec = core.mem_r32(object + frame_facts::object::kExec),
            .kind = kind,
            .mirrored = (core.mem_r32(object + frame_facts::object::kScale) & 0x80000000u) != 0u};
  pose.target = readFrame(core, frame, frameBytes(core, frame));
  pose.start = pose.target;
  pose.shown = pose.target;
  const bool first = recording_ && poseOf(drawing_, object) == nullptr;
  if (first && core.game->mods.fps60 != 0 && earlier != nullptr && pairs(*earlier, pose)) {
    const std::uint32_t wait = core.mem_r32(core.mem_r32(object + frame_facts::object::kStackPointer) - 4u);
    follow(pose, *earlier, wait >> frame_facts::object::kWaitTicksShift);
  }
  draw(pose.target, pose.shown);
  if (first) {
    drawing_.push_back(std::move(pose));
  }
}

void PoseBlend::svtxOverride(Core *core) {
  Session &owner = session(*core);
  owner.drawReplay.poses().transform(*core, Kind::Svtx, core->r[4], core->r[6], owner.drawReplay.frame().replaying());
}

void PoseBlend::cvtxOverride(Core *core) {
  Session &owner = session(*core);
  owner.drawReplay.poses().transform(*core, Kind::Cvtx, core->r[4], core->r[6], owner.drawReplay.frame().replaying());
}

void PoseBlend::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, frame_facts::kTransformSvtx, "Crash 1 SVTX pose blend", svtxOverride);
  psx::cpu::installNativeOverride(core, frame_facts::kTransformCvtx, "Crash 1 CVTX pose blend", cvtxOverride);
}

} // namespace crash1
