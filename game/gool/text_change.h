#pragma once

#include "gool/word_patch.h"

#include <cstdint>
#include <span>
#include <string_view>

class Core;

namespace crash {

// One string of a resident GOOL text animation replaced. The drawer finds a string by walking the zero-ended ones
// before it (Gool_TextObjectTransform), so it is named by its index.
struct TextChange {
  std::uint32_t index;
  std::string_view original;
  std::string_view changed;
};

// Replaces the strings of the text animation whose first string is at `strings`, by ascending index, in the bytes
// the strings from the first change to the last hold: a longer string takes its bytes from shorter ones, whose
// spare bytes become spaces at their end, which the drawer drops. Returns what the strings held before: `Original`
// (they are changed now), `Patched` (they already were), or `Other`, another table, left alone. The changes may not
// need more bytes than they replace.
PatchState changeText(Core &core, std::uint32_t strings, std::span<const TextChange> changes);

} // namespace crash
