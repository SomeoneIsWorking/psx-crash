---
id: 44
title: Margin culling remains
status: open
symptom: "User report: the culling was not fixed (Crash Bandicoot, 16:9)"
state_items: S006
tags: crash1,widescreen,culling,user-report
created: 2026-11-21
updated: 2026-12-22
---

# 0044 — Margin culling remains

User, 2026-11-21, Fedora (feedback report `20261121-104821`, Crash Bandicoot): the culling was not fixed

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261121-104821` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Reproduced 2026-12-15 from the report's `repro.pad` (the state's GPU layout predates 2026-12-10 and does not
load): on `main` the replay reaches the reported frame (pad frame 1204, Crash on the crate, 12 fruit) and both margins
already hold the beach (Crash 1's world margins, 2026-12-09, issue 0030). The same level farther on (issue 0045's
recording, its third X press dropped because `main` skips the screen it answered) still showed two defects in the
margins at 16:9.

The guest-cull widening this report is about is issue 0030 (open).

## Where it stands (session transcripts, 2026-12-05)

Transcripts (2026-12-05): the report's build is `7042632-dirty+psxport-17d669a1` (15 November), which already carries the 14 November cull work (issue 0030), so unlike 0045 it is not the stale-binary report of issue 0046. The coordinator listed it open on 2026-11-24 and 2026-11-26 ("No culling fix. Open, outside the focus"); no fix has landed since. Stays open.

## Cause (2026-12-15)

`crash1::WorldMargins` handed its margin polygons to the retail world routine nearest first. The routine walks a list
from its last entry and links each polygon at the nearer of its own depth slot and the farthest slot the walk has
reached (`slt`/`beqz` at 0x800357E8), so a list must run farthest first, as the disc sort list does. Walked farthest
first, every polygon of a batch was linked in the farthest one's slot and the nearer ones drew first: the beach's
palm trunk covered the nearer sand dune in the right margin. Polygons past the list's slot base were dropped (their
slot would wrap to the front), which left the clear colour below the sky at both edges.

The sort list is not in depth order either: N. Sanity Beach's list opens with world 0's six polygons at depth 97-136,
the sky, which the clamp puts at the farthest slot reached. Depth order alone drew the sky's unlisted polygons over
the rocks.

## Fix

The drawer gives each margin polygon its slot itself: its depth's slot (the farthest slot past the slot base), no
nearer than where its world's listed polygons end in the retail walk over the sort list. Its packets are read in the
order the routine built them and linked before their slot's retail packets, farthest first.

Proof (16:9, ires 0, 3840x2160 sink, unpaced; `scratch/reports-1215/`): at pad frames 1000, 1300, 1600 and 2173 of the
beach the sand dune is in front of the palm trunk, the sky behind the rocks, and the right edge's clear colour is
filled (`ba2_1600.png`, `ba2_2173.png`, before above after); two runs of the build are pixel-identical at all four
frames. The 16:9 picture's centre 512 columns against a 4:3 run of the same frames differ in 0.08-0.10% of pixels,
speckle over textured surfaces; the drawer as it was differs by 0.07-0.13% at the same frames, so that speckle is not
the margins' order.

The order was fixed by `fix(render): Crash 1 margin polygons take the sort list's slots`.

Seen at 16:9 on 2026-12-22 (87f03f1, psxport ed4c3df2):
- Crash 3, N. Gin (`warp scene 0x05`): the moon and the sky end in ragged black edges inside both margins.
- Crash 1, N. Sanity Beach's start and its temple stairs: patches of the clear colour at the left edge. They are steady,
  unlike issue 0055's. Not traced: either the zone holds nothing there, or the drawer skipped a polygon with a corner
  behind or near the eye.
  The published v0.3.0 on a Mac (M2, 2026-12-23) shows them at N. Sanity Beach's start on both sides, the right one included.
