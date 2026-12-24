// prompt_icons.h — the buttons in a game's texts, shown as the key or button the player has set. The text drawers are
// one engine's in all three games: a string call and, under it, a call a character with the glyph's record in the
// font. The packet of a character that is a picture of a button is named for the outline renderer.
#pragma once

#include "outline_text.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

class Core;

namespace crash {

struct PromptFacts {
  // Draws a string: (object, string, x, font, texture, shift, ordering table), a null table to measure it.
  std::uint32_t drawString;
  // Draws a character: (object, glyph, z, texture, box, ordering table, whether the object's shade applies).
  std::uint32_t drawGlyph;
  std::uint32_t glyphBytes; // of one record of the font, the first being the space's
  // The word holding the frame's buffer, and where the buffer keeps its primitive cursor.
  std::uint32_t buildBuffer;
  std::uint32_t packetCursor;
  struct ButtonGlyph {
    char character;
    std::uint16_t button;
  };
  std::span<const ButtonGlyph> buttons;
  // The characters are buttons only where the text turns the object's shade off ("~c0"): they have other uses too.
  bool unshadedOnly;
  // Puts what the player has set into a string that names a button in words; null for a title without one.
  void (*nameButtons)(Core &core, std::string &text) = nullptr;
};

// The control that does `button` on the device in use, in the capitals the games' fonts have: "RIGHT MOUSE", "LT".
std::string controlName(Core &core, std::uint16_t button);

class PromptIcons final : public psx::present::OutlineGlyphs {
public:
  explicit PromptIcons(const PromptFacts &facts) : facts_(facts) {}

  static void registerOverrides(Core &core, const PromptFacts &facts);

  // The pictures drawn lately, one font a texture page. Asked as each frame seals.
  std::span<const psx::present::OutlineFont> fonts(Core &core);
  [[nodiscard]] std::optional<std::uint8_t> glyphFont(std::uint32_t packet) const override;

private:
  // A button's picture as its packet samples it.
  struct Icon {
    std::uint16_t button = 0;
    std::uint16_t page = 0;
    std::uint8_t u = 0;
    std::uint8_t v = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    std::uint32_t seal = 0; // the frame it was drawn in
  };

  static void drawStringOverride(Core *core);
  static void drawGlyphOverride(Core *core);
  void drawString(Core &core);
  void drawGlyph(Core &core);
  [[nodiscard]] std::uint32_t cursor(Core &core) const;

  const PromptFacts &facts_;
  std::uint32_t font_ = 0; // of the string being drawn
  std::uint32_t seal_ = 0;
  std::unordered_map<std::uint32_t, Icon> icons_; // by the packet's place in RAM
  std::vector<psx::present::OutlineFont> fonts_;
  std::array<std::vector<psx::present::OutlineGlyph>, psx::present::kMaxOutlineFonts> glyphs_;
};

} // namespace crash
