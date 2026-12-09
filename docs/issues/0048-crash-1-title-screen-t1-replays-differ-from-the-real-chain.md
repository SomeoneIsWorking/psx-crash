---
id: 48
title: "Crash 1: on the title screen some t = 1 replays differ from the real chain"
status: resolved
symptom: a replay with nothing blended links words that are not the real draw's in about 6 of every 70 title-screen ticks
state_items: S007
tags: crash1,fps60,interpolation
created: 2026-12-09
updated: 2026-12-09
---

# 0048 — Crash 1: on the title screen some t = 1 replays differ from the real chain

Reproduce: `pick crash1`, wait 20 s on the title screen (scene 0x19 before any menu input), unpaced ires 0 fps60, with a
temporary probe in `ReplayFrame::beforeDraw` that replays the section once at t = 1 and compares the chain it links
with the real chain at the record's seal. In a 70-tick cycle the same six frames differ every time (fields 3417, 3437,
3485, 3487, 3523, 3555, then +140): vertex colours of `Gte_RTransformWorldsLightning` 0x80036340 polygons
(`30001834` real, `30001024` replay), a host-written packet's colour (`34313131` real, `34515151` replay), and a
`Gte_RTransformSprite` 0x8003A76C sprite's x (`0x1E` real, `0xD6` replay); one frame of the cycle links 455 packets
for real and 384 in the replay.

The map (`warp 19`, scene 0x19 after the title) matches in every frame, and so do levels (S007). Not yet traced: what
the title's draw reads that the real frame and its replay see differently. Its in-betweens in those frames are not
halfway until it is.

## Resolution (2026-12-09)

Retraced on `main` (8e0f770) with the same probe, direct boot, unpaced ires 0 fps60 sink 3840x2160. At 4:3 the title
screen (scenes 0x19 and 0x38) already matched; the differing frames were the attract demos (scenes 0xC, 0x12, 0xE),
553 of 7790. At 16:9 the run aborted on the first frame of scene 0x38 (`host-packets` at field 3126). Two causes:

- `Gpu_Update` clears the table it just built without walking it while a load holds the swap
  (`g_ns_load_done_flag`), so `crash1::WorldMargins`' packets in it outlived its links. `Gpu_RResetOT` now discards
  the table's host packets (`HostPackets::discard`) before the clear.
- `Gool_UpdateObjects` runs each object's logic and then its draw, so the logic later in the walk changes objects
  already drawn: an event sent to Crash rewrites his light block (+0x30..+0x46), a spawned object lands earlier in a
  list than the walk met it, a child link changes. The replay sampled and drew from the walk's end. `crash1::ObjectWalk`
  records each real draw (`Gool_ObjectTransform`) with the object's record as the draw read it; the sample and the
  replays run inside a `GuestRedraw` with those records put back (tree links +0x60..+0x6F as the walk left them), and
  a replay's `Gool_ObjectHandleTraverseTreePreorder` over `GOOL_UpdateObject` draws the objects that list drew, in the
  real order.

After, 16:9: 8990 of 8990 frames of a 9000-frame boot (title, intro, three attract demos) and 5405 of 5405 through
`warp scene 0x03`, `0x19`, `0x06` match. Guest RAM after 2600 frames is identical with fps60 off and on; two runs'
title-screen presents are pixel-identical; Crash's nose on the title screen sits 0.37 to 0.62 of the way between its
neighbours over six in-betweens (a centroid of a pose that deforms). The probe ignores the unused high half of a
textured polygon's last texcoord words, which the margin batches leave as stale buffer bytes. Evidence:
`scratch/replay48/evidence.txt`, `title_seq.png`, `title_crash_crops.png`.

Open: an object drawn twice in one walk (seen only on a scene's first frame) is put back as its later draw read it.
