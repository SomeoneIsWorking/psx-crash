---
id: 53
title: "No autosave and no Continue"
status: resolved
symptom: Every title saves only by hand and its title menu has no Continue
state_items: S019
tags: crash1,crash2,crash3,saves
created: 2026-12-16
updated: 2026-12-16
---

# 0053 — No autosave and no Continue

The workspace rule: a title that saves only by hand also autosaves on its area transitions to an autosave slot of
its own, keeps the newest copy and three backups through psxport's `CardAutosave`, and leads its title menu with a
selected Continue that loads the newest save.

All three save only by hand: Crash 1 through its memory card state machine (`Card_`, crash-bandicoot-decomp
`docs/names.md` 2.2) from its save screens; Crash 2 and 3 from the warp room's save screen. Their title menus are
NEW GAME / LOAD GAME (Crash 2, 3) and START / LOAD GAME / PASSWORD / OPTIONS (Crash 1).

Needed per title: the save routine's entry and the state it serialises (card file name and block layout), a
transition owner to call it from (level exit back to the map or warp room), and the title menu's item list and
load path for Continue. None of that is read yet.

## Crash 1 (2026-12-16)

The save is one 128-byte record (`Card_SaveGlobals` 0x8003BE40 packs it with its checksum, `Card_LoadGlobals`
0x8003BF34 checks and unpacks it). `crash1::GameSave` keeps every record Card_SaveGlobals builds as the newest host
copy (`CardAutosave`, host files only): autosaves, with the icon, on the frame after `Title_LoadNextState` opens the
title level on the island map (how a level returns there; the menus reach the map through `Title_LoadState`), and the
player's card saves without it. The `autosave` debug verb runs the same routine.

The main menu is GamOC state 8 (subtype 21): text rows START, LOAD GAME, PASSWORD, OPTIONS and a debug fifth row.
With a copy held `crash1::MenuContinue` changes eleven code words and one string word of the resident GamOC (old
words checked, put back when the screen closes) so it shows CONTINUE (the game-over "CONTINUE?" with its mark
blanked), START, LOAD GAME, PASSWORD, OPTIONS with the cursor on CONTINUE; rows 0 and 1 take START's store of the
island map, the rest their own. When the map is asked from row 0 the newest copy goes in through Card_LoadGlobals
before Title_LoadState loads the map. Hidden proof (`scratch/autosave/`): the copy kept after a level warp back to
the map; a copy naming level 0x14 opens the menu on CONTINUE and continues onto island 3 at Generator Room; the
LOAD GAME row still opens the load screen (14).

Found on the way: the card screens stop CNT2 and kept drawing, which aborted the frame driver ("a display field was
delivered before CNT2 was configured and started"); a field now needs CNT2 configured only.

## Crash 2 (2026-12-16)

The save is one 0x2A4-byte slot record (crash2-decomp `src/game/800345C8.c`; four in `g_SaveState` + 0x6F4, which
exists only while the warp room's card screen is up). The card screen is CardC (scene 2's NSF): its loc_023D stores 29
GOOL globals into record words (three of them `>> 8`), `Save_StoreSlot` copies the progress table `D_80069718` to
0x60 and `Save_SetSlotName` the name to 0xC; its loc_02D9 loads one: `Sys_ResetGameInfo`, the same globals back,
four globals cleared, then `Save_LoadSlot` (table, name, `D_8006CBCC`).

`crash::GameSave` builds that record from the globals on the first frame after `Nsf_OpenLevel` opens the warp room
(level 2) from a level (not from the title, where LOAD GAME and CONTINUE arrive with nothing played), and keeps it as
the newest host copy with the icon (`CardAutosave`, host files only, the card untouched). The `autosave` debug verb
builds it at once.

The title menu is TitOC state 30 (subtype 1): DispC subtype 19 rows NEW GAME (row 0) and LOAD GAME (256), Start
spawning GamOC subtype 1 with 512 (scene 0x1C), 768 (the warp room with its card screen) or, after the idle timeout,
0 (a demo). With a copy held `crash::MenuContinue` changes 14 words of the resident TitOC as the menu is spawned
(three rows, Start spawns GamOC with the row plus 256, the timeout stores -256 so the demo still asks for 0, NEW GAME
and LOAD GAME one row down) and spawns a third row, CONTINUE, from GamOC's game-over text (its font word set to the
menu text's and its mark blanked, put back at the request) with the cursor on it. CONTINUE asks for 256, GamOC's own
request for the warp room without the card screen; the newest copy goes in with the card screen's load steps as
`Nsf_OpenLevel` opens the warp room. Hidden proof (`scratch/autosave/`): with a copy named CONTINUED and a marked
progress word the menu opens on CONTINUE, NEW GAME, LOAD GAME; Start opens the warp room with that name, word and
`D_8006CBCC`; NEW GAME opens scene 0x1C, LOAD GAME the card's load screen, the idle timeout a demo (0x1E); a warp
from level 3 to the warp room keeps a copy and the `autosave` verb a second (`card.autosave.1.sav`).

## Crash 3 (2026-12-16)

Crash 2's owners moved to `game/front_end/` (`crash::TitleObjects`, `LogoSkip`, `MenuContinue`, `GameSave`), each
title's words and addresses in its `crash::FrontEndFacts`; Crash 3 runs them over its own. Its GOOL opcode table is
Crash 2's in order for ops 0 to 78 (crash3-decomp `docs/notes/front-end.md`), so Crash 2's reading of TitOC and CardC
carries over; the shift by one recorded here earlier was a misreading.

The save is one 0x58C-byte slot (the save state's slots from + 0x6F4). The time twister's CardC (`loc_0334`) stores
34 globals into record words (three `>> 8`) and word 10 from global 159; the card code in the hub's code module
copies the progress table 0x8006C2D8 to 0x78 and the name `g_SaveName` 0x8005C014 to 0xC (commands 13 and 14,
0x80071C8C and 0x80072094); its load (`loc_03EE`) resets with `Sys_ResetGameInfo`, loads the globals back and clears
56, 57, 48, 49 and 179 to 182. The copy is that record, built on the first frame after `Nsf_OpenLevel` 0x80014BC8
opens the time twister (level 2) from a level. The card's time-trial records (commands 19 and 20, kept apart from
the slots) are not in it.

The menu is TitOC state 56 (subtype 7, spawned by the title's state 37): rows NEW GAME (0) and LOAD GAME (256) from
`loc_0642`, a cheat row at `path-radius` when global 189 holds its bit, Start spawning GamOC subtype 1 with 512
(scene 0x28), 768 (the time twister with its card screen) or 0 (the demo). With a copy held 15 TitOC words change
(Crash 2's change plus the cheat row's compare and `loc_0642`'s `path-radius`, now 768), and CONTINUE's row comes
from GamOC's game-over text at 0x1E8 with the menu's font word 0x12D. When global 109 is set the menu leaves LOAD
GAME out and keeps its retail rows. Hidden proof (`scratch/autosave/`): a copy named CONTINUED with a marked progress
word opens the menu on CONTINUE, NEW GAME, LOAD GAME and continues into the time twister with that name, word and
global 23; NEW GAME opens 0x28, LOAD GAME the card's load screen, the idle timeout the demo (0xB); a warp from scene 3
to the time twister keeps a copy and the `autosave` verb a second. Crash 2 rerun on the moved owners: CONTINUE and
the warp-room autosave as before.
