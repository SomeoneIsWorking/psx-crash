---
id: 69
title: "Crash 2: pale patches at the right edge of the snow levels at 16:9"
status: resolved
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

## Cause

Two different things look alike:

- Flat patches without a texture, a defect. Before each picture `Gfx_EndFrame` fills the buffer in the zone's horizon colours: (131,89,85) over
  black in 0x18, (100,100,100) in 0x15. In 4:3 the level covers them. Where the world ends inside the margins they
  showed, or the level's sky did, which the 4:3 list leaves out there. Worst in 0x18 on the way through the first tunnel: flat
  pink over black on both sides.
- The pieces with an upright left side in 0x15 are the level's own polygons, named by the game's list and drawn as it draws them. The one
  beside the mushrooms is the snow-topped foot of the round tower: a few steps back it stands whole inside the 4:3 picture. The one
  on the grass has the texture of the ground piece that is inside the 4:3 picture a few frames earlier.

Not related to issue 0071.

## Fix

0x15 and 0x18 are in Crash 2's mirrored levels (`crash::mirrorEdges`, issue 0060), so such places show the level's mirror
image. In a mirrored level a sky the 4:3 list leaves out whole stays out of the margins, as in Crash 1. The other mirrored
scenes of Crash 2 and 3 (0x29; 0x04, 0x0E, 0x1C, 0x26, 0x28) look the same as before.

Where the game's list does name the sky (0x15, top left, just before the "?" crates) its salmon colour still shows at the edge: that is the
level's own sky. In 0x18's tunnel a small corner of the
horizon colour is left at the top edges in a few pictures. Only the first part of each level was looked at.
