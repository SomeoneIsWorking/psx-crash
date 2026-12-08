---
id: 49
title: "Crash 1: a pit fall after warp 3 never respawns"
status: open
symptom: Crash falls out of scene 0x6 and the level keeps running without him for 1,500 ticks; no death, no restart
state_items: S011
tags: crash1,warp
created: 2026-12-09
updated: 2026-12-09
---

# 0049 — Crash 1: a pit fall after warp 3 never respawns

Reproduce: `pick crash1`, `warp 3` (scene 0x6), wait 30 s, `state save`; load it, hold right 120 ticks, left 120 ticks
(Crash walks off the first platform), release, step 1,500 ticks. The player record's y reaches -13,150,602 and keeps
falling; `Level_Restart` 0x80026650 is never called and the scene shows the platforms with no Crash
(`scratch/lerp/c1_pit_fall.png`). Seen on a level entered through `warp`; not checked on one
entered from the map. Not traced.
