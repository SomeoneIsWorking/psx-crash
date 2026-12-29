#include "gool/box_counter.h"

#include "core.h"
#include "front_end/title_objects.h"
#include "native_dispatch.h"
#include "options/game_options.h"
#include "runtime/guest_calls.h"
#include "runtime/guest_stack_buffer.h"
#include "runtime/runtime.h"

#include <cstdint>
#include <lucent/log.h>
#include <string>

namespace crash {
namespace {

constexpr std::uint32_t kSubtype = 0xB4u;
constexpr std::uint32_t kOneShift = 8u; // GOOL's 24.8
// A text animation: its strings, one a frame, follow a head with the font.
constexpr std::uint32_t kTextHeadBytes = 0xCu;
constexpr std::uint32_t kLentText = 8u;

// The font a text is drawn with: its glyphs from the space on, each with its advance, among the entry's animations.
constexpr std::uint32_t kDisplayMode = 0x108u;
constexpr std::uint32_t kTextFont = 8u;
constexpr std::uint32_t kGlyphBytes = 0x14u;
constexpr std::uint32_t kGlyphBias = 0x278u;
constexpr std::uint32_t kGlyphAdvance = 0x10u;

bool isBoxDigits(Core &core, const BoxCounterFacts &facts, std::uint32_t object) {
  const std::uint32_t entry = core.mem_r32(object + kObjectEntry);
  const std::uint32_t counter = core.mem_r32(object + kObjectSpawner);
  return core.mem_r32(entry + kEntryEid) == facts.dispC && core.mem_r16(object + kSubtype) == facts.digitsSubtype &&
         counter != 0u && core.mem_r32(core.mem_r32(counter + kObjectEntry) + kEntryEid) == facts.dispC &&
         core.mem_r16(counter + kSubtype) == facts.boxesSubtype;
}

// "/<total>" at half size and a little lower, as in Crash 3. Here a size holds for one letter, and the place moves on
// by the whole letter's width.
std::string smallTotal(Core &core, std::uint32_t object, std::uint32_t animation, std::uint32_t total) {
  const std::uint32_t mode = core.mem_r32(object + kDisplayMode) >> 8u;
  const std::uint32_t offset = mode != 0u ? mode : core.mem_r32(animation + kTextFont);
  const std::uint32_t font = entryItem(core, core.mem_r32(object + kObjectEntry), kAnimsItem) + offset * 4u;
  std::string text = "~y-200~";
  std::int32_t back = 0;
  for (const char letter : lucent::format("/{}", total)) {
    if (back != 0) {
      text += lucent::format("~x-{}~", back);
    }
    text += lucent::format("~sx200~~sy200~{}", letter);
    const std::uint32_t glyph = font + static_cast<std::uint8_t>(letter) * kGlyphBytes - kGlyphBias;
    back = static_cast<std::int16_t>(core.mem_r16(glyph + kGlyphAdvance)) / 2;
  }
  return text;
}

} // namespace

void BoxCounter::registerOverrides(Core &core, const BoxCounterFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.drawText, "crash::BoxCounter::drawText", drawText);
}

void BoxCounter::drawText(Core *host) {
  Core &core = *host;
  const BoxCounterFacts &facts = *titleFacts(core).boxCounter;
  const std::uint32_t total = core.mem_r32(facts.total) >> kOneShift;
  if (!GameOptions::boxTotal() || total == 0u || !isBoxDigits(core, facts, core.r[4])) {
    (void)completeOriginal(core, facts.drawText);
    return;
  }
  const std::string text = "%d" + smallTotal(core, core.r[4], core.r[5], total);
  // The buffer starts where the fifth argument goes, the text after it.
  const std::uint32_t side = core.mem_r32(core.r[29] + 16u);
  GuestStackBuffer lent(core, kLentText + kTextHeadBytes + static_cast<std::uint32_t>(text.size()) + 1u);
  const std::uint32_t animation = lent.address() + kLentText;
  core.mem_w32(lent.address(), side);
  for (std::uint32_t i = 0; i < kTextHeadBytes; i += 4u) {
    core.mem_w32(animation + i, core.mem_r32(core.r[5] + i));
  }
  for (std::uint32_t i = 0; i <= text.size(); ++i) {
    core.mem_w8(animation + kTextHeadBytes + i, static_cast<std::uint8_t>(text.c_str()[i]));
  }
  core.r[5] = animation;
  core.r[6] = 0u;
  (void)completeOriginal(core, facts.drawText);
}

} // namespace crash
