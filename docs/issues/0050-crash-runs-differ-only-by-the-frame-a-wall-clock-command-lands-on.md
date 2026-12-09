---
id: 50
title: "Crash runs differ only by the frame a wall-clock command lands on"
status: resolved
symptom: the same binary reaches a different Crash 1 facing word (and Crash 2/3 position words) after `warp` from run to run
state_items: S016
tags: crash1,crash2,crash3,determinism,warp
created: 2026-12-09
updated: 2026-12-09
---

# 0050 — Crash runs differ only by the frame a wall-clock command lands on

Seen by the load-removal proof (`scratch/load/results.txt`, 7e944d8): facing flipped in 2 of 9 runs with
`PSXPORT_CRASH_LOAD_REMOVAL=0` and 5 of 9 with it on.

## Resolution (2026-12-09)

Not a guest or host leak. `scratch/load/drive2.py` pauses and warps after wall-clock sleeps; the logged pause frames
were 488, 597, 588 and 762, so each run warped from a different attract-mode state.

With the warp applied at a fixed host frame (`scratch/det/warp.py`: pause early, `step` to frame 2000, `warp`, `step` to
2500, `dumpram`), RAM is byte-identical, `scratch/det/matrix.txt`:

- Crash 1 scene 0x06, Crash 2 scene 0x15, Crash 3 scene 0x06: 5 of 5 runs identical for each of load removal off and on,
  and the two settings match each other.
- Crash 1 under `PSXPORT_EXEC_INTERPRET=1` equals the recompiler's hash.
- Direct boot, no warp, dumped at frame 600 (`PSXPORT_NATIVE_FRAMES`, `PSXPORT_RAMDUMP`): 3 of 3 identical.
- The pause frame itself (476 to 705) does not matter once the later steps are counted.
- Control: warping at frames 2000, 2013, 2057, 2101 gives four different RAM hashes, so the warp frame is the input.

A proof that compares RAM after `warp` must fix the warp's host frame with `pause` + `step N`, never a sleep.
Not checked: the picker's `pick` path, Crash 3's checkpoint request, Crash 2's hub.
