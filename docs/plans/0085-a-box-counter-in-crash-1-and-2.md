---
id: 0085
title: A box counter in Crash 1 and 2
status: in-progress
created: 2026-12-27
---

# 0085: A box counter in Crash 1 and 2

A player asked for it on YouTube; approved by the user on 2026-12-27. Like Crash 3's counter, as an option.

- Broken boxes out of the level's total, in the game's own HUD style and letters, with a box picture made from the player's disc
  at run time. It comes and goes with the rest of the HUD, stands at the side of a wide picture and is right at 60 fps.
- The count and the total are the game's own, those that decide the gem or the end screen. The bonus round's boxes, gem paths,
  deaths and checkpoints agree with that end screen in every level of both games. No table by hand.
- Shown only in a level where it means something, never "n/0" (issue 0083).
- Off in Vanilla and on in Revamped once the presets exist (psxport plan 0311). Until then a row in the options, off by default.
- Frames of the look in each game go to the user's coordinator before it is tested over all levels.

## Found so far (2026-12-27, nothing built)

- Crash 2 has a crate counter already: `DispC` subtype 22, a turning box and the number of broken boxes without a total, shown when the
  HUD is called up. Only the total is missing there. Crash 3 shows both (0/42) with the same object, so its layout is the model.
- Crash 1's HUD has no crate counter in its notes (crash-bandicoot-decomp `docs/notes/hud.md`), so its box needs a model from the disc.
- To find first in each game: the words the end screen compares for the box gem.

## Crash 2 (2026-12-29)

- `crash::BoxCounter`: the row "Box counter" of the port's menu, "Broken" (default) or "Broken / total". The total is GOOL global 148, the one
  the level's end holds the broken boxes against. Nothing is added where it is 0, so no "n/0".
- Crash 3's own layout: the total at half size, a little lower. Crash 2's text commands size one letter each, so each digit has its own.
- Left: the user's word on the look, then the levels.

## Crash 1 (built 2026-12-31)

- Its HUD has no counter and no box. It needs an object of its own with a turning box, from the crate's model on the disc, that comes
  and goes with the HUD.
- Broken boxes: GOOL global 62 (24.8; the globals start at `0x8006188C`, and the decomp's `g_box_count` is another word), counted by `BoxsC`. Beating the level copies it to global 70, and the level's id
  to global 71 (`WillC`).
- The total is in no word while a level runs: `GamOC` state 14, the box screen, holds it as code, a chain of "this level's id, then
  this many boxes" that sets its field 5. Equal to global 70 gives the gem; otherwise the missing boxes fall on Crash.
- So the port reads that chain once from the `GamOC` entry on the player's disc (`panel/level_file.*` reads a level's file) and keeps
  the totals by level id. A level the chain does not name has no total and shows no counter.
- Built: `crash1::BoxTotals` reads that chain (27 levels), `crash1::BoxHud` makes a third counter of the HUD's own script (`DispC`)
  between turns, with the first frame of the boxes' model, turning and lit. The row "Box counter", Off by default.
- It comes with the HUD and by itself when a box breaks; a break while it shows renews its time.
- Seen in three levels, N. Sanity Beach among them: 16:9 and 4:3, two-digit counts, the slide at 60 fps, a quick load, the option
  switched off and on in a level.
- Counts checked in the running game: a death in N. Sanity Beach brings the crates back and the count to 0; a bonus round's level has no
  total and shows no counter; the box screen says "missed 2 boxes" at 47 of 49, "missed 1 box" at 23 of 24 (scene 0x29), "Perfect" at 49 and 24.
- From the decomp, not played: a return to a checkpoint or from a bonus round sets the count to the saved one, less the checkpoint's own box
  (`Level_Restart`). The counter shows that same word, and the level's end copies it.
- Left: the user's word on the look.
