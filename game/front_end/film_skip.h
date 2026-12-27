#pragma once

#include "frame/frame_program.h"

#include <cstdint>
#include <optional>
#include <span>

class Core;

namespace crash {

// A scene that plays a film.
struct Film {
  std::uint32_t scene;
  std::uint16_t button; // what its GOOL code leaves it on; Start where only `next` does
  // The scene its own end requests, for a film no button leaves.
  std::optional<std::uint32_t> next = std::nullopt;
};

struct FilmFacts {
  std::uint32_t globals; // g_GoolGlobals
  std::uint32_t pressed; // the first pad's word CORE_Loop tests for Start
  std::uint32_t titleScene;
  std::span<const Film> films;
  bool holdsPause;           // GOOL global 74 is 0 in the films and not in the play of the same scene (Crash 2 and 3)
  std::uint32_t endSubstate; // global 17 as the films' ends store it
  bool clearsSpawn;          // their ends store 0 to global 131 too
};

// The cutscenes and the attract demos, and the press that leaves each.
class FilmSkip {
public:
  // At a frame start, before the guest turn. A press is held until the film's objects test for it; Start leaves a film
  // without a pad test through its own end's stores.
  void frameStart(Core &core, const FilmFacts &facts, const FrameProgram &program);
  // The button that leaves what plays now; none in play.
  static std::optional<std::uint16_t> button(Core &core, const FilmFacts &facts, const FrameProgram &program);

private:
  const Film *leaving_ = nullptr;
};

} // namespace crash
