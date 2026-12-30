#pragma once

#include "frame/camera_cuts.h"
#include "frame/entrance_skip.h"
#include "frame/frame_cut.h"
#include "frame/frame_state.h"
#include "front_end/film_skip.h"
#include "front_end/front_end.h"
#include "game_runtime.h"
#include "gool/early_fruit.h"
#include "gool/hud_placement.h"
#include "gool/spare_life.h"
#include "input/prompt_icons.h"
#include "options/game_options.h"
#include "render/hud_queue.h"
#include "replay/draw_replay.h"
#include "replay/object_walk.h"
#include "replay/pose_blend.h"

#include <memory>
#include <optional>
#include <string>

class Core;
class Game;

namespace crash {

struct TitleFacts;

// What one Core of a Crash title owns outside guest RAM, created with its Game.
class Session : public psx::game::TitleSessionState {
public:
  Session(const TitleFacts &facts, Game &game);

  FrameCut frameCut;
  FrameState frameState;
  SpareLife spareLife;
  GameOptions gameOptions;
  HudPlacement hudPlacement;

  // The title's front end at a frame start, before the guest turn: its Start skips, title menu and autosave.
  virtual void frontEndFrame(Core &core);
  // At the same point: the press that leaves a cutscene.
  void filmFrame(Core &core);
  // A machine state replaced guest RAM: what the owners remember of the screen before it is dropped.
  virtual void stateRestored();
  // Whether the screen up now resumes from a state: no on the title's, whose owners hold changes of their objects.
  [[nodiscard]] virtual bool resumesHere(Core &core) const;
  // The debug autosave through the title's own save routine; the reply answers the client.
  virtual std::string armAutosave();

  // The title scene and save owners; aborts for a title without FrontEndFacts.
  [[nodiscard]] FrontEnd &frontEnd();

  // The shared draw replay; aborts for a title without its facts.
  [[nodiscard]] DrawReplay &drawReplay();
  [[nodiscard]] bool hasDrawReplay() const {
    return drawReplay_ != nullptr;
  }
  // The poses at the object queue; none draws each object's queued pose.
  [[nodiscard]] QueuePoses *queuePoses() {
    return poses_.get();
  }
  // The HUD's share of the object queue; none for a title that draws its objects another way.
  [[nodiscard]] HudQueue *hudQueue() {
    return hudQueue_.get();
  }
  // The buttons in the title's texts; none for a title whose texts have none.
  [[nodiscard]] PromptIcons *promptIcons() {
    return promptIcons_.get();
  }
  // The morph reader the poses weigh; aborts for a title without pose facts.
  [[nodiscard]] MorphReader &morphReader();
  // The camera cut declarations; aborts for a title without their facts.
  [[nodiscard]] CameraCuts &cameraCuts();
  // The boss entrances' skip; aborts for a title without its facts.
  [[nodiscard]] EntranceSkip &entranceSkip();
  [[nodiscard]] EarlyFruit &earlyFruit();

private:
  const TitleFacts &facts_;
  std::unique_ptr<DrawReplay> drawReplay_;
  std::unique_ptr<PoseBlend> poses_;
  std::unique_ptr<HudQueue> hudQueue_;
  std::unique_ptr<PromptIcons> promptIcons_;
  std::optional<CameraCuts> cameraCuts_;
  std::optional<EntranceSkip> entranceSkip_;
  std::optional<EarlyFruit> earlyFruit_;
  std::unique_ptr<FrontEnd> frontEnd_;
  FilmSkip filmSkip_;
};

// The session of the Game `core` belongs to; aborts when it has none.
Session &session(Core &core);

} // namespace crash
