---
id: 53
title: "No autosave and no Continue"
status: open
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

Crash 2 and 3 remain. Crash 2's save (crash2-decomp `src/game/800345C8.c`): one card file with four 0x2A4-byte slot
records at `g_SaveState` + 0x6F4 (allocated only in the memory card mode), each holding the 0x200-byte progress block
`D_80069718` at +0x60 and the name at +0xC; GOOL reaches it through `Save_RunCommand` (13 store, 14 load).

