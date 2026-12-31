#pragma once

#include "crash1/frame/draw_replay.h"
#include "crash1/hud/box_hud.h"
#include "crash1/render/block_pool.h"
#include "crash1/save/game_save.h"
#include "crash1/save/save_screens.h"
#include "crash1/title/menu_continue.h"
#include "crash1/title/options_row.h"
#include "runtime/session.h"

namespace crash1 {

// The shared Crash session plus Crash 1's block pool, box counter, draw replay, save, save screens, title menu and its OPTIONS.
class Session final : public crash::Session {
public:
  using crash::Session::Session;

  BlockPool blockPool;
  BoxHud boxHud;
  DrawReplay drawReplay;
  GameSave gameSave;
  MenuContinue menuContinue;
  OptionsRow optionsRow;
  SaveScreens saveScreens;

  void frontEndFrame(Core &core) override;
  void stateRestored() override;
  // Every screen of the title level but the island map belongs to the menu, the logos or the saves.
  [[nodiscard]] bool resumesHere(Core &core) const override;
  std::string armAutosave() override {
    return gameSave.armAutosave();
  }
};

// The Crash 1 session of the Game `core` belongs to; aborts on another title's session.
Session &session(Core &core);

} // namespace crash1
