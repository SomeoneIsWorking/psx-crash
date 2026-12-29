---
id: 91
title: "Geometry faults at the sides of the wide picture"
status: open
symptom: "Player report: a few bugs that look like geometry, mostly in the space the wide picture adds"
state_items: S006, S007
tags: crash1,crash2,crash3,widescreen,user-report
created: 2026-12-29
updated: 2026-12-30
---

# 0091 - Geometry faults at the sides of the wide picture

A player of v0.3.11 on RecompLauncher (243020, 2026-12-29; Windows 11, NVIDIA), who is very happy with it otherwise. Neither the game nor a
level is named, and there is no log. They also wish for up to 120 pictures a second: psxport plan 0257.

## What is known already

- Fixed after v0.3.11 (106e858): in Crash 1 a strip along the picture's edge was missing in every other picture while the camera moved (0x03,
  0x11, 0x12, 0x14, 0x16; issue 0081). It fits the report best.
- Fixed after v0.3.11 (7a7695f): eleven Crash 2 levels lacked their sides on bonus and side paths (0082).
- Known and open (0060): the lava of Crash 3's 0x21 ends beside the start, N. Gin's sky has a hole, a black corner in Crash 3's opening, and the
  mirrored edges repeat what stands near them.
- 0088 to 0090 are about other things.

## Found and fixed on 2026-12-30

The sides of the levels of the three games were looked at where the level opens and at up to six spots in it, at rest and in motion.

- Crash 3's plane levels (0x13, 0x17, 0x1F): holes with the sky's colour opened in the picture's lower corners in low flight, now and then further in.
  `Gfx_DrawTerrain` projects each corner of its cells by itself, so a cell with a corner at or behind the camera, or one larger than a packet can
  name, is missing. The wide picture sees those cells far more often. `crash3::fillNearGround` draws them cut to the picture.
- Crash 3's motorcycle levels (0x14, 0x15, 0x20, 0x25): loose pieces of road and ground beside the picture, cut off at the 4:3 edge; the warp room
  (0x02): flickering blocks in the lower corners. Both are polygons the 4:3 list leaves out that reach into its picture; the margins of these
  levels now hold only what the list names (`Title::listedOnly`).
- Crash 2's space chase (0x07): a ring flown through lost its outer part for a moment. The margins of a `listedOnly` level now also hold what goes on
  from a listed polygon past the edge.

## Left

- The warp room (0x02): a faint blue glow at the lower right still begins at the 4:3 edge.
- Crash 1's game over screen: its stone wall stops short of both edges and the black strips sway. It is a zone of the map's level (0x19, `0b_pZ`).
  Mirroring its edges when `g_cur_zone_ptr` names that zone (id `0x005FCCFB`) changed nothing on 2026-12-30; why was not looked into.
- Crash 2's opening beach (0x29): a small black wedge at the left for a few ticks at one spot, where neither the level nor its mirror image has
  anything.
- Not reached: several Crash 2 levels past their second or third spot (the restart waits there for a part of the level that is not loaded). What only
  shows while a level is played through is left to play.
- 0060's list.

The player is answered when a released version carries the fix.
