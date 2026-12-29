---
id: 91
title: "Geometry faults at the sides of the wide picture"
status: open
symptom: "Player report: a few bugs that look like geometry, mostly in the space the wide picture adds"
state_items: S006, S007
tags: crash1,crash2,crash3,widescreen,user-report
created: 2026-12-29
updated: 2026-12-29
---

# 0091 - Geometry faults at the sides of the wide picture

A player of v0.3.11 on RecompLauncher (243020, 2026-12-29; Windows 11, NVIDIA), who is very happy with it otherwise. Neither the game nor a
level is named, and there is no log. They also wish for up to 120 pictures a second: psxport plan 0257.

## What is known already

- Fixed after v0.3.11 (106e858): in Crash 1 a strip along the picture's edge was missing in every other picture while the camera moved (0x03,
  0x11, 0x12, 0x14, 0x16; issue 0081). It fits the report best.
- Written, not yet seen: eleven Crash 2 levels lack their sides on bonus and side paths (0082).
- Known and open (0060): the lava of Crash 3's 0x21 ends beside the start, N. Gin's sky has a hole, a black corner in Crash 3's opening, and the
  mirrored edges repeat what stands near them.
- 0088 to 0090 are about other things.

## To do

Once builds may start: one scan of the sides of every level of the three games on main, moving and at rest, for black or missing pieces, pieces that
come and go, and pieces in front of what they should be behind. If it shows nothing past the list above, ask the player which level.
The player is answered when a released version carries the fix.
