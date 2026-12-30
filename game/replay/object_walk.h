// object_walk.h — the objects the real Obj_UpdateAll queued, in its order: an object spawned during the walk where the
// walk reached it, one moved to another list once each time the walk met it. A replay's walk runs Obj_Update on the
// same objects in the same order, so it queues what the real frame queued. The logic later in the walk changes objects
// already queued (an event sent to Crash, a new animation, a depth), so the sample and the replays run from each
// object's record as its queue read it. Gfx_QueueObject reports each queue, and a title's pose owner (QueuePoses) sees
// each queued object and the packet it got.
#pragma once

#include "replay/drawn_runs.h"
#include "replay/replay_facts.h"
#include "replay/script_lines.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace psx::present {
class GuestRedraw;
}

namespace crash {

class HudQueue;

// A title's object poses at the queue: what a replay writes before Gfx_QueueObject reads the object, and the packet it
// queued; and the pose fetch the logic paths run before an object places itself.
class QueuePoses {
public:
  virtual ~QueuePoses() = default;
  virtual void beforeQueue(Core &core, std::uint32_t object) = 0;
  virtual void queued(Core &core, std::uint32_t packet) = 0;
  virtual void fetchPose(Core &core, std::uint32_t object) = 0;
};

class ObjectWalk {
public:
  explicit ObjectWalk(const ReplayFacts &facts) : facts_(facts), lines_(facts) {}

  // Obj_ForEachList, Gfx_QueueObject and the scripts' lines.
  static void registerOverrides(Core &core, const ReplayFacts &facts);

  // Each object the last real walk queued written as its queue read it, its links as the walk left them.
  void putQueued(Core &core, psx::present::GuestRedraw &redraw) const;
  [[nodiscard]] const DrawnRuns &drawn() const {
    return drawn_;
  }

private:
  static void forEachListOverride(Core *core);
  static void queueOverride(Core *core);
  static void initOverride(Core *core);
  static void operandOverride(Core *core);
  void replay(Core &core, float t, QueuePoses *poses);
  void forEachList(Core &core, std::optional<float> replaying, QueuePoses *poses, HudQueue *hud);
  void queue(Core &core, QueuePoses *poses, HudQueue *hud);

  // An object's record in the pool, which both titles share.
  static constexpr std::uint32_t kRecordWords = 0x23Cu / 4u;
  struct Queued {
    std::uint32_t object = 0;
    std::array<std::uint32_t, kRecordWords> record{};
  };

  const ReplayFacts &facts_;
  // The real walk's queues in order; the storage is kept across walks.
  std::vector<Queued> queued_;
  std::size_t count_ = 0;
  DrawnRuns drawn_;
  ScriptLines lines_;
};

} // namespace crash
