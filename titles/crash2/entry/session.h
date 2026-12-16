#pragma once

#include "crash2/save/game_save.h"
#include "crash2/title/menu_continue.h"
#include "runtime/session.h"

namespace crash2 {

// The shared Crash session plus Crash 2's save and title menu.
class Session final : public crash::Session {
public:
  using crash::Session::Session;

  GameSave gameSave;
  MenuContinue menuContinue;

  void frontEndFrame(Core &core) override {
    gameSave.frameStart(core);
  }
  std::string armAutosave() override {
    return gameSave.armAutosave();
  }
};

// The Crash 2 session of the Game `core` belongs to; aborts on another title's session.
Session &session(Core &core);

} // namespace crash2
