#include "replay/view_entry.h"

#include "blend.h"
#include "core.h"
#include "guest_redraw.h"
#include "runtime/guest_calls.h"

namespace crash {
namespace {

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
  entered_[0] = core.mem_r32(facts_.screenShake);
  if (facts_.streakScroll) {
    for (std::uint32_t i = 0; i < kStreakHalves.size(); ++i) {
      entered_[i + 1] = core.mem_r32(*facts_.streakScroll + 4u * i);
    }
  }
  for (std::size_t i = 0; i < enteredLamps_.size(); ++i) {
    enteredLamps_[i] = lampAt(core, facts_.lamps[i]);
  }
}

void ViewEntry::sample(Core &) {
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
  return {.drawn = 1, .unpaired = 0};
}

void ViewEntry::updateReplayed(Core &core, float t) const {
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
}

} // namespace crash
