// view_entry.h — what Gfx_UpdateView reads that is not the same once the frame is drawn, as each real call found it:
// the screen shake and, where the title scrolls streaks there, their scroll, which it steps when unpaused; and the
// places of the objects the glow levels take as lamps, which move after it. Each in-between's own call starts from the
// blend of two entries.
#pragma once

#include "motion_set.h"
#include "replay/replay_facts.h"

#include <array>
#include <cstdint>
#include <tuple>

class Core;

namespace crash {

class ViewEntry final : public psx::present::MotionSource {
public:
  explicit ViewEntry(const ReplayFacts &facts) : facts_(facts) {}

  [[nodiscard]] const char *name() const override {
    return "view entry";
  }
  // Gfx_UpdateView is about to run for a real frame.
  void record(Core &core);
  void sample(Core &core) override;
  psx::present::MotionCount write(psx::present::GuestRedraw &redraw, float t) const override;
  // Gfx_UpdateView inside a replay at `t`: its original with the lamps where its two entries put them. The objects
  // stand at their own places again afterwards.
  void updateReplayed(Core &core, float t) const;

private:
  // The screen shake, then the streaks' last and current scroll.
  using Words = std::array<std::uint32_t, 5>;
  // An object's executable and position, or no object.
  struct Lamp {
    std::uint32_t object = 0;
    std::uint32_t exec = 0;
    std::array<std::uint32_t, 3> place{};
  };
  using Lamps = std::array<Lamp, 2>;
  static_assert(std::tuple_size_v<Lamps> == std::tuple_size_v<decltype(ReplayFacts::lamps)>);

  [[nodiscard]] Lamp lampAt(Core &core, std::uint32_t pointer) const;
  void place(Core &core, const Lamp &lamp) const;

  const ReplayFacts &facts_;
  Words entered_{};
  Words from_{};
  Words to_{};
  Lamps enteredLamps_{};
  Lamps fromLamps_{};
  Lamps toLamps_{};
};

} // namespace crash
