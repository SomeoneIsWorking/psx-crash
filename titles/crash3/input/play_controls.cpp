#include "crash3/input/play_controls.h"

#include "core.h"
#include "crash3/entry/executable_symbols.h"
#include "crash3/entry/facts.h"
#include "game.h"
#include "host_input.h"
#include "input/prompt_icons.h"
#include "runtime/title_facts.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace crash3 {
namespace {

using namespace psx::input;

// The program of the player's states on each machine, and the bazooka's sight (crash3-decomp docs/notes/controls.md).
constexpr std::uint32_t kMotorcycle = 0x7492AA4Du; // WilkC
constexpr std::uint32_t kJetSki = 0x7492A6CDu;     // WildC
constexpr std::uint32_t kPlane = 0x7492A9CDu;      // WiljC
constexpr std::uint32_t kFruit = 0x52DBC94Du;      // FruiC
constexpr std::uint32_t kSightState = 18u;
constexpr std::uint32_t kOnFoot = 0x7492AACDu; // WillC
constexpr std::uint32_t kHead = 0x567146CDu;   // HeadC, a talking head
constexpr std::uint32_t kReward = 0x4AC392CDu; // BosBC, whose state 2 waits for Triangle
constexpr std::uint32_t kRewardWaits = 2u;
// What WillC tests before R2 and L2: the powers in GOOL global 160, and for the bazooka a level past the bosses'.
constexpr std::uint32_t kPowers = exe::g_GoolGlobals + 160u * 4u;
constexpr std::uint32_t kSpeedShoes = 0x10u;
constexpr std::uint32_t kBazooka = 0x8u;
constexpr std::uint32_t kLevel = exe::g_GoolGlobals; // global 0, the scene in 24.8
constexpr std::uint32_t kLastBossLevel = 0x700u;
// The sight's place, more to the left and more upwards, each inside plus or minus its limit (field-12, 13, 8 and 9).
constexpr std::uint32_t kSightAt = 0x170u;
constexpr std::uint32_t kSightLimit = 0x160u;
// The mouse counts from the middle of the sight's range to its edge.
constexpr double kMouseReach = 450.0;

// The entry whose code the object's states run; the object's own class is ObjectFields::exec, WillC's on a machine too.
constexpr std::uint32_t kStateCode = 0x14u;
constexpr std::uint32_t kEntryId = 0x4u;
constexpr std::uint32_t kLive = 1u;

bool inRam(std::uint32_t address) {
  return (address >> 21) == (0x80000000u >> 21) && (address & 3u) == 0u;
}

// The entry an object's word at `field` names, 0 for none.
std::uint32_t entryOf(Core &core, std::uint32_t object, std::uint32_t field) {
  if (!inRam(object)) {
    return 0u;
  }
  const std::uint32_t exec = core.mem_r32(object + field);
  return inRam(exec) ? core.mem_r32(exec + kEntryId) : 0u;
}

// A live object whose states are `program`'s, and in `state` when one is given.
std::optional<std::uint32_t>
liveObject(Core &core, std::uint32_t program, std::optional<std::uint32_t> state = std::nullopt) {
  const crash::TrackFacts &tracks = facts().replay->tracks;
  const std::uint32_t pool = core.mem_r32(tracks.objectPool);
  if (!inRam(pool)) {
    return std::nullopt;
  }
  for (std::uint32_t slot = 0; slot < tracks.objectCount; ++slot) {
    const std::uint32_t object = pool + slot * tracks.objectStride;
    if (core.mem_r32(object) == kLive && (!state || core.mem_r32(object + facts().hud.state) == *state) &&
        entryOf(core, object, facts().hud.exec) == program) {
      return object;
    }
  }
  return std::nullopt;
}

std::uint32_t playerProgram(Core &core) {
  return entryOf(core, core.mem_r32(facts().lifeScript.player), kStateCode);
}

void moveSight(Core &core, std::uint32_t sight, MouseMotion motion) {
  const auto axis = [&](std::uint32_t offset, double counts) {
    const auto limit =
        std::abs(static_cast<double>(static_cast<std::int32_t>(core.mem_r32(sight + kSightLimit + offset))));
    const auto at = static_cast<double>(static_cast<std::int32_t>(core.mem_r32(sight + kSightAt + offset)));
    const double moved = std::clamp(at - counts * limit / kMouseReach, -limit, limit);
    core.mem_w32(sight + kSightAt + offset, static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(moved))));
  };
  if (motion.x != 0.0) {
    axis(0u, motion.x);
  }
  if (motion.y != 0.0) {
    axis(4u, motion.y);
  }
}

