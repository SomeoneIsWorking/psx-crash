#pragma once

#include "runtime/runtime.h"

#include <memory>

namespace crash1 {

// Crash 1: the shared Crash runtime over its facts, plus its block pool, BIOS pad word and draw replay.
class Runtime final : public crash::Runtime {
public:
  Runtime();

  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  void reportRun(Core &core) const override;
  // The title screen as a still, for the panel until its scene is there.
  std::optional<psx::present::ArtScene> panelArt(psx::cd::Disc &disc) const override;
  // Measured in a 1920x1080 present.
  std::optional<psx::game::PanelScene> panelScene() const override {
    return psx::game::PanelScene{.litWidth = 1596.0 / 1920.0, .litHeight = 1076.0 / 1080.0, .settleMs = 8000};
  }
  bool panelSceneShowing(Core &core) const override;
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  bool interpolates() const override {
    return true;
  }
};

} // namespace crash1
