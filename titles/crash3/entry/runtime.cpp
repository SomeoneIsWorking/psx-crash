#include "crash3/entry/runtime.h"

#include "crash3/entry/facts.h"
#include "crash3/render/scene_margins.h"
#include "crash3/render/water_grid.h"
#include "crash3/render/world_renderer.h"
#include "crash3_menu_skin.h"
#include "game.h"

namespace crash3 {

Runtime::Runtime() : crash::Runtime(crash3::facts()) {}

void Runtime::registerOverrides(Game &game) {
  crash::Runtime::registerOverrides(game);
  WorldRenderer::registerOverrides(game.core);
  WaterGrid::registerOverrides(game.core);
  SceneMargins::registerOverrides(game.core);
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &crash3_menu::skin;
}

} // namespace crash3
