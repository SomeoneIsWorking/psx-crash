---
id: 72
title: "Crash 3: the motorbike race shows 30 pictures a second with 60 fps on"
status: open
symptom: "In the motorbike race every second picture repeats the one before it although 60 fps is on"
state_items: S007
tags: crash3,fps60,interpolation
created: 2026-12-25
updated: 2026-12-25
---

# 0072 — Crash 3: the motorbike race shows 30 pictures a second with 60 fps on

Seen in the trailer take `c3-wide` (`warp scene 0x15`, `tools/trailer.py`): the horizontal steps of a box of the picture,
by phase correlation, are 0.0 -3.1 0.0 -3.7 0.0 -3.8.

## Read so far

- `crash::DrawSection::draw` returns nothing while `g_FrameFlags` (0x80068F1C) has 0x40000000, so the interval is shown as
  drawn. That this flag is set in scene 0x15 is the suspected cause; it has not been read in a run yet.
- With the flag, `Sys_MainLoop` skips its `Cam_Update` and `Gfx_UpdateView` (0x80011A44, 0x80011A4C). From 0x80011A5C it
  resets the ordering table when flags bit 0 is clear and calls `Obj_UpdateAll` at 0x80011A80; the world, the scene
  effects, `Sys_BeforeDrawObjects`, `Gfx_DrawObjects` and the end of frame follow as usual.
- The view is then made inside the object walk: the camera message function 0x80027D6C, given message 0xB00, runs
  `Cam_Update` and `Gfx_UpdateView` at once (unless 0x80068F3C is above 0x100). GOOL sends it through 0x80037A00.
  Objects the walk reaches before the sender are placed with the tick before's view in memory, later ones with the new.
- The flag's word is reset each frame from 0x80068F08, which is GOOL global 4 (the table starts at 0x80068EF8). No
  executable code found sets 0x40000000, so the levels' scripts probably do.
- Crash 1's `CORE_Loop` and Crash 2's `Sys_MainLoop` have no such branch (decomp sources): only Crash 3 can take it.

## Unfinished fix

`scratch/race60/fix.patch` (on this PC, git-ignored; never built or run): with the flag set, the replay calls
`Gfx_UpdateView` on the blended camera, runs `Sys_MainLoop` from 0x80011A20 to `Obj_UpdateAll`, the walk with object logic off,
then from 0x80011A88 to `Sys_BeforeDrawObjects`. `Cam_Update` does not run in the replay, so the view cannot follow the
blended objects. `scratch/race60/t1-probe.patch` is a temporary probe (`PSXPORT_DEBUG=t1probe`): it replays each tick at
t = 1, compares the chain with the real one, and logs the scene and the flags. It is not to be committed.

## Next

1. Apply both patches, build, and warp through every Crash 3 scene with the probe on: its lines name the scenes with the
   flag. Scripts can set it later in a level too, so also look for writes of GOOL global 4 (op 0x20).
2. If t = 1 differs, the objects before the camera's sender need the tick before's view: record the place in the walk where
   `Gfx_UpdateView` ran and make the view there.
3. Film the race and check that the figure and the background both move on every picture, then the plane, jet-ski and tiger
   levels and one level each of Crash 1 and Crash 2.
4. `kReplay.streakScroll` is empty for Crash 3, but `Gfx_UpdateView` steps words of Crash 2's shape at 0x80067714 while scene
   flag 0x10 is set: check whether those streaks step wrongly in the in-betweens.
