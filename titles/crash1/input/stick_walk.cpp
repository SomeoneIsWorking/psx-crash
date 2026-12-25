#include "crash1/input/stick_walk.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "game.h"
#include "native_dispatch.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <numbers>
#include <optional>
#include <string_view>

namespace crash1 {
namespace {

using namespace psx::cpu;

constexpr std::string_view kOwner = "Crash 1 stick walk";
constexpr std::uint32_t kEntry = exe::Gool_ObjectPhysics;

// g_move_states: direction, angle, speed, one entry for each set of the pad's four direction bits.
constexpr std::uint32_t kEntryBytes = 12u;
constexpr std::uint32_t kAngle = 4u;
constexpr std::uint32_t kSpeed = 8u;
constexpr std::uint32_t kNoDirection = 8u;

constexpr std::int32_t kTurn = 0x1000;
constexpr std::int32_t kEighth = kTurn / 8;
// The stick must point where the direction bits do: half an eighth, and a little for the rounding between them.
constexpr std::int32_t kAgrees = kEighth / 2 + 0x20;

constexpr double kFullPush = 100.0; // of 127: a worn stick still runs at full speed
constexpr double kStraight = 10.0;  // a push this small across the way it points is not meant

struct Steer {
  std::int32_t angle;
  double push;
};

std::optional<Steer> stick(const Core &core) {
  const psx::input::AnalogSticks &held = core.game->pad.sticks;
  double x = held.leftX - 0x80;
  double y = held.leftY - 0x80;
  x = std::abs(x) < kStraight ? 0.0 : x;
  y = std::abs(y) < kStraight ? 0.0 : y;
  if (x == 0.0 && y == 0.0) {
    return std::nullopt;
  }
  // Down is 0 and right a quarter turn.
  const double turns = std::atan2(x, y) / (2.0 * std::numbers::pi);
  return Steer{static_cast<std::int32_t>(std::lround(turns * kTurn)) & (kTurn - 1),
               std::min(1.0, std::hypot(x, y) / kFullPush)};
}

void walk(Core *core) {
  const std::uint32_t bits = core->mem_r32(exe::g_gool_pad_buttons) >> 12 & 0xFu;
  const std::uint32_t entry = exe::g_move_states + bits * kEntryBytes;
  const std::optional<Steer> steer = stick(*core);
  if (!steer || core->mem_r32(entry) == kNoDirection) {
    callOriginalOrPropagate(*core, kEntry);
    return;
  }
  const std::int32_t angle = static_cast<std::int32_t>(core->mem_r32(entry + kAngle));
  const std::uint32_t speed = core->mem_r32(entry + kSpeed);
  const std::int32_t off = std::abs((steer->angle - angle + kTurn + kTurn / 2) % kTurn - kTurn / 2);
  if (off > kAgrees) {
    callOriginalOrPropagate(*core, kEntry);
    return;
  }
  // The table runs faster on a diagonal than straight; between the two the speed goes over evenly.
  const double straight = core->mem_r32(exe::g_move_states + kEntryBytes + kSpeed);
  const double diagonal = core->mem_r32(exe::g_move_states + 3u * kEntryBytes + kSpeed);
  const std::int32_t past = steer->angle % (2 * kEighth);
  const double slant = static_cast<double>(std::min(past, 2 * kEighth - past)) / kEighth;
  core->mem_w32(entry + kAngle, static_cast<std::uint32_t>(steer->angle));
  core->mem_w32(entry + kSpeed,
                static_cast<std::uint32_t>(std::lround((straight + (diagonal - straight) * slant) * steer->push)));
  callOriginalOrPropagate(*core, kEntry);
  core->mem_w32(entry + kAngle, static_cast<std::uint32_t>(angle));
  core->mem_w32(entry + kSpeed, speed);
}

} // namespace

void StickWalk::registerOverride(Core &core) {
  installNativeOverride(core, kEntry, kOwner, walk);
}

} // namespace crash1
