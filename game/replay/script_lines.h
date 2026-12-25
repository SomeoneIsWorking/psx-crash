// script_lines.h — the lines the objects' scripts drew in the tick (ScriptLineFacts). A replay runs no script, so it
// draws each again where the walk reached it, by the op's own drawing, between its ends t of the way from the last
// tick's.
#pragma once

#include "replay/replay_facts.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

class Core;

namespace crash {

class ScriptLines {
public:
  explicit ScriptLines(const ReplayFacts &facts) : facts_(facts) {}

  // Gool_OperandAddress: the original, and the line when the op is about to draw one. `queued` objects are queued so
  // far.
  void operand(Core &core, std::size_t queued);
  // The real walk of the next tick begins.
  void nextTick();
  // In a replay, the lines drawn once `queued` objects were queued; false when one could not be finished.
  [[nodiscard]] bool draw(Core &core, std::size_t queued, float t);

private:
  using Vector = std::array<std::uint32_t, 3>;
  struct Line {
    std::uint32_t object = 0;
    std::uint32_t exec = 0;
    std::uint32_t ordinal = 0; // among the object's lines of the tick
    std::size_t queued = 0;
    std::array<Vector, 2> ends{};
    std::array<std::uint32_t, 5> colours{};
  };
  // The same line in the last tick; null when it is new.
  [[nodiscard]] const Line *before(const Line &line) const;

  const ReplayFacts &facts_;
  std::vector<Line> last_;
  std::vector<Line> lines_;
};

} // namespace crash
