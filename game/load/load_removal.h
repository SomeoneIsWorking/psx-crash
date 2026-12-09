#pragma once

#include "frame/frame_program.h"

#include <cstdint>

class Core;

namespace crash {

// Loading removal: a host frame that carries a level load (the guest's scene request pending when the frame starts,
// the scene id moved during it, or a loader still running from an earlier frame) delivers its fields undisplayed,
// so the guest clock and its VBlanks still run and nothing is held on screen or heard for them.
class LoadRemoval {
public:
  [[nodiscard]] static bool enabled();
  // `resumed`: the frame resumes inside a loader that ended the last frame at its loading-screen poll.
  void frameBegin(Core &core, const FrameProgram &program, bool resumed, bool firstFrame);
  // Whether the guest work done so far in this frame is a level load. Sticky once true.
  [[nodiscard]] bool loading(Core &core, const FrameProgram &program);

private:
  std::uint32_t startScene_{};
  bool pending_{};
  bool resumed_{};
  bool seen_{};
};

} // namespace crash
