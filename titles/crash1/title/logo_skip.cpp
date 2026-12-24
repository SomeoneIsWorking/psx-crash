#include "crash1/title/logo_skip.h"

#include "core.h"
#include "crash1/title/title_screen.h"

#include <lucent/log.h>

#include <array>
#include <utility>

namespace crash1 {
namespace {

using namespace title;

// Each logo and the screen its object stores on Start (GamOC data[224], data[221], data[223]).
constexpr std::array<std::pair<std::uint32_t, std::uint32_t>, 3> kNextScreen{{
    {kSonyPresents, kUniversal},
    {kUniversal, kNaughtyDog},
    {kNaughtyDog, kMainMenu},
}};

} // namespace

void LogoSkip::frameStart(Core &core) {
  if ((core.mem_r32(kPadPressed) & (kStartButton | kCrossButton)) == 0u) {
    return;
  }
  for (const auto &[logo, next] : kNextScreen) {
    if (settledOn(core, logo)) {
      core.mem_w32(kScreenRequest, next);
      lucent::info("crash1-start", "a press leaves screen {} for {}", logo, next);
      return;
    }
  }
}

} // namespace crash1
