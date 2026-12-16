#pragma once

#include <cstdint>

class Core;

namespace crash2 {

// The title menu's CONTINUE. Retail's menu is TitOC state 30 (subtype 1): its rows are DispC subtype 19 objects
// (loc_0715: NEW GAME row 0, LOAD GAME row 256, below it), its cursor the menu's anim-counter, and Start on a row
// spawns GamOC subtype 1 with that row's request: 512 NEW GAME (scene 0x1C), 768 LOAD GAME (the warp room, its card
// screen opened), 0 the demo after the idle timeout (25600 in anim-counter).
//
// With a held save, TitOC's code is changed as the menu opens (and stays so until the scene closes): three rows,
// CONTINUE (row 0, the game-over prompt's "CONTINUE?" text from GamOC's animations with its mark blanked), NEW GAME
// (256) and LOAD GAME (512), the cursor on CONTINUE; Start spawns GamOC with the row plus 256, so CONTINUE asks for
// 256, GamOC's own warp-room request without the card screen, and the timeout stores -256 for the demo's 0. The newest
// save goes in as the warp room opens (GameSave::load).
class MenuContinue {
public:
  // A TitOC object was spawned; the menu's opens the change when a save is held.
  void titleSpawned(Core &core, std::uint32_t object, std::uint32_t subtype);
  // A menu row was spawned under `parent` for `row`: CONTINUE's follows NEW GAME's, the menu's scale set by then.
  void rowSpawned(Core &core, std::uint32_t parent, std::uint32_t row);
  // A GamOC object was spawned with its request: the menu's Start.
  void requestSpawned(Core &core, std::uint32_t subtype, std::uint32_t request);
  // Whether CONTINUE was taken since the last call.
  bool takeChosen();

private:
  void open(Core &core, std::uint32_t menu, std::uint32_t code, std::uint32_t anims);

  // The menu and GamOC's animations while its text holds the change.
  std::uint32_t menu_ = 0;
  std::uint32_t anims_ = 0;
  bool chosen_ = false;
};

} // namespace crash2
