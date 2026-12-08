---
id: 49
title: "Crash 1: a pit fall after warp 3 never respawns"
status: resolved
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

## Resolution (2026-12-09)

Not reproducible on `main` after 0047 (b9569ee): the report was taken on a checkout without it, whose loaded states ran
CNT2 on the previous session's clock. On current code, three ways (`scratch/crash1ws/`): `warp 3` then hold left; the
same after 1,800 ticks; and from a saved `warp 3` state loaded by `PSXPORT_LOAD_STATE` with the issue's right-then-left
walk. Each falls, dies and respawns (the life counter shows in `fm.png`) and logs `Level_Restart` as
`[cut] declared: checkpoint camera` then `declared=true`, 3 to 4 times in 1,500 ticks, so S007's cut fires. The warp
itself leaves no death or checkpoint state unset (it writes only the scene request). Not run on the old revision.
