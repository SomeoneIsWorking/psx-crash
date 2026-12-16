#include "crash1/title/title_screen.h"

#include "core.h"

namespace crash1::title {

std::optional<std::uint32_t> loadedScreen(Core &core) {
  const std::uint32_t state = core.mem_r32(kStatePointer);
  if (core.mem_r32(kLevelMode) != kTitleLevel || state == 0u) {
    return std::nullopt;
  }
  return core.mem_r32(state + kLoadedScreen);
}

bool settledOn(Core &core, std::uint32_t screen) {
  const std::optional<std::uint32_t> loaded = loadedScreen(core);
  return loaded == screen && core.mem_r32(core.mem_r32(kStatePointer) + kRequestedScreen) == screen &&
         core.mem_r32(kScreenRequest) == screen;
}

} // namespace crash1::title
