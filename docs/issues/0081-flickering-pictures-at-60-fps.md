---
id: 81
title: "Pictures flicker at 60 fps in places a player did not name"
status: resolved
symptom: "Player report: flickering graphics in the 60 fps mode, mostly Crash 2 and 3"
state_items: S007
tags: crash1,crash2,crash3,fps60,interpolation,user-report
created: 2026-12-27
updated: 2026-12-29
---

# 0081 - Pictures flicker at 60 fps in places a player did not name

The user, 2026-12-27, passing on the same YouTube comment as 0080. No place was named, so every level's in-betweens are to be
held against the two real pictures beside them.

## Causes and fixes (2026-12-29)

Each level a `warp scene` reaches was filmed for 110 ticks (a run, a jump, a spin, the HUD) and every in-between held against the two real pictures beside
it: 38 levels of Crash 1 (0x2D, 2E, 33, 34, 37 and 38 only as they open, without input), 34 of Crash 2 and 37 of Crash 3. Four causes, each filmed again after its fix:

- A jump off one foot is drawn mirrored (the scale's x turns negative), and the in-between at its start mixed a mirrored and an unmirrored
  pose into a squat neither has. All three games, on such jumps. Poses now pair only while the mirroring holds
  (`ReplayTracks::mirrors`, Crash 1's `PoseBlend::pairs`).
- Crash 1: a fruit picked up was drawn as large as half the picture for one in-between, as its place goes from one in the level to one on the
  screen. An object now pairs only while its projection holds (`ObjectLayout::projection`), in all three games.
- Crash 1: the disc's sort list drops a polygon the tick it leaves the picture, so while the camera moves black or sky showed along the
  picture's edge in every other picture (0x03, 0x11, 0x12, 0x14, 0x16). An in-between now draws what either tick lists (`ListedPolygons`).
- Crash 2 and 3: the logic later in the walk changes objects already drawn, so an in-between put the flash of the underwater start in front of
  Crash a tick early and lost his reflection in the ice (Crash 2 0x11). The replays now run from each object's record as its draw read it
  (`crash::ObjectWalk`), as Crash 1's do.

The other hits are quick things that really move: lightning, sparks, splinters, a club.

Left: in Crash 2's 0x07 the red glow at the guns shows only in the real pictures while firing. The shot is probably a new object each tick in
the slot of the last one, the cause fixed in 0097 (2026-12-30); 0x07 not filmed again.
