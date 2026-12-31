#include "crash1/hud/box_hud.h"

#include "core.h"
#include "crash1/entry/executable_symbols.h"
#include "crash1/entry/session.h"
#include "crash1/frame/frame_facts.h"
#include "crash1/render/draw_context.h"
#include "game.h"
#include "gte_registers.h"
#include "native_dispatch.h"
#include "options/game_options.h"
#include "runtime/guest_calls.h"
#include "runtime/guest_stack_buffer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <lucent/log.h>
#include <string>
#include <string_view>

namespace crash1 {
namespace {

namespace object = frame_facts::object;

constexpr std::string_view kOwner = "crash1::BoxHud";
constexpr std::uint32_t kDrawText = exe::Gool_TextObjectTransform; // (object, animation, frame, ordering table, centre)

// DispC and its subtypes: the lives' counter and the digits a counter spawns.
constexpr std::uint32_t kDispC = 4u;
constexpr std::uint32_t kDispCEid = 0x4E938CCDu;
constexpr std::uint32_t kLives = 0u;
constexpr std::uint32_t kDigits = 10u;
constexpr std::uint32_t kEntryEid = 4u;
constexpr std::uint32_t kAnimsItem = 0x24u;
constexpr std::uint32_t kLiveObject = 1u;

// GOOL's globals: 0 is the level's id, 62 counts the broken boxes.
constexpr std::uint32_t kGlobals = exe::g_game_substate - 17u * 4u;
constexpr std::uint32_t kLevel = kGlobals;
constexpr std::uint32_t kBroken = kGlobals + 62u * 4u;
constexpr unsigned kOneShift = 8u; // GOOL's 24.8

// An object's registers, as its script numbers them.
constexpr std::uint32_t reg(std::uint32_t index) {
  return 0x60u + index * 4u;
}
constexpr std::uint32_t field(std::uint32_t index) {
  return reg(0x40u + index);
}
constexpr std::uint32_t kSpeedX = reg(0x11u); // the digits': how far right of their counter they stand
constexpr std::uint32_t kNow = reg(0x27u);
constexpr std::uint32_t kShownSince = reg(0x28u);
constexpr std::uint32_t kFrameShown = field(9u);
constexpr std::uint32_t kCounts = field(10u); // the player's register the counter shows and compares with its own
constexpr std::uint32_t kCallIn = field(11u);
constexpr std::uint32_t kSeen = field(12u); // the script leaves this one alone: the broken boxes last seen
// "player", the same in every object: the script's own comparison never calls the counter in.
constexpr std::uint32_t kPlayerRegister = 5u << kOneShift;
constexpr std::uint32_t kCallInNoLife = 2u; // 1 would hand out a life

// The crate: the first animation of the boxes' own script, one frame of a lit model 400 units wide.
constexpr std::uint32_t kBoxesEid = 0x4AC42E4Du;
constexpr std::int32_t kCounterX = -54 * 256;
constexpr std::int32_t kDigitsX = 32 * 256;
constexpr std::uint32_t kCrateScale = 0x130u;
constexpr std::uint32_t kPlaceY = 6u; // CR6, the screen line the model's origin stands on
constexpr std::uint32_t kCrateDrop =
    12u; // the model's middle is 256 units over its origin: that many lines at its scale
constexpr std::uint32_t kDigitScale = 0x180u;
constexpr std::uint32_t kTilt = 0x100u;
constexpr std::uint32_t kTurn = 0x40u;
constexpr std::uint32_t kAngles = 0xFFFu;

constexpr double kOne = 4096.0;
// Where the crate's light comes from on the screen (right, down, away), and its share against the light from
// everywhere.
constexpr std::array<double, 3> kLightFrom{-0.45, -0.6, -0.66};
constexpr std::uint32_t kLightShare = 0x0B00u;
constexpr std::uint32_t kEverywhere = 0x0600u;

// The letters, in the text's own units: a letter's cell, its advance, and the total's letters at half its size.
constexpr std::int32_t kCell = 400;
constexpr std::int32_t kSmallCell = 200;
constexpr std::int32_t kSmallAdvance = 165;
constexpr std::int32_t kSlashSpace = 110;
constexpr std::uint32_t kFontOffset = 8u;
constexpr std::uint32_t kDisplayMode = reg(0x32u);
constexpr std::uint32_t kGlyphs = 8u;
constexpr std::uint32_t kGlyphBytes = 12u;

struct ScreenPoint {
  std::int32_t x;
  std::int32_t y;
};

bool isDispC(Core &core, std::uint32_t object, std::uint32_t subtype) {
  return core.mem_r32(core.mem_r32(object + object::kExec) + kEntryEid) == kDispCEid &&
         core.mem_r32(object + object::kSubtype) == subtype;
}

bool isGuestObject(std::uint32_t address) {
  return address >> 28u == 0x8u;
}

bool isCounter(Core &core, std::uint32_t object) {
  return isDispC(core, object, kLives) && object != core.mem_r32(exe::g_hud_life_obj) &&
         object != core.mem_r32(exe::g_hud_fruit_obj);
}

std::uint32_t findCounter(Core &core) {
  const std::uint32_t pool = core.mem_r32(frame_facts::kObjectPool);
  for (std::uint32_t i = 0; i < frame_facts::kObjectCount && isGuestObject(pool); ++i) {
    const std::uint32_t object = pool + i * frame_facts::kObjectStride;
    if (core.mem_r32(object) == kLiveObject && isCounter(core, object)) {
      return object;
    }
  }
  return 0;
}

// The registers of a call of the port's own go back as an interrupt would put them.
template <typename... Args> std::uint32_t call(Core &core, std::uint32_t entry, Args... arguments) {
  const R3000 interrupted = static_cast<const R3000 &>(core);
  const std::uint32_t result = crash::completeGuestCall(core, kOwner, entry, arguments...).value_or(0u);
  static_cast<R3000 &>(core) = interrupted;
  return result;
}

void store(Core &core, std::uint32_t address, std::uint32_t value) {
  if (core.mem_r32(address) != value) {
    core.mem_w32(address, value);
  }
}

// A HUD object's matrix is flat: a point's place needs no divide.
ScreenPoint onScreen(Core &core, std::int32_t x, std::int32_t y) {
  psx::cpu::Gte &gte = core.gte();
  const auto low = [&gte](std::uint32_t reg) {
    return static_cast<std::int16_t>(gte.readControl(reg));
  };
  const auto word = [&gte](std::uint32_t reg) {
    return static_cast<std::int32_t>(gte.readControl(reg));
  };
  return {.x = (word(24) >> 16) + word(5) + ((low(0) * x) >> 12),
          .y = (word(25) >> 16) + word(6) + ((low(2) * y) >> 12)};
}

// A four-cornered piece of the slash between the counts, in the letters' colours from top to bottom.
void drawPiece(Core &core,
               std::uint32_t slot,
               std::array<ScreenPoint, 4> corners,
               std::uint32_t topColour,
               std::uint32_t bottomColour) {
  constexpr std::uint32_t kShadedQuad = 0x38000000u;
  constexpr std::uint32_t kWords = 8u;
  const DrawContext context(core);
  const std::uint32_t packet = context.tail();
  if (packet + (kWords + 1u) * 4u > context.end()) {
    return;
  }
  core.mem_w32(packet, kWords << 24u | (core.mem_r32(slot) & 0xFFFFFFu));
  for (std::uint32_t i = 0; i < 4u; ++i) {
    core.mem_w32(packet + 4u + i * 8u, (i == 0u ? kShadedQuad : 0u) | (i < 2u ? topColour : bottomColour));
    core.mem_w32(packet + 8u + i * 8u,
                 (static_cast<std::uint32_t>(corners[i].x) & 0xFFFFu) | static_cast<std::uint32_t>(corners[i].y)
                                                                            << 16u);
  }
  core.mem_w32(slot, packet & 0xFFFFFFu);
  core.mem_w32(context.tailWord(), packet + (kWords + 1u) * 4u);
}

// The letters of DispC have no slash.
void drawSlash(Core &core, std::uint32_t table, std::int32_t left) {
  const auto screenDistance = static_cast<std::int32_t>(core.mem_r32(exe::g_view_proj));
  const std::int32_t entry = 0x800 - screenDistance / 2 - ((3 * screenDistance) >> 5);
  const std::uint32_t slot = table + static_cast<std::uint32_t>(std::clamp(entry, 0, 0x7FF)) * 4u;
  const auto piece = [&core, left](std::int32_t grow) {
    constexpr std::int32_t kTop = -50;
    constexpr std::int32_t kBottom = -385;
    return std::array<ScreenPoint, 4>{onScreen(core, left + 75 - grow, kTop + grow),
                                      onScreen(core, left + 115 + grow, kTop + grow),
                                      onScreen(core, left - 5 - grow, kBottom - grow),
                                      onScreen(core, left + 35 + grow, kBottom - grow)};
  };
  // Of two in one slot the later is drawn first: the dark edge goes under.
  drawPiece(core, slot, piece(0), 0x30E0FFu, 0x0070F0u);
  drawPiece(core, slot, piece(18), 0u, 0u);
}

} // namespace

void BoxHud::registerOverrides(Core &core) {
  psx::cpu::installNativeOverride(core, kDrawText, "crash1::BoxHud::drawText", drawText);
}

void BoxHud::frameStart(Core &core) {
  const std::uint32_t lives = core.mem_r32(exe::g_hud_life_obj);
  const bool hud = isGuestObject(lives) && core.mem_r32(lives) == kLiveObject;
  total_ =
      crash::GameOptions::boxCounter() && hud ? totals_.of(core.game->disc, core.mem_r32(kLevel) >> kOneShift) : 0u;
  const std::uint32_t counter = findCounter(core);
  if (total_ == 0u) {
    if (counter != 0u) {
      call(core, exe::Gool_ObjectTerminate, counter, 0u);
    }
    return;
  }
  if (counter == 0u) {
    const crash::GuestStackBuffer arguments(core, 8u);
    core.mem_w32(arguments.address(), 0u);
    core.mem_w32(arguments.address() + 4u, 0u);
    call(core, exe::GOOL_CreateObject, exe::g_handles, kDispC, kLives, 0u);
    return;
  }
  // Its first state is the lives' and places it out of sight.
  if (core.mem_r32(counter + object::kState) != 0u) {
    dress(core, counter);
  }
}

void BoxHud::dress(Core &core, std::uint32_t counter) const {
  const std::uint32_t broken = core.mem_r32(kBroken);
  if (core.mem_r32(counter + kCounts) != kPlayerRegister) {
    store(core, counter + kCounts, kPlayerRegister);
    store(core, counter + kSeen, broken);
  }
  const crash::GuestStackBuffer id(core, 4u);
  core.mem_w32(id.address(), kBoxesEid);
  const std::uint32_t boxes = call(core, exe::Ns_Lookup, id.address());
  if (isGuestObject(boxes) && core.mem_r32(boxes + kEntryEid) == kBoxesEid) {
    store(core, counter + object::kAnimSeq, core.mem_r32(boxes + kAnimsItem));
  }
  store(core, counter + kFrameShown, 0u);
  store(core, counter + object::kTrans, static_cast<std::uint32_t>(kCounterX));
  for (std::uint32_t axis = 0; axis < 3u; ++axis) {
    store(core, counter + object::kScale + axis * 4u, kCrateScale);
  }
  store(core, counter + object::kRot, kTilt);
  store(core, counter + object::kRot + 4u, (core.mem_r32(counter + object::kRot + 4u) + kTurn) & kAngles);
  if (core.mem_r32(counter + kSeen) != broken) {
    store(core, counter + kSeen, broken);
    store(core, counter + kCallIn, kCallInNoLife);
    store(core, counter + kShownSince, core.mem_r32(counter + kNow));
  }
  const std::uint32_t digits = core.mem_r32(counter + reg(3u));
  if (isGuestObject(digits) && isDispC(core, digits, kDigits)) {
    store(core, digits + kSpeedX, static_cast<std::uint32_t>(kDigitsX));
    for (std::uint32_t axis = 0; axis < 3u; ++axis) {
      store(core, digits + object::kScale + axis * 4u, kDigitScale);
    }
  }
}

bool BoxHud::placeModel(Core &core, std::uint32_t counter) {
  if ((core.mem_r32(counter + object::kStatusB) & object::kOnScreen) == 0u || !isCounter(core, counter)) {
    return false;
  }
  {
    const crash::GuestStackBuffer arguments(core, 16u);
    core.mem_w32(arguments.address(), exe::g_m_wgeo_view);
    core.mem_w32(arguments.address() + 4u, core.mem_r32(exe::g_view_proj));
    core.mem_w32(arguments.address() + 8u, 0u);
    core.mem_w32(arguments.address() + 12u, 0u);
    call(core, exe::Gte_RCalcSpriteRotMatrix, counter + object::kTrans, exe::g_cam_eye_x, 1u, 0u);
  }
  // The rows of the matrix are the screen's axes in the model, its last one flat: the light turns the other way.
  psx::cpu::Gte &gte = core.gte();
  const auto part = [&gte](std::uint32_t reg, unsigned shift) {
    return static_cast<double>(static_cast<std::int16_t>(gte.readControl(reg) >> shift));
  };
  gte.writeControl(kPlaceY, gte.readControl(kPlaceY) + kCrateDrop);
  std::array<double, 3> right{part(0, 0), part(0, 16), part(1, 0)};
  std::array<double, 3> down{part(1, 16), part(2, 0), part(2, 16)};
  for (std::array<double, 3> *axis : {&right, &down}) {
    const double length = std::hypot((*axis)[0], (*axis)[1], (*axis)[2]);
    for (double &value : *axis) {
      value /= std::max(length, 1.0);
    }
  }
  const std::array<double, 3> away{right[1] * down[2] - right[2] * down[1],
                                   right[2] * down[0] - right[0] * down[2],
                                   right[0] * down[1] - right[1] * down[0]};
  std::array<std::uint32_t, 3> from{};
  for (std::size_t i = 0; i < from.size(); ++i) {
    const double value = kLightFrom[0] * right[i] + kLightFrom[1] * down[i] + kLightFrom[2] * away[i];
    from[i] = static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(value * kOne))) & 0xFFFFu;
  }
  // One light, white, and the light from everywhere (CR8 to CR20).
  const std::array<std::uint32_t, 13> light{from[0] | from[1] << 16u,
                                            from[2],
                                            0u,
                                            0u,
                                            0u,
                                            kEverywhere,
                                            kEverywhere,
                                            kEverywhere,
                                            kLightShare,
                                            kLightShare << 16u,
                                            0u,
                                            kLightShare,
                                            0u};
  for (std::uint32_t i = 0; i < light.size(); ++i) {
    gte.writeControl(8u + i, light[i]);
  }
  return true;
}

