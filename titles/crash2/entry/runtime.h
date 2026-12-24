#pragma once

#include "runtime/runtime.h"

namespace crash2 {

// Crash 2: the shared Crash runtime over its facts, its draw replay, poses and title front end included.
class Runtime final : public crash::Runtime {
public:
  Runtime();

  void registerOverrides(Game &game) override;
  // Measured in a 1920x1080 present.
  std::optional<psx::game::PanelScene> panelScene() const override {
    return psx::game::PanelScene{.litWidth = 1698.0 / 1920.0, .litHeight = 969.0 / 1080.0, .settleMs = 3500};
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::uint32_t touchButtonsShown(Core &core) const override;
  bool interpolates() const override {
    return true;
  }
};

} // namespace crash2
