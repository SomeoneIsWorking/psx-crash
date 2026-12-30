#include "runtime/session.h"

#include "core.h"
#include "game.h"
#include "runtime/title_facts.h"

#include <cstdlib>
#include <lucent/log.h>

namespace crash {

Session::Session(const TitleFacts &facts, Game &game)
    : facts_(facts), frameCut(facts.frame), frameState(game), spareLife(facts.lifeScript), gameOptions(facts.options),
      hudPlacement(facts.hud), drawReplay_(facts.replay ? std::make_unique<DrawReplay>(*facts.replay) : nullptr),
      poses_(facts.poses ? std::make_unique<PoseBlend>(*facts.poses) : nullptr),
      hudQueue_(facts.hudQueue ? std::make_unique<HudQueue>(*facts.hudQueue, hudPlacement) : nullptr),
      promptIcons_(facts.prompts ? std::make_unique<PromptIcons>(*facts.prompts) : nullptr) {
  if (facts.cameraCuts) {
    cameraCuts_.emplace(*facts.cameraCuts);
  }
  if (facts.entranceSkip) {
    entranceSkip_.emplace(*facts.entranceSkip);
  }
  if (facts.earlyFruit) {
    earlyFruit_.emplace(*facts.earlyFruit);
  }
  if (facts.frontEnd) {
    frontEnd_ = std::make_unique<FrontEnd>(*facts.frontEnd);
  }
}

void Session::filmFrame(Core &core) {
  filmSkip_.frameStart(core, facts_.films, facts_.frame);
}

void Session::frontEndFrame(Core &core) {
  if (frontEnd_) {
    frontEnd_->gameSave.frameStart(core);
  }
}

void Session::stateRestored() {
  frameCut.reset();
  spareLife.forget();
  if (frontEnd_) {
    frontEnd_ = std::make_unique<FrontEnd>(*facts_.frontEnd);
  }
}

bool Session::resumesHere(Core &core) const {
  return !facts_.frontEnd || core.mem_r32(facts_.frame.sceneIdAddress) != facts_.frontEnd->titleScene;
}

std::string Session::armAutosave() {
  return frontEnd_ ? frontEnd_->gameSave.armAutosave() : "this title has no autosave yet";
}

FrontEnd &Session::frontEnd() {
  if (!frontEnd_) {
    lucent::error("crash-runtime", "a title scene override ran for a title without its front end facts");
    std::abort();
  }
  return *frontEnd_;
}

CameraCuts &Session::cameraCuts() {
  if (!cameraCuts_) {
    lucent::error("crash-runtime", "a camera cut override ran for a title without camera cut facts");
    std::abort();
  }
  return *cameraCuts_;
}

EntranceSkip &Session::entranceSkip() {
  if (!entranceSkip_) {
    lucent::error("crash-runtime", "an entrance skip override ran for a title without its facts");
    std::abort();
  }
  return *entranceSkip_;
}

EarlyFruit &Session::earlyFruit() {
  if (!earlyFruit_) {
    lucent::error("crash-runtime", "an early fruit override ran for a title without its facts");
    std::abort();
  }
  return *earlyFruit_;
}

MorphReader &Session::morphReader() {
  if (!poses_) {
    lucent::error("crash-runtime", "the morph reader ran for a title without pose facts");
    std::abort();
  }
  return poses_->reader();
}

DrawReplay &Session::drawReplay() {
  if (!drawReplay_) {
    lucent::error("crash-runtime", "the shared draw replay ran for a title without its facts");
    std::abort();
  }
  return *drawReplay_;
}

Session &session(Core &core) {
  if (core.game == nullptr || !core.game->sessionState) {
    lucent::error("crash-runtime", "Session is absent from the Game");
    std::abort();
  }
  return static_cast<Session &>(*core.game->sessionState);
}

} // namespace crash
