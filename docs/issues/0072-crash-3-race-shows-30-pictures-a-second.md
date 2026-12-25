---
id: 72
title: "Crash 3: the motorbike race shows 30 pictures a second with 60 fps on"
status: resolved
symptom: "In the motorbike race every second picture repeats the one before it although 60 fps is on"
state_items: S007
tags: crash3,fps60,interpolation
created: 2026-12-25
updated: 2026-12-25
---

# 0072 — Crash 3: the motorbike race shows 30 pictures a second with 60 fps on

Seen in the trailer take `c3-wide` (`warp scene 0x15`, `tools/trailer.py`): of its 330 pictures 165 were the one before again.

## Cause

`crash::DrawSection::draw` returned nothing while `g_FrameFlags` (0x80068F1C) had 0x40000000, so each interval was shown as drawn. Read in
the running game after a warp to every scene of the warp list but 0x28 to 0x2A, 0x3A and 0x3B: the flag is set, from GOOL global 4, in the
four motorcycle levels (0x14, 0x15, 0x20, 0x25), the three plane levels (0x13, 0x17, 0x1F) and N. Gin's fight (0x05), and in no other. With
it `Sys_MainLoop` runs `Obj_UpdateAll` before the world, and an object's camera message makes the view inside that walk
(crash3-decomp `docs/notes/frame-loop.md`, The other order). Crash 1 and 2 have no such branch.

## Fix

- With the flag set the replay makes the view from the blended camera, then runs the loop's own stretches round `Obj_UpdateAll` in that order
  (`ObjectsFirst` in `game/replay/replay_facts.h`). `Cam_Update` does not run in a replay, so the camera is blended once.
- `crash::ViewEntry` also keeps the places of the two objects that light the glow levels: the view reads them before their logic has moved them,
  so a replay lit the night race (0x25) a tick ahead. This corrects 0x24 (not a vehicle level) too.
- Crash 3's streaks take their scroll from `g_StreakScroll` as Crash 2's do; they stepped a tick ahead in 0x17.

## Checked

A temporary probe replayed each tick at t = 1 and compared the packets with the real frame's, about 400 frames a scene. Past a level's
first one or two frames:

| scenes | equal to the real frame |
|---|---|
| 0x14, 0x15, 0x20, 0x25 | all; one frame of each of the first three has the same packets in another order (0x25 before the lamps: 145 of 395 differed) |
| 0x13 | all |
| 0x17, 0x1F | all but one 7-pixel line, issue 0073 |
| 0x05 | all but the texture step of two polygons, issue 0074 |

`c3-wide` filmed again: 1 still picture of 330 (the first) for 165; the steps of the roadside by `film_motion.py` are
-5.0 -4.4 -4.8 -5.0 for 0.0 -9.1 0.0 -9.9, and the cars and the rider move on every picture as well. The real pictures are the
old ones and the race ends at the same place. The night race and the three plane levels: 1 still picture of 180 each, for 90 (0x25) and 89 (0x17).
Takes of Crash 1 (0x09), Crash 2 (0x1E), the tiger (0x11) and the jet ski (0x0D) are the same picture for picture as before the change.
