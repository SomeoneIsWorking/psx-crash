---
id: 3
title: "Players see saves, not memory cards"
status: in-progress
state_items: S019
created: 2026-12-22
---

# 0003 — Players see saves, not memory cards

The rules are psxport `docs/plans/0245-fewer-memory-card-screens.md`. The
card file and its format stay, and saving by hand stays.

## Crash 1 (done)

The card screens are `CardC` (crash-bandicoot-decomp `src/gool/CardC.gool`), their words in its text table at 0x8D0,
over the `Card_` state machine (`src/main/engine/card.c`) through GOOL's `memcard-op` (`Card_Control` 0x8003D4EC).
`crash1::SaveScreens` changes the executable as the game opens it.

| retail | state | now |
|---|---|---|
| LOOKING FOR MEMORY CARD, CHECKING FORMAT, READING CARD DIRECTORY | 4-6, 18, 19, 23 | say nothing; they are over in a few frames |
| SELECT A SAVE OPTION: SHOW PASSWORD, PICK A NEW SLOT OR CARD, UPDATE SAVED GAME | 28 | passed by, to the save list; UPDATE SAVED GAME wrote over the last save without asking |
| SELECT GAME TO LOAD | 7 | stays, opened on the last save |
| SELECT SLOT FOR SAVED GAME, with PASSWORD | 24 | stays, opened on the first free place, or where it was left when the question is answered NO |
| THAT SLOT IS ALREADY IN USE, OVERWRITE IT? NO / YES | 25 | stays: THAT SLOT HAS A SAVED GAME, OVERWRITE IT?, on NO |
| READING, SAVING | 8, 26 | LOADING, SAVING |
| AN ERROR OCCURRED, TRY AGAIN | 9, 27, 30 | SAVED GAME ERROR, TRY AGAIN (seen with a damaged save) |
| INSERT MEMORY CARD, INSERT ANOTHER CARD, the format question | 4, 18, 20-22 | words about saved games; not reached: psxport formats its card file and always has one |
| MEMORY CARD on the password screen | 35, 37 | SAVED GAMES |

A save of a new place, the question answered NO (the card file unchanged) and YES (written), a load, a damaged save
and an empty list were each played hidden through the debug server on 2026-12-23.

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
