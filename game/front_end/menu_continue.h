#pragma once

#include <cstdint>

class Core;

namespace crash {

struct FrontEndFacts;

// The title menu's CONTINUE. Retail's menu is a TitOC state whose rows are DispC objects (NEW GAME row 0, LOAD GAME
// row 256 below it), its cursor the menu's anim-counter; Start on a row spawns GamOC with that row's request (NEW
// GAME, LOAD GAME with the hub's card screen, the demo after the idle timeout).
//
// With a held save and every retail row up, TitOC's code is changed as the menu opens (and stays so until the scene
// closes): CONTINUE (row 0, the game-over prompt's "CONTINUE?" text from GamOC's animations with its mark blanked),
// NEW GAME (256) and LOAD GAME (512), the cursor on CONTINUE; Start spawns GamOC with the row plus 256, so CONTINUE
// asks for 256, GamOC's own hub request without the card screen, and the timeout stores -256 for the demo's 0. The
// newest save goes in as the hub opens (GameSave::openLevel).
class MenuContinue {
public:
  explicit MenuContinue(const FrontEndFacts &facts) : facts_(facts) {}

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

  const FrontEndFacts &facts_;
  // The menu and GamOC's animations while its text holds the change.
  std::uint32_t menu_ = 0;
  std::uint32_t anims_ = 0;
  bool chosen_ = false;
};

} // namespace crash
