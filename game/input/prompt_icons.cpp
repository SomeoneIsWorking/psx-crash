#include "input/prompt_icons.h"

#include "core.h"
#include "game.h"
#include "host_input.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/session.h"

#include <algorithm>
#include <cctype>
#include <tuple>

namespace crash {
namespace {

using namespace psx::input;

// The string and glyph calls' seventh argument.
constexpr std::uint32_t kSeventhArgument = 0x18u;
// A font's header before its first glyph.
constexpr std::uint32_t kFontHeader = 0x8u;
// Gfx_DrawText formats into 200 bytes (Crash 3).
constexpr std::size_t kStringBytes = 200u;
constexpr std::uint32_t kRam = 0x1FFFFFu;
// A POLY_GT4's four texture words; the first also has the CLUT, the second the texture page.
constexpr std::array<std::uint32_t, 4> kTexels{0xCu, 0x18u, 0x24u, 0x30u};
constexpr std::uint32_t kTexPage = 0x1Au;
// An icon not drawn for this many frames is forgotten: its texture page may hold something else by then.
constexpr std::uint32_t kForgetAfter = 8;

} // namespace

std::string controlName(Core &core, std::uint16_t button) {
  HostInput &input = core.game->hostInput;
  std::string name;
  if (input.glyphs().family() == PadFamily::Keyboard) {
    name = KeyMap::describe({.keys = {input.keys().keyFor(button)}});
  } else {
    name = input.glyphs().padName(input.keys().padFor(button));
  }
  std::string text;
  for (const char letter : name) {
    if (letter == ' ' || std::isalnum(static_cast<unsigned char>(letter)) != 0) {
      text += static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    }
  }
  return text.empty() ? "THE CHOSEN KEY" : text;
}

std::uint32_t PromptIcons::cursor(Core &core) const {
  return core.mem_r32(core.mem_r32(facts_.buildBuffer) + facts_.packetCursor);
}

void PromptIcons::drawString(Core &core) {
  font_ = core.r[psx::cpu::kA3];
  if (facts_.nameButtons != nullptr) {
    const std::uint32_t at = core.r[psx::cpu::kA1];
    std::string text;
    while (text.size() < kStringBytes) {
      const char letter = static_cast<char>(core.mem_r8(at + static_cast<std::uint32_t>(text.size())));
      if (letter == '\0') {
        break;
      }
      text += letter;
    }
    std::string named = text;
    facts_.nameButtons(core, named);
    if (named != text && named.size() < kStringBytes) {
      for (std::size_t i = 0; i <= named.size(); ++i) {
        core.mem_w8(at + static_cast<std::uint32_t>(i), static_cast<std::uint8_t>(named.c_str()[i]));
      }
    }
  }
  (void)completeOriginal(core, facts_.drawString);
}

void PromptIcons::drawGlyph(Core &core) {
  const std::uint32_t record = core.r[psx::cpu::kA1] - font_ - kFontHeader;
  const bool shaded = core.mem_r32(core.r[psx::cpu::kSp] + kSeventhArgument) != 0u;
  const std::uint32_t packet = cursor(core);
  if (!completeOriginal(core, facts_.drawGlyph)) {
    return;
  }
  icons_.erase(packet & kRam);
  if (cursor(core) == packet || (facts_.unshadedOnly && shaded)) {
    return;
  }
  const auto glyph = std::ranges::find_if(facts_.buttons, [&](const PromptFacts::ButtonGlyph &button) {
    return record == static_cast<std::uint32_t>(button.character - ' ') * facts_.glyphBytes;
  });
  if (glyph == facts_.buttons.end()) {
    return;
  }
  std::uint8_t left = 0xFFu;
  std::uint8_t right = 0;
  std::uint8_t top = 0xFFu;
  std::uint8_t bottom = 0;
  for (const std::uint32_t texel : kTexels) {
    const std::uint8_t u = core.mem_r8(packet + texel);
    const std::uint8_t v = core.mem_r8(packet + texel + 1u);
    left = std::min(left, u);
    right = std::max(right, u);
    top = std::min(top, v);
    bottom = std::max(bottom, v);
  }
  // The corners name the last texel, or the one past it.
  const auto span = [](int first, int last) {
    return static_cast<std::uint16_t>((last - first + 1) & ~1);
  };
  icons_[packet & kRam] = {.button = glyph->button,
                           .page = core.mem_r16(packet + kTexPage),
                           .u = left,
                           .v = top,
                           .width = span(left, right),
                           .height = span(top, bottom),
                           .seal = seal_};
}

std::span<const psx::present::OutlineFont> PromptIcons::fonts(Core & /*core*/) {
  ++seal_;
  std::erase_if(icons_, [this](const auto &entry) {
    return seal_ - entry.second.seal > kForgetAfter;
  });
  fonts_.clear();
  for (std::vector<psx::present::OutlineGlyph> &glyphs : glyphs_) {
    glyphs.clear();
  }
  // In one order whatever the packets' addresses, so the same pictures make the same fonts.
  std::vector<Icon> icons;
  for (const auto &[packet, icon] : icons_) {
    icons.push_back(icon);
  }
  std::ranges::sort(icons, {}, [](const Icon &icon) {
    return std::tuple(icon.page, icon.v, icon.u);
  });
  for (const Icon &icon : icons) {
    psx::gpu::TexPage page = psx::gpu::decodeTexPage(icon.page);
    page.blend = 0;
    const auto at = std::ranges::find_if(fonts_, [&page](const psx::present::OutlineFont &font) {
      return font.page.x == page.x && font.page.y == page.y;
    });
    const auto font = static_cast<std::size_t>(at - fonts_.begin());
    if (font == glyphs_.size()) {
      continue;
    }
    if (at == fonts_.end()) {
      fonts_.push_back({.page = page, .textFace = "FiraSans-Regular.ttf", .symbolFace = "FiraSans-Regular.ttf"});
    }
    if (std::ranges::none_of(glyphs_[font], [&icon](const psx::present::OutlineGlyph &glyph) {
          return glyph.u == icon.u && glyph.v == icon.v;
        })) {
      glyphs_[font].push_back({.u = icon.u,
                               .v = icon.v,
                               .width = icon.width,
                               .height = icon.height,
                               .face = psx::present::OutlineFace::Prompt,
                               .button = icon.button,
                               .padArt = true});
    }
  }
  for (std::size_t font = 0; font < fonts_.size(); ++font) {
    fonts_[font].glyphs = glyphs_[font];
  }
  return fonts_;
}

std::optional<std::uint8_t> PromptIcons::glyphFont(std::uint32_t packet) const {
  const auto icon = icons_.find(packet & kRam);
  if (icon == icons_.end()) {
    return std::nullopt;
  }
  const psx::gpu::TexPage page = psx::gpu::decodeTexPage(icon->second.page);
  const auto at = std::ranges::find_if(fonts_, [&page](const psx::present::OutlineFont &font) {
    return font.page.x == page.x && font.page.y == page.y;
  });
  return at == fonts_.end() ? std::nullopt : std::optional(static_cast<std::uint8_t>(at - fonts_.begin()));
}

void PromptIcons::drawStringOverride(Core *core) {
  session(*core).promptIcons()->drawString(*core);
}

void PromptIcons::drawGlyphOverride(Core *core) {
  session(*core).promptIcons()->drawGlyph(*core);
}

void PromptIcons::registerOverrides(Core &core, const PromptFacts &facts) {
  psx::cpu::installNativeOverride(core, facts.drawString, "Crash text", drawStringOverride);
  psx::cpu::installNativeOverride(core, facts.drawGlyph, "Crash text glyph", drawGlyphOverride);
}

} // namespace crash
