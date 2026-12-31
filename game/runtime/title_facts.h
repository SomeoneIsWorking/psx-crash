#pragma once

#include "audio/effect_voices.h"
#include "boot/callback_boot.h"
#include "boot/gpu_watchdog.h"
#include "boot/libcd_init.h"
#include "crt0_boot.h"
#include "debug/camera_flight.h"
#include "frame/camera_cuts.h"
#include "frame/entrance_skip.h"
#include "frame/frame_program.h"
#include "front_end/film_skip.h"
#include "front_end/front_end_facts.h"
#include "gool/box_counter.h"
#include "gool/early_fruit.h"
#include "gool/hud_facts.h"
#include "gool/spare_life.h"
#include "guest_address_range.h"
#include "input/prompt_icons.h"
#include "options/game_options.h"
#include "render/hud_queue.h"
#include "replay/pose_blend.h"
#include "replay/replay_facts.h"
#include "runtime/guest_function_range.h"
#include "stock_libcd.h"
#include "stock_pad_buffers.h"

#include <cstdint>
#include <optional>

namespace crash {

// Everything the shared boot and frame owners need from one title's executable, from
// its decomp's symbol map and the decompilation each title's facts file cites.
struct TitleFacts {
  psx::game::Crt0Image crt0;
  // The retail C main's three steps before CoreLoop: static constructors, the CD flag, Init.
  std::uint32_t staticConstructors;
  std::uint32_t useCdAddress;
  std::uint32_t init;
  libcd_init::Program libcdInit;
  psx::cd::StockLibcd::Entries stockLibcd;
  callback_boot::Program callbackBoot;
  // Empty: the title's own watchdog body runs as guest code (Crash 3's differs from Crash 1 and 2).
  std::optional<gpu_watchdog::Program> gpuWatchdog;
  FrameProgram frame;
  LifeScript lifeScript;
  GameOptionFacts options;
  // libetc VSync and the field counter it returns for a negative argument.
  GuestFunctionRange vsync;
  std::uint32_t vsyncQueryCounter;
  // Physical range the title streams code modules into through stock CdRead; empty when it loads none.
  GuestAddressRange codeModuleArena;
  // libpad InitPAD receive buffers; empty when the title reads the pad another way.
  std::optional<psx::input::StockPadBuffers::Layout> padBuffers;
  // The title's pad routine reads the DualShock analog packet (GameRuntime::analogPad).
  bool analogPad = false;
  // The shared draw replay's facts; empty for a title with a replay of its own (Crash 1).
  std::optional<ReplayFacts> replay;
  // The HUD's objects, and how the shared object queue draws them (empty for a title with a draw of its own, Crash 1).
  HudFacts hud;
  std::optional<HudQueueFacts> hudQueue;
  // The box counter that can show the level's total; empty for a title that shows it itself (Crash 3) or has none.
  std::optional<BoxCounterFacts> boxCounter = std::nullopt;
  // The vertex-animated poses the replay blends through the morph reader; empty for a title without them.
  std::optional<PoseFacts> poses;
  // The camera cuts the title declares (CameraCuts).
  std::optional<CameraCutFacts> cameraCuts;
  // The button that skips a boss's entrance (EntranceSkip, Crash 2 and 3).
  std::optional<EntranceSkipFacts> entranceSkip = std::nullopt;
  // The debug camera along the level's paths (CameraFlight, Crash 2).
  std::optional<CameraFlightFacts> cameraFlight = std::nullopt;
  // The fruit queued ahead for the wide picture (EarlyFruit, Crash 2).
  std::optional<EarlyFruitFacts> earlyFruit = std::nullopt;
  // The sound effects' voices (EffectVoices, Crash 2 and 3).
  std::optional<EffectVoiceFacts> effectVoices = std::nullopt;
  // The title scene's Start skips, CONTINUE and the hub autosave (Crash 2 and 3); empty for a title with its own.
  std::optional<FrontEndFacts> frontEnd;
  // The cutscenes and the button that leaves each.
  FilmFacts films;
  // The buttons the title's texts show or name; empty for a title whose texts have none (Crash 2).
  std::optional<PromptFacts> prompts = std::nullopt;
};

// Compile-time check each title's facts file asserts: ranges are non-empty, the VSync seams sit inside GpuUpdate and a
// loading swap's inside its own body.
constexpr bool isCoherent(const TitleFacts &facts) {
  const FrameProgram &frame = facts.frame;
  return facts.libcdInit.initialize.valid() && facts.callbackBoot.initialize.valid() &&
         (!facts.gpuWatchdog || (facts.gpuWatchdog->start.valid() && facts.gpuWatchdog->check.valid())) &&
         facts.vsync.valid() && facts.vsyncQueryCounter != 0 && frame.coreLoop.valid() && frame.iteration.valid() &&
         facts.lifeScript.player != 0 && facts.options.mono != 0 && facts.options.effectsVolume != 0 &&
         facts.options.musicVolume != 0 && facts.options.fullVolume != 0 && frame.transition.valid() &&
         frame.gpuUpdate.valid() && frame.coreLoop.contains(frame.iteration.begin) &&
         frame.gpuUpdate.contains(frame.firstVSync) && frame.gpuUpdate.contains(frame.afterFirstVSync) &&
         frame.gpuUpdate.contains(frame.secondVSync) && frame.gpuUpdate.contains(frame.afterVSync) &&
         (!frame.limiter || frame.limiter->skipAfterFields != 0) &&
         (!frame.loadingSwap ||
          (frame.loadingSwap->body.valid() && frame.loadingSwap->body.contains(frame.loadingSwap->afterVSync) &&
           !frame.gpuUpdate.contains(frame.loadingSwap->body.begin))) &&
         (!frame.loaderPoll || (frame.limiter && frame.loaderPoll->service != 0 &&
                                frame.loaderPoll->afterService != 0 && frame.loaderPoll->loadingFrames != 0));
}

} // namespace crash
