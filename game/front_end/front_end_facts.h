#pragma once

#include "gool/word_patch.h"

#include <cstdint>
#include <optional>
#include <span>

namespace crash {

// A GOOL global the hub's card screen (CardC) stores in a slot record word, and loads back, shifted right by 8 for
// the fixed-point values.
struct SavedGlobal {
  std::uint32_t word;
  std::uint32_t global;
  bool shifted;
};

// A GOOL global of the player's own bits and the one that holds what the level just left adds to it. `replacing`, when
// not 0, is another such global: a bit there or in `won` takes this one's old bit away.
struct LevelAward {
  std::uint32_t held;
  std::uint32_t won;
  std::uint32_t replacing = 0;
};

// The title scene and save facts of a title whose title scene is TitOC and GamOC (Crash 2 and 3): the boot logos'
// hold compares, the menu's change for CONTINUE and the slot record CardC fills, each read from that title's GOOL
// executables and card code (crash2-decomp, crash3-decomp).
struct FrontEndFacts {
  const char *tag; // the title's log prefix, "crash2"

  std::uint32_t objSpawn;  // Obj_Spawn(parent, type, subtype, argc, argv, forced)
  std::uint32_t lookupEid; // Nsf_LookupEid(eid): the NSD record, its first word the entry or a page tag
  std::uint32_t titOC;     // EIDs: the logos, flyby and menu; the scene requests
  std::uint32_t gamOC;
  std::uint32_t dispCType; // DispC, whose subtype `menuRowSubtype` draws a menu row
  std::uint32_t menuRowSubtype;

  // TitOC's hold compares (lte data[N] (sub state-stamp stamp)) before each logo's pad test, made against 0.
  std::span<const WordPatch> logoHolds;

  std::uint32_t intOC; // the opening film, whose pad test waits a hold of its own
  std::span<const WordPatch> openingHold;

  std::span<const std::uint32_t> logoSubtypes; // TitOC's logos and the scene after them, which Start leaves

  std::uint32_t menuSubtype;    // TitOC's menu
  std::uint32_t requestSubtype; // GamOC's scene request, its argument the menu's choice
  // TitOC's menu code changed for three rows, CONTINUE first, its Start asking GamOC for the row plus 256.
  std::span<const WordPatch> menuCode;
  // GamOC's "CONTINUE?" text animation (bytes into its animations), its frame, and its change: the menu's font word,
  // the mark blanked.
  std::uint32_t continueText;
  std::uint32_t continueFrame;
  std::span<const WordPatch> menuText;
  // A GOOL global that drops a menu row when set (Crash 3's 109 drops LOAD GAME); the menu then keeps retail rows.
  std::optional<std::uint32_t> menuRowGlobal;

  // The pause menu, a DispC object: Gool_ChangeState(object, state, argc, argv) takes it from its rows' state to its
  // options page's (OptionsRow).
  std::uint32_t changeState;
  std::uint32_t dispC; // its EID
  std::uint32_t pauseRowsState;
  std::uint32_t optionsState;
  std::span<const WordPatch> boxTotalCode{}; // DispC's code changed so that the box counter never shows a total of 0

  // The hub's card screens, CardC: its changed code (SaveScreens) and its text animation (bytes into its animations).
  std::uint32_t cardC;
  std::span<const WordPatch> cardCode;
  std::uint32_t cardText;

  std::uint32_t openLevel;     // the level open (level, id)
  std::uint32_t resetGameInfo; // Sys_ResetGameInfo(1), the card screen's reset before a load
  std::uint32_t hubLevel;      // where CardC runs: the warp room, the time twister
  std::uint32_t titleScene;
  std::uint32_t globals;  // g_GoolGlobals
  std::uint32_t progress; // the progress table the card copies to `recordProgress`
  std::uint32_t progressBytes;
  std::uint32_t recordProgress;
  std::uint32_t name; // the save name the card copies to `recordName`
  std::uint32_t nameBytes;
  std::uint32_t recordName;
  std::uint32_t namePointerGlobal; // the global the load points at the name
  std::uint32_t recordBytes;       // one slot of the card's save state
  // The card names its files with the product code and two numbers; the host copies carry the code alone.
  const char *copyName;
  std::span<const SavedGlobal> savedGlobals;
  std::span<const std::uint32_t> clearedGlobals; // the globals the load clears among its loads
  // The level's awards, not yet the player's while `awardsPending.global` holds its value.
  std::span<const LevelAward> levelAwards;
  struct Pending {
    std::uint32_t global;
    std::uint32_t value;
  };
  Pending awardsPending;
  // Save_RunCommand, the register its command is in and the command that fills a slot for a save by hand.
  struct CardCommand {
    std::uint32_t run;
    std::uint32_t commandRegister;
    std::uint32_t store;
  };
  CardCommand cardCommand;
};

} // namespace crash