// The buttons held, active high.
class Held {
public:
  explicit Held(std::uint16_t mask) : held_(static_cast<std::uint16_t>(~mask)) {}
  [[nodiscard]] bool has(std::uint16_t button) const {
    return (held_ & button) != 0;
  }
  void press(std::uint16_t button, bool down) {
    held_ = static_cast<std::uint16_t>(down ? held_ | button : held_ & ~button);
  }
  [[nodiscard]] std::uint16_t mask() const {
    return static_cast<std::uint16_t>(~held_);
  }

private:
  std::uint16_t held_;
};

bool onKeyboard(Core &core) {
  return core.game->hostInput.glyphs().family() == PadFamily::Keyboard;
}

void replace(std::string &text, std::string_view from, std::string_view to) {
  if (const std::size_t at = text.find(from); at != std::string::npos) {
    text.replace(at, from.size(), to);
  }
}

} // namespace

void playControls(Core &core) {
  Pad &pad = core.game->pad;
  Held held(pad.buttons);
  if (held.has(kButtonL2)) {
    if (const std::optional<std::uint32_t> sight = liveObject(core, kFruit, kSightState)) {
      moveSight(core, *sight, pad.mouseLook());
      // The game fires on Circle only. Speed shoes do nothing while he stands and aims, so the trigger that runs fires.
      held.press(kButtonCircle, held.has(kButtonCircle | kButtonSquare | kButtonR2));
      held.press(kButtonSquare | kButtonR2, false);
    }
  } else if (onKeyboard(core)) {
    const std::uint32_t player = playerProgram(core);
    if (player == kMotorcycle || player == kJetSki) {
      held.press(kButtonCross, held.has(kButtonCross | kButtonUp));
    }
    if (player == kMotorcycle) {
      held.press(kButtonSquare, held.has(kButtonSquare | kButtonDown));
    } else if (player == kPlane) {
      const bool fire = held.has(kButtonSquare);
      const bool roll = held.has(kButtonCircle);
      held.press(kButtonCircle, fire);
      held.press(kButtonSquare, roll);
    }
  }
  pad.buttons = held.mask();
}

Powers powersNow(Core &core) {
  if (playerProgram(core) != kOnFoot) {
    return {};
  }
  const std::uint32_t held = core.mem_r32(kPowers);
  return {.speedShoes = (held & kSpeedShoes) != 0u,
          .bazooka = (held & kBazooka) != 0u && core.mem_r32(kLevel) > kLastBossLevel};
}

bool triangleGoesOn(Core &core) {
  return liveObject(core, kHead) || liveObject(core, kReward, kRewardWaits);
}

void nameButtons(Core &core, std::string &text) {
  if (text.find("BUTTON") == std::string::npos) {
    return;
  }
  if (text.find("L2 BUTTON") != std::string::npos) {
    replace(text, "L2 BUTTON", crash::controlName(core, kButtonL2));
  }
  if (text.find("R2 BUTTON") != std::string::npos) {
    replace(text, "R2 BUTTON", crash::controlName(core, kButtonR2));
  }
  if (onKeyboard(core)) {
    replace(text, "AIM WITH DIRECTIONAL BUTTONS", "AIM WITH THE MOUSE");
    // Fire is the spin button here (playControls): its picture in place of Circle's.
    replace(text, "~*~sx400~~c1 BUTTON TO FIRE", "~;~sx400~~c1 BUTTON TO FIRE");
  }
}

} // namespace crash3
