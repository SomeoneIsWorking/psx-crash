#include "replay/script_lines.h"

#include "blend.h"
#include "core.h"
#include "execution_control.h"
#include "guest_call.h"
#include "guest_call_site.h"
#include "native_dispatch.h"
#include "r3000.h"
#include "runtime/guest_calls.h"
#include "runtime/guest_stack_buffer.h"

#include <algorithm>
#include <utility>

namespace crash {
namespace {

inline constexpr int kFirstEnd = psx::cpu::kV1;
inline constexpr int kLastEnd = psx::cpu::kV0;
inline constexpr int kObject = psx::cpu::kS0;
inline constexpr std::uint32_t kVectorBytes = 12u;

} // namespace

void ScriptLines::operand(Core &core, std::size_t queued) {
  const std::uint32_t returnTo = core.r[psx::cpu::kRa];
  if (!completeOriginal(core, facts_.scriptLines->operandAddress) || returnTo != facts_.scriptLines->drawn ||
      core.writeRollback.armed()) {
    return;
  }
  Line line{.object = core.r[kObject], .queued = queued};
  line.exec = core.mem_r32(line.object + facts_.tracks.object.exec);
  line.ordinal = static_cast<std::uint32_t>(std::ranges::count(lines_, line.object, &Line::object));
  for (std::uint32_t axis = 0; axis < 3; ++axis) {
    line.ends[0][axis] = core.mem_r32(core.r[kFirstEnd] + 4u * axis);
    line.ends[1][axis] = core.mem_r32(core.r[kLastEnd] + 4u * axis);
  }
  for (std::uint32_t i = 0; i < line.colours.size(); ++i) {
    line.colours[i] = core.mem_r32(line.object + facts_.scriptLines->colours + 4u * i);
  }
  lines_.push_back(line);
}

void ScriptLines::nextTick() {
  std::swap(last_, lines_);
  lines_.clear();
}

const ScriptLines::Line *ScriptLines::before(const Line &line) const {
  const auto same = std::ranges::find_if(last_, [&line](const Line &other) {
    return other.object == line.object && other.exec == line.exec && other.ordinal == line.ordinal;
  });
  return same != last_.end() ? &*same : nullptr;
}

bool ScriptLines::draw(Core &core, std::size_t queued, float t) {
  for (const Line &line : lines_) {
    if (line.queued != queued) {
      continue;
    }
    const Line *from = before(line);
    GuestStackBuffer ends(core, 2u * kVectorBytes);
    for (std::uint32_t end = 0; end < 2; ++end) {
      for (std::uint32_t axis = 0; axis < 3; ++axis) {
        const std::uint32_t to = line.ends[end][axis];
        core.mem_w32(ends.address() + end * kVectorBytes + 4u * axis,
                     from != nullptr ? psx::present::lerpWord(from->ends[end][axis], to, t) : to);
      }
    }
    // The object is placed with its own colours after this.
    const std::uint32_t colours = line.object + facts_.scriptLines->colours;
    std::array<std::uint32_t, std::tuple_size_v<decltype(line.colours)>> kept{};
    for (std::uint32_t i = 0; i < kept.size(); ++i) {
      kept[i] = core.mem_r32(colours + 4u * i);
      core.mem_w32(colours + 4u * i, line.colours[i]);
    }
    const std::uint32_t object = std::exchange(core.r[kObject], line.object);
    const std::uint32_t returnTo = core.r[psx::cpu::kRa];
    core.r[kFirstEnd] = ends.address();
    core.r[kLastEnd] = ends.address() + kVectorBytes;
    const bool drawn = psx::cpu::completeOrPropagate(
        core,
        psx::cpu::resumeGuestToReturn(
            core,
            psx::cpu::GuestCallSite{facts_.scriptLines->interpreter, facts_.scriptLines->done},
            facts_.scriptLines->drawn,
            psx::cpu::ExecutionBudget::currentTurn(core)));
    core.r[kObject] = object;
    core.r[psx::cpu::kRa] = returnTo;
    for (std::uint32_t i = 0; i < kept.size(); ++i) {
      core.mem_w32(colours + 4u * i, kept[i]);
    }
    if (!drawn) {
      return false;
    }
  }
  return true;
}

} // namespace crash
