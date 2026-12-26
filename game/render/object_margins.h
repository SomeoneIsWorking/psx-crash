// object_margins.h — Crash 2 and 3's objects in the margins. Gfx_DrawObjects leaves out a model none of whose box's
// corners is in the 4:3 picture, and most of its drawers each triangle past one of its edges, so things vanished at the
// 4:3 edge. After the real draw the objects that reach a margin, and no others, are drawn again off the guest clock
// with the picture moved that margin aside, and what the real draw left out goes into the margins
// (render/moved_margins.h). An object reaches a margin when its packets cross that edge or, where it has none, when its
// box does.
#pragma once

#include "render/moved_margins.h"

#include <array>
#include <cstdint>
#include <span>
#include <vector>

class Core;

namespace crash {

struct ObjectMarginFacts {
  // Gfx_DrawObjects' return into the main loop; its other callers draw the queue into pictures of their own.
  std::uint32_t mainReturn;
  // The object box test (jalr $t8; $t8 is 0 for a model that is drawn): the box's extent in the packed x and y and in
  // z, and the nearest depth a corner is seen at.
  std::uint32_t boxTest;
  std::uint32_t boxExtent;
  std::uint32_t boxNear;
  // The object's projection byte: 6, 13 and 14 stand on the screen, not in the world.
  std::uint32_t projection;
};

class ObjectMargins {
public:
  explicit ObjectMargins(const ObjectMarginFacts &facts) : facts_(facts) {}

  struct Table {
    std::uint32_t address = 0;
    std::uint32_t slots = 0;
  };
  // A node of the loop: its queue entry, its object, and the primitive cursor it starts at.
  struct Start {
    std::uint32_t entry = 0;
    std::uint32_t object = 0;
    std::uint32_t first = 0;
  };

  // Before Gfx_DrawObjects' real draw into `table`.
  void open(Core &core, const Table &table);
  // After it: the margins from `drawObjects` run again; `end` is the real draw's end in the primitive buffer.
  void draw(Core &core, std::uint32_t drawObjects, std::uint32_t end);
  // A node starts. Whether it is a margin run's.
  bool nodeStart(Core &core, const Start &start);
  void boxTest(Core &core);

private:
  struct Side {
    bool left = false;
    bool right = false;
  };
  struct Node {
    std::uint32_t entry = 0;
    std::uint32_t first = 0;
    bool onScreen = false; // stands on the screen: never in the margins by itself
    bool left = false;     // the box test left the whole model out
    Side reach{.left = true, .right = true};
  };
  // Where the real node's packets, from its first to `end`, cross the 4:3 edges, or its box when it has none.
  void settleReach(const psx::present::EmitMemory &mem, Node &node, std::uint32_t end);
  // A margin's run of `drawObjects` with the picture `moved` columns to the right.
  struct MovedDraw {
    std::uint32_t drawObjects = 0;
    int moved = 0;
  };
  void drawMoved(Core &core, const MovedDraw &run);
  // The margins the box whose first corner lies at `corner` and `depth` reaches.
  [[nodiscard]] Side boxReach(Core &core, std::uint32_t corner, std::uint32_t depth) const;

  const ObjectMarginFacts &facts_;
  std::array<std::uint32_t, 4> arguments_{};
  bool opened_ = false;
  std::uint32_t orderingTable_ = 0;
  std::vector<std::uint32_t> heads_;
  std::vector<Node> nodes_;
  // The columns the picture stands to the right in a margin's run, 0 outside one, and its nodes so far.
  int moved_ = 0;
  std::vector<Node> redrawn_;
  std::vector<Node> wanted_;
  // The real draw's packets past the 4:3 columns, from the drawers without a column test.
  std::vector<std::vector<std::uint32_t>> drawn_;
  std::vector<std::uint32_t> words_;
  std::vector<MarginPacket> packets_;
};

} // namespace crash
