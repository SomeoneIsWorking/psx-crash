#pragma once

#include <cstdint>
#include <span>

class Core;

namespace crash {

// One word of a resident GOOL executable item (its code, data or anims) replaced while a title-owned change of
// that executable's behaviour is in force; offsets are bytes from the item's start.
struct WordPatch {
  std::uint32_t offset;
  std::uint32_t original;
  std::uint32_t patched;
};

enum class PatchState : std::uint8_t { Original, Patched, Other };

// Whether the item at `base` holds every original word, every patched word, or neither (another executable, or the
// page reused).
PatchState patchState(Core &core, std::uint32_t base, std::span<const WordPatch> words);
// Writes the patched (or the original) words; the caller has checked `patchState`.
void writePatch(Core &core, std::uint32_t base, std::span<const WordPatch> words, bool patched);

} // namespace crash
