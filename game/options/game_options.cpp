#include "options/game_options.h"

#include "config_var.h"
#include "core.h"
#include "infinite_lives.h"
#include "runtime/guest_calls.h"

#include <lucent/log.h>

#include <array>
#include <cstddef>
#include <vector>

namespace crash {
namespace {

constexpr std::uint32_t kMono = 0x100u; // GOOL's 1.0, which the options page stores
constexpr std::uint32_t kDirectSteering = 1u;
constexpr long kFullPercent = 100;

psx::config::Var<long> cvMusicVolume("PSXPORT_CRASH_MUSIC_VOLUME", kFullPercent, psx::config::kSaved);
constexpr long kQuieterPercent = 75;
psx::config::Var<long> cvQuieterMusicVolume("PSXPORT_CRASH3_MUSIC_VOLUME", kQuieterPercent, psx::config::kSaved);
psx::config::Var<long> cvEffectsVolume("PSXPORT_CRASH_EFFECTS_VOLUME", kFullPercent, psx::config::kSaved);
psx::config::Var<long> cvMono("PSXPORT_CRASH_MONO", 0, psx::config::kSaved);
psx::config::Var<long> cvDirectSteering("PSXPORT_CRASH2_DIRECT_STEERING", 0, psx::config::kSaved);
psx::config::Var<long> cvBoxTotal("PSXPORT_CRASH2_BOX_TOTAL", 0, psx::config::kSaved);
psx::config::Var<long> cvBoxCounter("PSXPORT_CRASH1_BOX_COUNTER", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{
    cvMusicVolume, cvQuieterMusicVolume, cvEffectsVolume, cvMono, cvDirectSteering, cvBoxTotal, cvBoxCounter};

constexpr psx::config::SteppedRange kPercent{.min = 0, .max = kFullPercent, .step = 5};
constexpr std::array<const char *, 2> kSpeakers{"Stereo", "Mono"};
constexpr std::array<const char *, 2> kSteering{"Flight", "Direct"};
constexpr std::array<const char *, 2> kBoxCounter{"Broken", "Broken / total"};
constexpr std::array<const char *, 2> kOffOn{"Off", "On"};

psx::config::Var<long> &musicVolume(const GameOptionFacts &facts) {
  return facts.quieterMusic ? cvQuieterMusicVolume : cvMusicVolume;
}

// The rows every title has, then those of Crash 1 or Crash 2.
enum class Own : std::uint8_t { None, Crash1, Crash2 };
std::vector<psx::game::TitleIntSetting> rows(psx::config::Var<long> &music, Own own) {
  std::vector<psx::game::TitleIntSetting> list{
      psx::game::infiniteLivesSetting(),
      {.id = "music_volume", .label = "Music", .unit = "%", .var = &music, .range = kPercent},
      {.id = "effects_volume", .label = "Sound effects", .unit = "%", .var = &cvEffectsVolume, .range = kPercent},
      {.id = "speakers",
       .label = "Speakers",
       .unit = "",
       .var = &cvMono,
       .range = {.min = 0, .max = 1, .step = 1},
       .labels = kSpeakers},
  };
  if (own == Own::Crash1) {
    list.push_back({.id = "box_counter",
                    .label = "Box counter",
                    .unit = "",
                    .var = &cvBoxCounter,
                    .range = {.min = 0, .max = 1, .step = 1},
                    .labels = kOffOn});
  }
  if (own == Own::Crash2) {
    list.push_back({.id = "jetpack_steering",
                    .label = "Jetpack steering",
                    .unit = "",
                    .var = &cvDirectSteering,
                    .range = {.min = 0, .max = 1, .step = 1},
                    .labels = kSteering});
    list.push_back({.id = "box_counter",
                    .label = "Box counter",
                    .unit = "",
                    .var = &cvBoxTotal,
                    .range = {.min = 0, .max = 1, .step = 1},
                    .labels = kBoxCounter});
  }
  return list;
}

// Writes the word when it differs and says so; whether it did.
bool follow(Core &core, const char *name, std::uint32_t address, std::uint32_t wanted) {
  const std::uint32_t held = core.mem_r32(address);
  if (held == wanted) {
    return false;
  }
  core.mem_w32(address, wanted);
  lucent::info("crash-options", "{} 0x{:X} -> 0x{:X}", name, held, wanted);
  return true;
}

} // namespace

std::span<const psx::game::TitleIntSetting> GameOptions::settings(const GameOptionFacts &facts) {
  static const std::vector<psx::game::TitleIntSetting> crash1 = rows(cvMusicVolume, Own::Crash1);
  static const std::vector<psx::game::TitleIntSetting> crash2 = rows(cvMusicVolume, Own::Crash2);
  static const std::vector<psx::game::TitleIntSetting> crash3 = rows(cvQuieterMusicVolume, Own::None);
  return facts.noBoxCounter ? crash1 : facts.quieterMusic ? crash3 : crash2;
}

bool GameOptions::boxTotal() {
  return cvBoxTotal.get() != 0;
}

bool GameOptions::boxCounter() {
  return cvBoxCounter.get() != 0;
}

std::uint32_t GameOptions::volumeWord(long percent) const {
  return static_cast<std::uint32_t>(kPercent.clamp(percent)) * facts_.fullVolume / kFullPercent;
}

bool GameOptions::musicQuieted(Core &core) const {
  const std::uint32_t wanted = volumeWord(musicVolume(facts_).get());
  return facts_.pauseAllowed && core.mem_r32(*facts_.pauseAllowed) == 0u && settledMusic_ == wanted &&
         core.mem_r32(facts_.musicVolume) < wanted;
}

void GameOptions::followVolume(
    Core &core, const char *name, std::uint32_t word, long percent, std::uint32_t applier) const {
  const std::uint32_t volume = volumeWord(percent);
  if (!follow(core, name, word, volume) || applier == 0u) {
    return;
  }
  // Between the guest's turns, so its registers are kept as an interrupt would keep them.
  const R3000 interrupted = static_cast<const R3000 &>(core);
  (void)completeGuestCall(core, "crash::GameOptions::followVolume", applier, (volume * 0x3FFFu) >> 8);
  static_cast<R3000 &>(core) = interrupted;
}

void GameOptions::frameStart(Core &core) {
  follow(core, "mono", facts_.mono, cvMono.get() != 0 ? kMono : 0u);
  followVolume(core,
               "effects volume",
               facts_.effectsVolume,
               cvEffectsVolume.get(),
               facts_.appliers ? facts_.appliers->effects : 0u);
  if (!musicQuieted(core)) {
    if (core.mem_r32(facts_.musicVolume) == volumeWord(musicVolume(facts_).get())) {
      settledMusic_ = core.mem_r32(facts_.musicVolume);
    }
    followVolume(core,
                 "music volume",
                 facts_.musicVolume,
                 musicVolume(facts_).get(),
                 facts_.appliers ? facts_.appliers->music : 0u);
  }
  if (facts_.padOptions) {
    const std::uint32_t others = core.mem_r32(*facts_.padOptions) & ~kDirectSteering;
    follow(core, "pad options", *facts_.padOptions, others | (cvDirectSteering.get() != 0 ? kDirectSteering : 0u));
  }
}

} // namespace crash
