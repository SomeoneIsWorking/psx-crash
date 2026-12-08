---
id: 47
title: A loaded save state runs CNT2 on the previous session's clock
status: resolved
symptom: the same save state, loaded twice and stepped the same 300 ticks with no input, reaches different guest RAM
state_items: S007,S010
tags: crash1,crash2,crash3,savestate,frame-loop
created: 2026-12-09
updated: 2026-12-09
---

# 0047 — A loaded save state runs CNT2 on the previous session's clock

Reproduce: Crash 3 `warp 5`, `state save`; in two new sessions `pick crash3`, wait, `pause`, `state load`, `step 300`,
`dumpram`. The two dumps differed in about 24,000 words: the frame counter 0x80069034 by one or two ticks and CNT2's
tick word 0x8003AE8C by thousands, with the VBlank counter equal.

Cause: `crash::FrameDriver` keeps the CNT2 callback schedule (`nextRootCounterTick_`, the period `SetRCnt` set, whether
it runs) and the frame's resume point outside guest RAM, and no Crash title declared a save-state section, so a load
kept the schedule of whatever the session had run before it; the callbacks then fired early or late against the
restored guest clock.

Fix: `crash::FrameState` (`game/frame/frame_state.*`), the `crash.frame` section every Crash title's
`Runtime::nativeState` returns, saves the driver's `Clock` and restores it after the machine sections.

Proof (state re-saved with the section): Crash 3 `warp 5` and Crash 1 `warp 3`, each loaded four times and stepped 300
ticks (twice with fps60 off, twice on), give one RAM and scratchpad digest per title; with right, left and down held
over the 300 ticks, off and on match again (`scratch/lerp/evidence.txt`).
