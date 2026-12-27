#include "front_end/film_skip.h"

#include "core.h"
#include "host_input.h"

#include <algorithm>
#include <lucent/log.h>

namespace crash {
namespace {

// Buttons in the guest's own order.
constexpr std::uint32_t kStart = 0x800u;
constexpr std::uint32_t kTriangle = 0x10u;
constexpr std::uint32_t kNoRequest = 0xFFFFFFFFu;

// The GOOL globals the three games share.
constexpr std::uint32_t kSubstate = 17u * 4u;
constexpr std::uint32_t kPauseAllowed = 74u * 4u;
constexpr std::uint32_t kPlayback = 105u * 4u; // a recorded demo has the controls
constexpr std::uint32_t kSpawnIndex = 131u * 4u;

const Film *playing(Core &core, const FilmFacts &facts, const FrameProgram &program) {
  const std::uint32_t scene = core.mem_r32(program.sceneIdAddress);
  const auto film = std::ranges::find(facts.films, scene, &Film::scene);
  if (film == facts.films.end() || (facts.holdsPause && core.mem_r32(facts.globals + kPauseAllowed) != 0u)) {
    return nullptr;
  }
  return &*film;
}

} // namespace

void FilmSkip::frameStart(Core &core, const FilmFacts &facts, const FrameProgram &program) {
  const Film *const film = playing(core, facts, program);
  if (film != leaving_) {
    leaving_ = nullptr;
  }
  if (film == nullptr || core.mem_r32(program.sceneRequestAddress) != kNoRequest) {
    return;
  }
  const std::uint32_t button = film->button == psx::input::kButtonStart ? kStart : kTriangle;
  const std::uint32_t pressed = core.mem_r32(facts.pressed);
  if ((pressed & button) == 0u && leaving_ == nullptr) {
    return;
  }
  leaving_ = film;
  if (!film->next) {
    core.mem_w32(facts.pressed, pressed | button);
    return;
  }
  // The pause must not see the press.
  core.mem_w32(facts.pressed, pressed & ~button);
  core.mem_w32(facts.globals + kSubstate, facts.endSubstate);
  if (facts.clearsSpawn) {
    core.mem_w32(facts.globals + kSpawnIndex, 0u);
  }
  core.mem_w32(program.sceneRequestAddress, *film->next);
  lucent::info("crash-start", "a press leaves the film of scene 0x{:X} for 0x{:X}", film->scene, *film->next);
}

std::optional<std::uint16_t> FilmSkip::button(Core &core, const FilmFacts &facts, const FrameProgram &program) {
  if (const Film *const film = playing(core, facts, program)) {
    return film->button;
  }
  // The title sets the playback word before the demo's level loads.
  if (core.mem_r32(program.sceneIdAddress) != facts.titleScene && core.mem_r32(facts.globals + kPlayback) != 0u) {
    return psx::input::kButtonStart;
  }
  return std::nullopt;
}

} // namespace crash
