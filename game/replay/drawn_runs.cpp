#include "replay/drawn_runs.h"

namespace crash {

void DrawnRuns::drew(std::uint32_t object) {
  Run &run = runs_[object];
  if (run.first == 0u || run.last + 1u < walk_) {
    run.first = walk_;
  }
  run.last = walk_;
}

std::uint32_t DrawnRuns::of(Core &, std::uint32_t object) const {
  const auto run = runs_.find(object);
  return run != runs_.end() && run->second.last == walk_ ? run->second.first : 0u;
}

} // namespace crash
