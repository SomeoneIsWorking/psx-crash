#include "crash3/entry/runtime.h"

#include "crash3/entry/facts.h"
#include "crash3/input/controls.h"
#include "crash3/input/play_controls.h"
#include "crash3/panel/title_art.h"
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

std::optional<psx::present::ArtScene> Runtime::panelArt(psx::cd::Disc &disc) const {
  return titleArt(disc);
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &crash3_menu::skin;
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return crash3::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return crash3::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return crash3::touchButtonsShown(core);
}

psx::input::PadPacket Runtime::padAnswer(Core &core, const psx::input::PadPacket & /*packet*/) {
  playControls(core);
  return core.game->pad.packet(core.game->pad.buttons, core.game->pad.sticks);
}

} // namespace crash3
