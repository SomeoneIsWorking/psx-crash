---
id: 3
title: "Players see saves, not memory cards"
status: planned
state_items: S019
created: 2026-12-22
---

# 0003 — Players see saves, not memory cards

The rules are psxport `docs/plans/0245-fewer-memory-card-screens.md`. This starts after issues 0054 to 0058 land. The
card file and its format stay, and saving by hand stays.

## Crash 1

The card screens are `CardC` (crash-bandicoot-decomp `src/gool/CardC.gool`), all their words in its text table at 0x8D0,
over the `Card_` state machine (`src/main/engine/card.c`) through GOOL's `memcard-op` (`Card_Control` 0x8003D4EC). The
words are read from the table; which state shows each, and how the player reaches it, is still to be read.

| message | by 0245 |
|---|---|
| LOOKING FOR MEMORY CARD, CHECKING FORMAT, READING CARD DIRECTORY, READING | not shown when the answer is ready at once |
| INSERT MEMORY CARD, INSERT ANOTHER CARD | no card to insert; not reached with the port's own card, to be checked |
| CARD IS NOT FORMATTED, NOT A FORMATTED MEMORY CARD, FORMAT CARD? NO / YES, FORMATTING | answered for the player |
| SELECT GAME TO LOAD, SELECT SLOT FOR SAVED GAME, EMPTY | stays: the list of saves |
| SELECT A SAVE OPTION, UPDATE SAVED GAME, PICK A NEW SLOT OR CARD | a save goes straight to the list; to be read |
| THAT SLOT IS ALREADY IN USE, OVERWRITE IT? | stays: the game's own confirmation |
| SAVING, SAVE COMPLETED | to be decided when seen in play |
| MEMORY CARD (a button on the password screen) | reads as a save |
| AN ERROR OCCURRED, TRY AGAIN, "Damaged slot" | stays, in words about the save |
| the password screens and SHOW PASSWORD | not about the card; unchanged |

## Waits in the card code

Each is a `VSync(n)` that holds the picture still for n fields; there is no card for them to wait on (issue 0054).

| where | fields | Crash 1 returns to | Crash 2 calls at |
|---|---|---|---|
| `Card_OnWriteError`, before erasing a half-written save | 60 | 0x8003AE6C | 0x80034B44 |
| the same, after each try to erase it (up to 9) | 20 | 0x8003AE8C | 0x80034B64 |
| `Card_PartWrite`, before erasing the save it replaces | 20 | 0x8003B9AC | 0x80035540 |
| the same, after erasing it | 20 | 0x8003B9C8 | 0x8003555C |
| `Card_PartWrite`, before creating the new file | 20 | 0x8003BB40 | 0x800356D0 |

Crash 2's five were matched to Crash 1's by their arguments and order, not by reading its code.

## Crash 2 and 3

Their card screens are their own `CardC`, in the warp room and the time twister (issue 0053). Their messages are not
listed yet. Crash 3's card code is in the hub's code module, so its waits are not in the resident executable's calls.
