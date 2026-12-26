// hud_queue.h — Crash 2 and 3's HUD objects moved to the sides of a wide picture (HudPlacement). Gfx_QueueObject draws
// a text at once (Crash 3 queues it for Gfx_DrawText) and queues everything else for Gfx_DrawObjects, which draws the
// queue into the frame's primitive buffer node by node: the buffer's cursor at each node bounds that object's packets.
// Guest RAM is unchanged.
#pragma once

#include "gool/hud_placement.h"
#include "render/object_margins.h"
#include "render/pause_margins.h"

#include <array>
#include <cstdint>
#include <vector>

class Core;

namespace crash {

struct HudQueueFacts {
  // Gfx_DrawObjects(queue, frame, scene), and the leaf its loop calls first for each node, returning to
  // `nodeReturn`, with the node in the stack pointer and its object at `nodeObject`.
  std::uint32_t drawObjects;
  std::uint32_t nodeStart;
  std::uint32_t nodeReturn;
  std::uint32_t nodeObject;
  // The primitive cursor: in the frame, and in the scratchpad while the queue is drawn.
  std::uint32_t frameCursor;
  // The frame's primitive buffer, and the least bytes it has in any level.
  std::uint32_t framePrimitives;
  std::uint32_t primitiveBytes;
  std::uint32_t drawCursor;
  std::uint32_t orderingTable;
  // Crash 3's Gfx_DrawText(object, animation, text, ordering table, layer), run after the queue; 0 where
  // Gfx_QueueObject draws the texts.
  std::uint32_t drawText;
  PauseFacts pause;
  ObjectMarginFacts margins;
  // What the title adds to the ordering table once the queue is drawn; null for nothing.
  void (*afterObjects)(Core &core, std::uint32_t orderingTable) = nullptr;
};

class HudQueue {
public:
  // An object's or a text's packets, from its first to its end in the primitive buffer.
  struct Drawn {
    std::uint32_t object = 0;
    std::uint32_t first = 0;
    std::uint32_t end = 0;
  };

  HudQueue(const HudQueueFacts &facts, HudPlacement &placement)
      : facts_(facts), placement_(placement), margins_(facts.margins) {}

  // Gfx_DrawObjects, its node leaf and Gfx_DrawText.
  static void registerOverrides(Core &core, const HudQueueFacts &facts);

  // A walk that queues the frame's objects starts: the texts of one that never drew are forgotten.
  void openWalk(Core &core);
  // The frame's primitive cursor.
  [[nodiscard]] std::uint32_t cursor(Core &core, std::uint32_t frame) const;
  // Gfx_QueueObject drew an object's text at once, from the cursor on; its end is taken here.
  void drewText(Core &core, std::uint32_t frame, Drawn text);

private:
  static void drawObjectsOverride(Core *core);
  static void nodeStartOverride(Core *core);
  static void drawTextOverride(Core *core);
  static void boxTestOverride(Core *core);
  static void pauseCoverOverride(Core *core);
  void drawObjects(Core &core);
  // Before the objects: a buffer the world filled past half goes to the host, for the retail code never tests its end.
  void makeRoom(Core &core, std::uint32_t frame);
  void nodeStart(Core &core);
  void drawText(Core &core);
  void pauseCover(Core &core);
  void move(Core &core, std::uint32_t orderingTable, const Drawn &drawn);
  // The real frame's texts or a replay's.
  std::vector<Drawn> &texts(Core &core);

  const HudQueueFacts &facts_;
  HudPlacement &placement_;
  ObjectMargins margins_;
  std::uint32_t frame_ = 0; // the frame whose objects were drawn last, until its end
  std::vector<Drawn> nodes_;
  std::array<std::vector<Drawn>, 2> texts_;
};

} // namespace crash
