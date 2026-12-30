// drawn_runs.h — since which tick each object has been drawn without a gap. An object hidden the tick before stood
// nowhere the player saw, so the place it held then is not where it moves from. A record given to a new object starts
// again: a puff of smoke spawned in the tick another dies takes the other's record, and is no more it for that.
#pragma once

#include "motion_set.h"

#include <cstdint>
#include <unordered_map>

class Core;

namespace crash {

class DrawnRuns final : public psx::present::MotionIncarnation {
public:
  // A real walk of the objects starts.
  void openWalk() {
    ++walk_;
  }
  // The real walk gave the record `object` to a new object.
  void began(std::uint32_t object) {
    runs_.erase(object);
  }
  // The real walk drew `object`.
  void drew(std::uint32_t object);
  // The walk `object`'s run of drawn walks started at; 0 when the last walk did not draw it.
  [[nodiscard]] std::uint32_t of(Core &core, std::uint32_t object) const override;

private:
  struct Run {
    std::uint32_t first = 0;
    std::uint32_t last = 0;
  };
  std::uint32_t walk_ = 0;
  std::unordered_map<std::uint32_t, Run> runs_;
};

} // namespace crash
