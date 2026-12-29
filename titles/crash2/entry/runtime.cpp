#include "crash2/entry/runtime.h"

#include "crash2/entry/facts.h"
#include "crash2/input/controls.h"
#include "crash2/panel/title_art.h"
#include "crash2/render/world_renderer.h"
#include "crash2_menu_skin.h"
#include "game.h"

namespace crash2 {

Runtime::Runtime() : crash::Runtime(crash2::facts()) {}

void Runtime::registerOverrides(Game &game) {
  crash::Runtime::registerOverrides(game);
  WorldRenderer::registerOverrides(game.core);
}

std::optional<psx::present::ArtScene> Runtime::panelArt(psx::cd::Disc &disc) const {
  return titleArt(disc);
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &crash2_menu::skin;
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return crash2::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return crash2::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return crash2::touchButtonsShown(core);
}

} // namespace crash2
