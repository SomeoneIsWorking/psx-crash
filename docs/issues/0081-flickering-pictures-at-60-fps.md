---
id: 81
title: "Pictures flicker at 60 fps in places a player did not name"
status: open
symptom: "Player report: flickering graphics in the 60 fps mode, mostly Crash 2 and 3"
state_items: S007
tags: crash1,crash2,crash3,fps60,interpolation,user-report
created: 2026-12-27
updated: 2026-12-27
---

# 0081 - Pictures flicker at 60 fps in places a player did not name

The user, 2026-12-27, passing on the same YouTube comment as 0080. No place was named, so every level's in-betweens are to be
held against the two real pictures beside them.

## Where it stands (stopped on 2026-12-27 at the user's word)

- 0080 is one such flicker, found and mended for every object that was hidden the tick before, not only the HUD.
- The scan over all levels was not run. It was tried on two places of Crash 3 only, 110 in-betweens each of standing, running, jumping,
  spinning and calling the HUD: 0x0B and N. Gin (0x05). Nothing is known about other levels, nor about Crash 1 and 2.
- The 0x05 run mixed up which pictures are in-betweens, so its hits say nothing. The 0x0B run gave five of 110, not looked into. The largest
  is a butterfly at the right of the path, larger in one in-between than in both pictures beside it; the others are small and
  stand on moving parts.

## The tool

Branch `in-between-scan`, `tools/in_between_scan/` (not on main, unfinished): `detect.py` flags what an in-between has and neither real
picture has within 9 pixels, and the reverse. It finds 0080 in the old build and nothing in the mended one. `scan.py` takes it over
`warp scene` and `spawn`, writes `hits.jsonl` and a strip of three pictures per hit.

Next:

1. `scan.py` hung after 0x0B. `quiet()` waits for the pictures to stop coming while the game is paused, the likely place.
   Repeats of the last picture arrive at each pause and must not count, or in-betweens and real pictures swap.
2. Run it over all levels and spawns of the three games, count levels and pictures, and sort the hits by cause.
3. Two causes to look for: an object changed by another object's logic after its own draw in the same walk (`crash1::ObjectWalk` replays
   the record as its draw read it, `crash::ObjectWalk` for Crash 2 and 3 does not; by Crash 2's code the draw steps read only +0xA8 and
   +0x118 of the object after the walk), and poses (0078).
