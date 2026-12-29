#pragma once

#include "runtime/runtime.h"

namespace crash3 {

// Crash 3: the shared Crash runtime over its facts, its draw replay and title front end included.
class Runtime final : public crash::Runtime {
public:
  Runtime();

  void registerOverrides(Game &game) override;
  // The title screen as a still, for the panel until its scene is there.
  std::optional<psx::present::ArtScene> panelArt(psx::cd::Disc &disc) const override;
  // Measured in a 1920x1080 present.
  std::optional<psx::game::PanelScene> panelScene() const override {
    return psx::game::PanelScene{.litWidth = 1.0, .litHeight = 1076.0 / 1080.0, .settleMs = 12500};
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  // The mouse aims the fruit bazooka.
  bool mouseLook() const override {
    return true;
  }
  psx::input::PadPacket padAnswer(Core &core, const psx::input::PadPacket &packet) override;
  bool interpolates() const override {
    return true;
  }
};

} // namespace crash3
