#pragma once

#include "debug/debug_menu.h"
#include "game_runtime.h"
#include "guest_widescreen_projection.h"
#include "runtime/title_facts.h"
#include "stock_libcd.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"

#include <memory>
#include <optional>
#include <span>

namespace crash {

// What every Crash title shares at the framework seam: crt0 and C main's boot steps, the native boot
// services, the frame turn and the debug menu. A title supplies its measured facts and derives.
// Every title presents on Record; the canvas carries the widescreen margins.
class Runtime : public psx::game::GameRuntime {
public:
  // The three games scan 216 lines, 12 below the television's first.
  psx::present::VisibleLines visibleLines() const override {
    return {.top = 12, .count = 216};
  }
  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  bool analogPad() const override {
    return facts_.analogPad;
  }
  void stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) override;
  bool sealedFrameIsCut(Core &core) const override;
  // The frame driver's clock, carried by a machine save state.
  psx::state::NativeStatePort *nativeState(Core &core) const override;
  // The shared draw replay's frame; null for a title without its facts.
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  // The frame driver delivers each field at the guest's wait; a present only plans its deadline.
  std::optional<double> presentDeadline(Core &core, psx::frame::FieldCadence cadence) override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  // Start on each logo.
  std::uint16_t panelSceneButtons(Core &core, std::uint32_t padFrame) const override;
  // The title menu with nothing chosen.
  bool panelSceneShowing(Core &core) const override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  // The buttons in the title's texts, drawn as the player's own keys and buttons.
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  bool autosaves() const override {
    return true;
  }
  bool quickSaves() const override {
    return true;
  }
  bool quickSaveReady(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  std::uint16_t skipButton(Core &core) const override;
  // From the title too: a load drops what its owners remember.
  bool quickLoadReady(Core &core) const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

  const TitleFacts &facts() const {
    return facts_;
  }

protected:
  explicit Runtime(const TitleFacts &facts);

private:
  const TitleFacts &facts_;
  psx::cd::StockLibcd libcd_;
  psx::hle::StockVSync vsync_;
  std::optional<psx::input::StockPadBuffers> pad_;
  psx::present::GuestWidescreenProjection aspectPolicy_;
  DebugMenu debugMenu_;
};

// The facts of the title running on `core`; a core with no Crash runtime stops the run.
const TitleFacts &titleFacts(const Core &core);

} // namespace crash
