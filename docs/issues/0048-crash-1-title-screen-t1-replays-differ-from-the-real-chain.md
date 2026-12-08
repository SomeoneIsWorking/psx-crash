---
id: 48
title: "Crash 1: on the title screen some t = 1 replays differ from the real chain"
status: open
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
