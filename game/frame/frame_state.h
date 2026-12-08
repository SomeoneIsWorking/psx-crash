// frame_state.h — a Crash title's save-state section: the frame driver's CNT2 clock and resume point, without which a
// loaded state's root-counter callbacks fire on the previous session's schedule.
#pragma once

#include "frame/frame_driver.h"
#include "machine_state.h"

class Game;

namespace crash {

class FrameState final : public psx::state::NativeStatePort {
public:
  explicit FrameState(Game &game) : game_(game) {}

  // Renaming the section is a format change.
  [[nodiscard]] const char *sectionName() const override {
    return "crash.frame";
  }
  [[nodiscard]] std::uint32_t version() const override {
    return 1;
  }
  bool save(psx::platform::BlobWriter &out, std::string &error) const override;
  bool load(psx::platform::BlobReader &in, std::string &error) override;
  void restored(Core &core) override;

private:
  Game &game_;
  FrameDriver::Clock staged_{};
};

} // namespace crash
