// object_walk.h — the objects the real Obj_UpdateAll queued, in its order: an object spawned during the walk where the
// walk reached it, one moved to another list once each time the walk met it. A replay's walk runs Obj_Update on the
// same objects in the same order, so it queues what the real frame queued. Gfx_QueueObject reports each queue, and a
// title's pose owner (QueuePoses) sees each queued object and the packet it got.
#pragma once

#include "replay/drawn_runs.h"
#include "replay/replay_facts.h"
#include "replay/script_lines.h"

#include <cstdint>
#include <optional>
#include <vector>

class Core;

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

  [[nodiscard]] const DrawnRuns &drawn() const {
    return drawn_;
  }

private:
  static void forEachListOverride(Core *core);
  static void queueOverride(Core *core);
  static void operandOverride(Core *core);
  void replay(Core &core, float t, QueuePoses *poses);
  void forEachList(Core &core, std::optional<float> replaying, QueuePoses *poses, HudQueue *hud);
  void queue(Core &core, QueuePoses *poses, HudQueue *hud);

  struct Queued {
    std::uint32_t object = 0;
    std::uint32_t textureClock = 0;
  };

  const ReplayFacts &facts_;
  std::vector<Queued> queued_;
  // The one a replay is queueing now.
  const Queued *replayed_ = nullptr;
  DrawnRuns drawn_;
  ScriptLines lines_;
};

} // namespace crash