void BoxHud::drawText(Core *host) {
  Core &core = *host;
  const std::uint32_t digits = core.r[4];
  const std::uint32_t counter = core.mem_r32(digits + object::kCreator);
  if (session(core).boxHud.total_ == 0u || !isDispC(core, digits, kDigits) || !isGuestObject(counter) ||
      !isCounter(core, counter)) {
    (void)crash::completeOriginal(core, kDrawText);
    return;
  }
  session(core).boxHud.drawCount(core);
}

// The broken boxes in the counter's own letters, by the game's text; then a slash and the total, small, by its letters.
void BoxHud::drawCount(Core &core) {
  const std::uint32_t digits = core.r[4];
  const std::uint32_t animation = core.r[5];
  const std::uint32_t table = core.r[7];
  const std::string broken = lucent::format("{}", core.mem_r32(kBroken) >> kOneShift);
  {
    constexpr std::uint32_t kHeadBytes = 0xCu;
    constexpr std::uint32_t kText = 8u; // after the fifth argument
    const std::uint32_t side = core.mem_r32(core.r[29] + 16u);
    const crash::GuestStackBuffer lent(core, 32u);
    const std::uint32_t text = lent.address() + kText;
    core.mem_w32(lent.address(), side);
    for (std::uint32_t i = 0; i < kHeadBytes; i += 4u) {
      core.mem_w32(text + i, core.mem_r32(animation + i));
    }
    for (std::uint32_t i = 0; i <= broken.size(); ++i) {
      core.mem_w8(text + kHeadBytes + i, static_cast<std::uint8_t>(broken.c_str()[i]));
    }
    core.r[5] = text;
    core.r[6] = 0u;
    if (!crash::completeOriginal(core, kDrawText)) {
      return;
    }
  }
  const std::uint32_t mode = core.mem_r32(digits + kDisplayMode) >> kOneShift;
  const std::uint32_t offset = mode != 0u ? mode : core.mem_r32(animation + kFontOffset);
  const std::uint32_t font = core.mem_r32(core.mem_r32(digits + object::kExec) + kAnimsItem) + offset * 4u;
  const std::uint32_t texture = call(core, exe::Ns_Lookup, font + kEntryEid);
  std::int32_t left = static_cast<std::int32_t>(broken.size()) * kCell;
  drawSlash(core, table, left);
  left += kSlashSpace;
  for (const char letter : lucent::format("{}", total_)) {
    const crash::GuestStackBuffer arguments(core, 40u);
    // Its place: left, bottom, a word unused, right, top.
    const std::uint32_t place = arguments.address() + 16u;
    core.mem_w32(arguments.address(), place);
    core.mem_w32(arguments.address() + 4u, table);
    core.mem_w32(arguments.address() + 8u, 1u);
    core.mem_w32(place, static_cast<std::uint32_t>(left));
    core.mem_w32(place + 4u, static_cast<std::uint32_t>(-kCell));
    core.mem_w32(place + 12u, static_cast<std::uint32_t>(left + kSmallCell));
    core.mem_w32(place + 16u, static_cast<std::uint32_t>(kSmallCell - kCell));
    call(core,
         exe::Gfx_TransformFontChar,
         digits,
         font + kGlyphs + (static_cast<std::uint32_t>(letter) - ' ') * kGlyphBytes,
         0u,
         texture);
    left += kSmallAdvance;
  }
}

} // namespace crash1
