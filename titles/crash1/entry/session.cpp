#include "crash1/entry/session.h"

#include "crash1/title/logo_skip.h"
#include "crash1/title/title_screen.h"

#include <cstdlib>
#include <lucent/log.h>

namespace crash1 {

void Session::frontEndFrame(Core &core) {
  LogoSkip::frameStart(core);
  menuContinue.frameStart(core);
  optionsRow.frameStart(core);
  gameSave.frameStart(core);
  saveScreens.frameStart(core);
  boxHud.frameStart(core);
}

void Session::stateRestored() {
  crash::Session::stateRestored();
  gameSave = {};
  menuContinue = {};
  optionsRow = {};
  saveScreens = {};
}

bool Session::resumesHere(Core &core) const {
  const std::optional<std::uint32_t> screen = title::loadedScreen(core);
  return !screen || title::settledOn(core, title::kIslandMap);
}

Session &session(Core &core) {
  auto *const owned = dynamic_cast<Session *>(&crash::session(core));
  if (owned == nullptr) {
    lucent::error("crash1-runtime", "a Crash 1 owner ran on another title's session");
    std::abort();
  }
  return *owned;
}

} // namespace crash1
