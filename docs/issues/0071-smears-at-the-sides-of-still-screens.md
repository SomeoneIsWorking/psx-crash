---
id: 71
title: "Smears at the sides of the Game Over screen (Crash 1) and of the race pause screen (Warped) at 16:9"
status: resolved
symptom: "At 16:9 moving pieces leave copies of themselves in the side strips while the middle of the picture is still"
state_items: S006
tags: crash1,crash3,widescreen
created: 2026-12-24
updated: 2026-12-25
---

# 0071 — Smears at the sides of still screens at 16:9

Seen in v0.3.7's Windows package, `aspect=1`:

- Crash 1's Game Over screen: Crash's gloves and the wooden sign repeat downwards in both side strips.
- Warped, Hog Ride, paused: the place number repeats diagonally in the left strip as it slides out.

## Causes

- Crash 1: `Gpu_Update` draws a black backdrop over the whole buffer, sides included, before each picture, unless the frame
  flags (`g_cur_lid_ro` 0x800618B0) have bit 0x80000. The game over screen sets it, as its wall covers the 4:3 screen, and no level
  scene does (flags read in all 43). The wall ends at the 4:3 edges, so nothing covered what the sign, Cortex and Crash drew
  beside it.
- Crash 2 and 3's pause: the sides are taken from the frame before (`crash::holdPausedMargins`), but they were linked under the last
  ordering table entry, where the HUD's texts are drawn. The race's place slides out past the 4:3 edge, was drawn over the held sides,
  and the next frame took it along.
- The same pause, wherever the held side is black (Tomb Wader, 2026-12-25): the side is a textured polygon, and the GPU does not draw
  a texel of value 0. The shrinking level behind showed through the black parts, and the next frame took it along as a staircase of
  floor pieces.

## Fix

- `crash1::clearMargins` adds a black, margins-only quad a side behind everything when that bit is set. The game's own
  picture is unchanged.
- The held sides are drawn after everything else in the table, so the sides stand still and the menu and the HUD end at the 4:3 edge.
- Black goes under each held side first.

Seen at 16:9: the game over screen from its start to 500 frames on, Hog Ride (`warp scene 0x15` in Crash 3) paused, held and
resumed; Crash 2's pause (`0x15`) and the game over screens of Crash 2 and 3 (`0x3B`) are clean too.
Tomb Wader (`warp scene 0x18` in Crash 3) from the pause to the level again is clean since 2026-12-25.
