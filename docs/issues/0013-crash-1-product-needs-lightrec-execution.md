---
id: 13
title: Crash 1 product needs representative gameplay through Lightrec
status: resolved
symptom: The disc-backed product runs 400 frames and presents a picture, but the level's camera path never runs and no representative gameplay is reached
state_items: S011
tags: crash1,dynarec,lightrec,migration,product
created: 2026-09-04
updated: 2026-12-05
---

## Root cause

The static dispatcher and its corpus are gone. The native frame driver treated one finite Lightrec
execution budget as a complete display field, so a real run exited `BudgetExhausted` at `0x80013ADC`
inside the authenticated decompressor; it now resumes the exact returned guest PC across
positive-progress slices while preserving its CNT2 clock, and zero-progress exits are typed faults.

## Required resolution

Reach representative interactive gameplay on the authenticated `SCUS_949.00` image through psxport's
per-`Core` Lightrec executor, with Crash's native owners dispatching by complete image identity and
guest address, original calls bypassing only the current override, and every frame/host-work/interrupt
suspension an explicit executor exit. The product link audit continues to prove the gameplay binary
contains no explicit interpreter mode and no generated corpus.

Still open: the camera path does not run in a live unpaused level (issue 0024), so no gameplay state
is reached. After that, independent state/device comparison, override/original-call coverage,
executable-memory invalidation, and released-host qualification. The deleted static machinery must
not return.

Image admission is closed: psxport's `selectExecutableFile` checks size, PS-X EXE header words and
SHA-256 against `Crash1Catalog`'s identity (from `executable.json`) before `TitleSession::boot` maps
the file; `tests/catalog.cpp` pins the catalog to the manifest.

## The level-load display wait (fixed 2026-10-16)

`warp 3` and the cross press on the title menu aborted with `frame 2 reached an unexpected boundary at 0x80017328`.
Cause: `crash::FrameDriver::stepFrame` refused the VSync(0) in `FUN_800172E8` (swap, VSync, PutDispEnv, PutDrawEnv),
which the scene loader `FUN_80015B58` reaches through `FUN_800322CC` to upload its loading picture into both
buffers, two swaps per load inside the CoreLoop iteration. GpuUpdate then holds that picture for two frames through
`0x8005C54C`. The swap is now `FrameProgram::loadingSwap` (`runtime.native_frame.loading_swap`), a display wait
counted apart from GpuUpdate's two (`tests/frame_turn.cpp`). Real-window play check after `warp 3`: Crash stands in a
live level for 75 s.

Still open: independent state/device comparison, override/original-call coverage, executable-memory invalidation,
and released-host qualification. The deleted static machinery must not return.

## Resolution (2026-12-05)

Resolved: the symptom, no gameplay reached, is gone. Two causes, both fixed: the frame driver took one finite executor
budget for a whole field (now it resumes the returned guest PC across positive-progress slices), and it refused the
scene loader's loading swap (`649e6fa`, `FrameProgram::loadingSwap` at HEAD). Crash 1 has since played its attract demo
and live levels through `warp` (issue 0032's replays run in them). Lightrec itself was later replaced by psxport's own
executor. The general items listed as still open (device comparison, override coverage, invalidation, host
qualification) are not this symptom; file each as its own issue when one shows a defect.
