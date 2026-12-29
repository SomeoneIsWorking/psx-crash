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

## Crash 1 (not started)

- Its HUD has no counter and no box. It needs an object of its own with a turning box, from the crate's model on the disc, that comes
  and goes with the HUD. The count and total are the ones behind the box screen at the level's end; their words are still to be found.
