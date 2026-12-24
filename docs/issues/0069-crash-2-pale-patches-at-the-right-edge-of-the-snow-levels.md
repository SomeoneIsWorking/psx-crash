---
id: 69
title: "Crash 2: pale patches at the right edge of the snow levels at 16:9"
status: open
symptom: "At 16:9 white or pale flat patches stand at the right edge of the picture in scenes 0x15 and 0x18"
state_items: S006
tags: crash2,widescreen
created: 2026-12-24
updated: 2026-12-24
---

# 0069 — Crash 2: pale patches at the right edge of the snow levels at 16:9

Reported for `warp scene 0x15` and `0x18` at 16:9. Related: issue 0060 (levels whose picture ends inside the margins).

Looked at on 2026-12-24, 1920x1080, `aspect=1`:

- 0x15, about 4 seconds up the path from the start, and beside the mushrooms at `warp scene 0x15 1`: at the right edge, past the 4:3
  picture, a pale piece with a straight upright left side stands on the grass, its texture not that of the ground beside it
  (`scratch/edge-0069/s0x15_3.png`, `s0x15_spawn1.png`).
- Most of the pale areas there are the level's own snow: flat grey-white planes on trunks, stumps and ground, inside the 4:3
  picture too.
- 0x18: none in the start room, at its door, or in the passage at `warp scene 0x18 1`. The rest of the level was not looked at.

Not known: whether the pieces are parts of the world the original never showed, or polygons drawn wrongly. Next: name the polygons at
that place and compare them with the same ones once the camera has them inside the 4:3 picture.
