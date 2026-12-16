#include "crash2/title/logo_skip.h"

#include "core.h"
#include "crash2/title/title_objects.h"
#include "gool/word_patch.h"

#include <lucent/log.h>

#include <array>
#include <cstdlib>

namespace crash2 {
namespace {

using crash::PatchState;
using crash::WordPatch;

// (lte data[N] (sub state-stamp stamp)) before each screen's pad test -> (lte 0 ...): code word index * 4.
constexpr std::array<WordPatch, 3> kHolds{{
    {0x1A6u * 4, 0x0C02CE1Fu, 0x0C800E1Fu}, // Universal, data[44]
    {0x1ECu * 4, 0x0C01CE1Fu, 0x0C800E1Fu}, // Naughty Dog, data[28]
    {0x276u * 4, 0x0C053E1Fu, 0x0C800E1Fu}, // flyby, data[83]
}};

} // namespace

void LogoSkip::titleSpawned(Core &core, std::uint32_t entry) {
  const std::uint32_t code = title::entryItem(core, entry, title::kCodeItem);
  switch (patchState(core, code, kHolds)) {
  case PatchState::Patched:
    return;
  case PatchState::Original:
    writePatch(core, code, kHolds, true);
    lucent::info("crash2-start", "Start leaves the boot logos and the flyby at once");
    return;
  case PatchState::Other:
    lucent::error("crash2-start", "the TitOC entry at 0x{:08X} does not hold the logo holds", entry);
    std::abort();
  }
}

} // namespace crash2
