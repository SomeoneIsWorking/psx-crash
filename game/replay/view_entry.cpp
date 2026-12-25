#include "replay/view_entry.h"

#include "blend.h"
#include "core.h"
#include "guest_redraw.h"
#include "runtime/guest_calls.h"

#include <utility>

namespace crash {
namespace {

constexpr std::uint32_t kScratchpad = 0x1F800000u;

// The streak words: two u16 scrolls, a z, then the same three as they step.
constexpr std::array<bool, 4> kStreakHalves{true, false, true, false};

} // namespace

ViewEntry::Lamp ViewEntry::lampAt(Core &core, std::uint32_t pointer) const {
  Lamp lamp{.object = pointer != 0u ? core.mem_r32(pointer) : 0u};
  if (lamp.object != 0u) {
    lamp.exec = core.mem_r32(lamp.object + facts_.tracks.object.exec);
  }
  for (std::uint32_t axis = 0; lamp.object != 0u && axis < lamp.place.size(); ++axis) {
    lamp.place[axis] = core.mem_r32(lamp.object + facts_.tracks.object.trans + 4u * axis);
  }
  return lamp;
}

void ViewEntry::place(Core &core, const Lamp &lamp) const {
  for (std::uint32_t axis = 0; lamp.object != 0u && axis < lamp.place.size(); ++axis) {
    core.mem_w32(lamp.object + facts_.tracks.object.trans + 4u * axis, lamp.place[axis]);
  }
}

void ViewEntry::record(Core &core) {
  for (std::uint32_t i = 0; i < scratchpad_.size(); ++i) {
    scratchpad_[i] = core.mem_r32(kScratchpad + 4u * i);
  }
  entered_[0] = core.mem_r32(facts_.screenShake);
  if (facts_.streakScroll) {
    for (std::uint32_t i = 0; i < kStreakHalves.size(); ++i) {
      entered_[i + 1] = core.mem_r32(*facts_.streakScroll + 4u * i);
    }
  }
  for (std::uint32_t i = 0; i < globals_.size(); ++i) {
    globals_[i] = core.mem_r32(facts_.globals + 4u * i);
  }
  for (std::uint32_t i = 0; facts_.waves && i < enteredWaves_.size(); ++i) {
    enteredWaves_[i] = core.mem_r32(*facts_.waves + 4u * i);
  }
  enteredWake_.clear();
  if (facts_.wake && (core.mem_r32(facts_.wake->flags) & facts_.wake->flag) != 0u) {
    for (std::uint32_t i = 0; i < WakeFacts::kWords; ++i) {
      enteredWake_.push_back(core.mem_r32(facts_.wake->points + 4u * i));
    }
  }
  for (std::size_t i = 0; i < enteredLamps_.size(); ++i) {
    enteredLamps_[i] = lampAt(core, facts_.lamps[i]);
  }
}

void ViewEntry::sample(Core &) {
  wake_ = enteredWake_;
  fromWaves_ = toWaves_;
  toWaves_ = enteredWaves_;
  from_ = to_;
  to_ = entered_;
  fromLamps_ = toLamps_;
  toLamps_ = enteredLamps_;
}

psx::present::MotionCount ViewEntry::write(psx::present::GuestRedraw &redraw, float t) const {
  // The shake alternates sign each tick; the in-between shows the later tick's.
  redraw.writeWord(facts_.screenShake, to_[0]);
  if (facts_.streakScroll) {
    for (std::size_t i = 0; i < kStreakHalves.size(); ++i) {
      const std::uint32_t from = from_[i + 1];
      const std::uint32_t to = to_[i + 1];
      const std::uint32_t word = kStreakHalves[i] ? psx::present::lerpTurn(from & 0xFFFFu, to & 0xFFFFu, 16, t) |
                                                        psx::present::lerpTurn(from >> 16, to >> 16, 16, t) << 16
                                                  : psx::present::lerpWord(from, to, t);
      redraw.writeWord(*facts_.streakScroll + 4u * static_cast<std::uint32_t>(i), word);
    }
  }
  // A height rises to its top and starts again below zero, the same wave: that step is not blended.
  for (std::uint32_t i = 0; facts_.waves && i < toWaves_.size(); ++i) {
    const bool wraps = static_cast<std::int32_t>(toWaves_[i]) < static_cast<std::int32_t>(fromWaves_[i]);
    redraw.writeWord(*facts_.waves + 4u * i,
                     wraps ? toWaves_[i] : psx::present::lerpWord(fromWaves_[i], toWaves_[i], t));
  }
  // The points stand in the world, so the tick's own serve every in-between.
  for (std::uint32_t i = 0; i < wake_.size(); ++i) {
    redraw.writeWord(facts_.wake->points + 4u * i, wake_[i]);
  }
  return {.drawn = 1, .unpaired = 0};
}

void ViewEntry::updateReplayed(Core &core, float t) const {
  for (std::uint32_t i = 0; i < scratchpad_.size(); ++i) {
    core.mem_w32(kScratchpad + 4u * i, scratchpad_[i]);
  }
  // What the objects set since; the shake is blended and the flags keep the objects' logic off.
  std::vector<std::pair<std::uint32_t, std::uint32_t>> later;
  for (std::uint32_t i = 0; i < globals_.size(); ++i) {
    const std::uint32_t address = facts_.globals + 4u * i;
    const std::uint32_t now = core.mem_r32(address);
    if (now != globals_[i] && address != facts_.screenShake && address != facts_.frameFlags) {
      later.emplace_back(address, now);
      core.mem_w32(address, globals_[i]);
    }
  }
  Lamps drawn;
  for (std::size_t i = 0; i < drawn.size(); ++i) {
    drawn[i] = lampAt(core, facts_.lamps[i]);
    Lamp shown = toLamps_[i];
    // The word names another object than the entry found: that object stays where the walk left it.
    if (shown.object != drawn[i].object) {
      continue;
    }
    const bool pairs = fromLamps_[i].object == shown.object && fromLamps_[i].exec == shown.exec;
    for (std::size_t axis = 0; pairs && axis < shown.place.size(); ++axis) {
      shown.place[axis] = psx::present::lerpWord(fromLamps_[i].place[axis], shown.place[axis], t);
    }
    place(core, shown);
  }
  // One that stopped ends the replay, which puts every store back.
  if (!completeOriginal(core, facts_.updateView)) {
    return;
  }
  for (const Lamp &lamp : drawn) {
    place(core, lamp);
  }
  for (const auto &[address, now] : later) {
    core.mem_w32(address, now);
  }
}

} // namespace crash
