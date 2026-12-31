#include "crash1/entry/runtime.h"

#include "crash1/entry/facts.h"
#include "crash1/entry/session.h"
#include "crash1/frame/frame_driver.h"
#include "crash1/hud/box_hud.h"
#include "crash1/input/controls.h"
#include "crash1/input/stick_walk.h"
#include "crash1/panel/title_art.h"
#include "crash1/render/object_cull.h"
#include "crash1/render/screen_sprites.h"
#include "crash1/render/world_margins.h"
#include "crash1/save/game_save.h"
#include "crash1/title/menu_continue.h"
#include "crash1/title/spare_column.h"
#include "crash1/title/title_screen.h"
#include "crash1_menu_skin.h"
#include "game.h"

namespace crash1 {

Runtime::Runtime() : crash::Runtime(crash1::facts()) {}

void Runtime::registerOverrides(Game &game) {
  crash::Runtime::registerOverrides(game);
  BlockPool::registerOverride(game.core);
  ObjectCull::registerOverride(game.core);
  WorldMargins::registerOverride(game.core);
  ScreenSprites::registerOverride(game.core);
  SpareColumn::registerOverride(game.core);
  StickWalk::registerOverride(game.core);
  DrawReplay::registerOverrides(game.core);
  BoxHud::registerOverrides(game.core);
  GameSave::registerOverrides(game);
  MenuContinue::registerOverrides(game);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(facts(), game);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(
      game, crash::session(game.core).frameCut, facts().frame, facts().vsync.begin, FrameDriver::executeHostTurn);
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  return &session(core).drawReplay.frame();
}

bool Runtime::panelSceneShowing(Core &core) const {
  return title::settledOn(core, title::kMainMenu);
}

void Runtime::reportRun(Core &core) const {
  session(core).drawReplay.poses().report();
  session(core).drawReplay.screen().report();
}

std::optional<psx::present::ArtScene> Runtime::panelArt(psx::cd::Disc &disc) const {
  return titleArt(disc);
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &crash1_menu::skin;
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return crash1::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return crash1::touchLayout();
}

std::uint32_t Runtime::touchButtonsShown(Core &core) const {
  return crash1::touchButtonsShown(core);
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  return crash1::escapeStep(core);
}

bool Runtime::skippable(Core &core) const {
  return crash1::skippable(core) || crash::Runtime::skippable(core);
}

} // namespace crash1
