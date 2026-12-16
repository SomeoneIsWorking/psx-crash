#include "gool/word_patch.h"

#include "core.h"

namespace crash {

PatchState patchState(Core &core, std::uint32_t base, std::span<const WordPatch> words) {
  bool original = true;
  bool patched = true;
  for (const WordPatch &word : words) {
    const std::uint32_t value = core.mem_r32(base + word.offset);
    original = original && value == word.original;
    patched = patched && value == word.patched;
  }
  return original ? PatchState::Original : (patched ? PatchState::Patched : PatchState::Other);
}

void writePatch(Core &core, std::uint32_t base, std::span<const WordPatch> words, bool patched) {
  for (const WordPatch &word : words) {
    core.mem_w32(base + word.offset, patched ? word.patched : word.original);
  }
}

} // namespace crash
