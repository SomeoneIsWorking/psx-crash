#include "runtime/runtime.h"

#include "boot/callback_boot.h"
#include "boot/gpu_watchdog.h"
#include "boot/libcd_init.h"
#include "cd_stock_read_completion.h"
#include "core.h"
#include "frame/frame_driver.h"
#include "frame_pacer.h"
#include "front_end/game_save.h"
#include "front_end/options_row.h"
#include "front_end/title_objects.h"
#include "game.h"
#include "guest_code_module.h"
#include "host_input.h"
#include "native_dispatch.h"
#include "options/game_options.h"
#include "runtime/session.h"

#include <cstdlib>
#include <lucent/log.h>

namespace crash {
namespace {

// A pad frame down in every four, so each press is a fresh edge.
constexpr std::uint32_t kPressEvery = 4;

} // namespace

const TitleFacts &titleFacts(const Core &core) {
  const auto *const runtime = dynamic_cast<const Runtime *>(&core.runtime);
  if (runtime == nullptr) {
    lucent::error("crash-runtime", "a Crash native owner ran on a core with no Crash title runtime");
    std::abort();
  }
  return runtime->facts();
}

Runtime::Runtime(const TitleFacts &facts)
    : facts_(facts), libcd_(facts.stockLibcd, {}, 0),
      vsync_({.entry = facts.vsync.begin, .queryCounter = facts.vsyncQueryCounter}) {
  if (facts.padBuffers) {
    pad_.emplace(*facts.padBuffers);
  }
}

void Runtime::startProgram(Core &core) {
  psx::game::Crt0Boot{facts_.crt0}.run(core);
  // Retail C main does these before CoreLoop; dispatching C main itself would re-enter the guest loop
  // and run shutdown behind the host.
  psx::cpu::dispatchGuestToReturn(
      core, facts_.staticConstructors, psx::cpu::ExecutionBudget::currentTurn(core), "static constructors");
  core.mem_w32(facts_.useCdAddress, 1u);
  psx::cpu::dispatchGuestToReturn(core, facts_.init, psx::cpu::ExecutionBudget::currentTurn(core), "Init");
}

void Runtime::registerOverrides(Game &game) {
  vsync_.bind(game);
  libcd_.bind(game);
  libcd_init::registerOverride(game.core, facts_.libcdInit);
  callback_boot::registerOverride(game.core, facts_.callbackBoot);
  if (facts_.gpuWatchdog) {
    gpu_watchdog::registerOverrides(game.core, *facts_.gpuWatchdog);
  }
  FrameDriver::installOverrides(game, facts_.frame);
  if (facts_.replay) {
    DrawReplay::registerOverrides(game.core, *facts_.replay);
  }
  if (facts_.hudQueue) {
    HudQueue::registerOverrides(game.core, *facts_.hudQueue);
  }
  if (facts_.boxCounter) {
    BoxCounter::registerOverrides(game.core, *facts_.boxCounter);
  }
  if (facts_.prompts) {
    PromptIcons::registerOverrides(game.core, *facts_.prompts);
  }
  if (facts_.poses) {
    MorphReader::registerOverrides(game.core, facts_.poses->reader);
  }
  if (facts_.cameraCuts) {
    CameraCuts::registerOverrides(game.core, *facts_.cameraCuts);
  }
  if (facts_.entranceSkip) {
    EntranceSkip::registerOverrides(game.core, *facts_.entranceSkip);
  }
  if (facts_.earlyFruit) {
    EarlyFruit::registerOverrides(game.core, *facts_.earlyFruit);
  }
  if (facts_.effectVoices) {
    EffectVoices::registerOverrides(game.core, *facts_.effectVoices);
  }
  if (facts_.frontEnd) {
    GameSave::registerOverrides(game, *facts_.frontEnd);
    TitleObjects::registerOverrides(game, *facts_.frontEnd);
    OptionsRow::registerOverrides(game, *facts_.frontEnd);
  }
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  return GameOptions::settings(facts_.options);
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &core) const {
  PromptIcons *const icons = session(core).promptIcons();
  return icons != nullptr ? icons->fonts(core) : std::span<const psx::present::OutlineFont>();
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return session(core).promptIcons();
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(facts_, game);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(
      game, session(game.core).frameCut, facts_.frame, facts_.vsync.begin, FrameDriver::executeHostTurn);
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  if (pad_) {
    pad_->deliver(core, delivery);
  }
}

void Runtime::stockCdReadLanded(Core &core, const psx::cd::StockReadLanding &landing) {
  if (facts_.codeModuleArena.empty()) {
    return;
  }
  psx::code_module::publishStockReadLanding(core, landing, facts_.codeModuleArena);
}

std::optional<double> Runtime::presentDeadline(Core &core, psx::frame::FieldCadence cadence) {
  return core.game->framePacer.presentedFieldsDeadline(core, cadence);
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  Session &owner = session(core);
  return owner.hasDrawReplay() ? &owner.drawReplay().frame() : nullptr;
}

psx::state::NativeStatePort *Runtime::nativeState(Core &core) const {
  return &session(core).frameState;
}

bool Runtime::sealedFrameIsCut(Core &core) const {
  return session(core).frameCut.isCut();
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &aspectPolicy_;
}

std::uint16_t Runtime::panelSceneButtons(Core &core, std::uint32_t padFrame) const {
  return !panelSceneShowing(core) && padFrame % kPressEvery == 0u ? psx::input::kButtonStart : 0u;
}

bool Runtime::quickSaveReady(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().betweenIterations(core) && session(core).resumesHere(core);
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  using psx::input::EscapeStep;
  if (!facts_.frontEnd || !facts_.replay || core.mem_r32(facts_.frame.sceneIdAddress) == facts_.frontEnd->titleScene) {
    return {};
  }
  return core.mem_r32(facts_.replay->paused) != 0u ? EscapeStep::back(psx::input::kButtonStart)
                                                   : EscapeStep::pause(psx::input::kButtonStart);
}

bool Runtime::skippable(Core &core) const {
  const bool logo = facts_.frontEnd.has_value() && session(core).frontEnd().logoUp &&
                    core.mem_r32(facts_.frame.sceneIdAddress) == facts_.frontEnd->titleScene;
  return logo || FilmSkip::button(core, facts_.films, facts_.frame).has_value();
}

std::uint16_t Runtime::skipButton(Core &core) const {
  return FilmSkip::button(core, facts_.films, facts_.frame).value_or(psx::input::kButtonStart);
}

bool Runtime::quickLoadReady(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().betweenIterations(core);
}

bool Runtime::panelSceneShowing(Core &core) const {
  return facts_.frontEnd.has_value() && session(core).frontEnd().menuUp;
}

} // namespace crash
