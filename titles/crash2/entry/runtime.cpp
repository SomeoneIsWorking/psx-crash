#include "crash2/entry/runtime.h"

#include "crash2/entry/facts.h"
#include "crash2/entry/session.h"
#include "crash2/render/world_renderer.h"
#include "crash2/save/game_save.h"
#include "crash2/title/title_objects.h"
#include "game.h"

namespace crash2 {

Runtime::Runtime() : crash::Runtime(crash2::facts()) {}

void Runtime::registerOverrides(Game &game) {
  crash::Runtime::registerOverrides(game);
  WorldRenderer::registerOverrides(game.core);
  GameSave::registerOverrides(game);
  title::TitleObjects::registerOverrides(game);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(facts(), game);
}

} // namespace crash2
