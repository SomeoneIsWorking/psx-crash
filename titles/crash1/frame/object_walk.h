// object_walk.h — what Crash 1's object walk drew, for its replay. Gool_UpdateObjects runs each object's logic and then
// its draw, so the logic later in the walk changes objects already drawn (an event sent to Crash, a spawn, a kill, a
// list move). The sample and the replays run from each drawn object's record as its draw read it, and a replay's walk
// draws the objects the real walk drew, list by list in the real order.
#pragma once

#include "crash1/frame/frame_facts.h"
#include "replay/drawn_runs.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace psx::present {
class GuestRedraw;
}

namespace crash1 {

class ObjectWalk {
public:
  // Gool_ObjectHandleTraverseTreePreorder, Gool_ObjectTransform and GOOL_InitObject, from DrawReplay.
  static void registerOverrides(Core &core);
  // The real walk starts: what the last one drew is forgotten.
  void openPass();
  // Each object the last real walk drew written as its draw read it, its tree links as the walk left them.
  void putDrawn(Core &core, psx::present::GuestRedraw &redraw) const;
  [[nodiscard]] const crash::DrawnRuns &drawn() const {
    return runs_;
  }

private:
  static constexpr std::uint32_t kRecordWords = frame_facts::kObjectStride / 4u;
  struct Drawn {
    std::uint32_t list = 0;
    std::uint32_t object = 0;
    std::array<std::uint32_t, kRecordWords> record{};
  };
  static void traverseOverride(Core *core);
  static void transformOverride(Core *core);
  static void initOverride(Core *core);
  void traverse(Core &core, bool replaying);
  void transform(Core &core, bool replaying);

  // The list the real walk is in.
  std::optional<std::uint32_t> list_;
  // The real walk's draws in order; the storage is kept across walks.
  std::vector<Drawn> drawn_;
  std::size_t count_ = 0;
  crash::DrawnRuns runs_;
};

} // namespace crash1
