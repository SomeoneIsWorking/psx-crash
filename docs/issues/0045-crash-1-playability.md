---
id: 45
title: Crash 1 playability
status: resolved
symptom: "User report: Crash is unplayable"
state_items:
tags: crash1,user-report
created: 2026-12-03
updated: 2026-12-15
---

# 0045 — Crash 1 playability

User, 2026-12-03, Fedora (feedback report `20261203-200917`, Crash Bandicoot): Crash is unplayable, and fullscreen cannot be turned on

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-200917` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Note (2026-12-05): this report was made on the stale 13 November binary the shortcut launched (issue 0046), not on what
`main` held that day; it has to be reproduced on the current build.

## Where it stands (session transcripts, 2026-12-05)

Transcripts (2026-12-05): no user remark after the report and no reproduction on a current build. Its fullscreen half is issue 0046 (resolved by 7355d44, waiting on the user's check); "unplayable" stays open until reproduced on `main`.

## What the report shows (2026-12-15)

The marked area and every present of `motion.png` (the last second) show Crash idle by the crabs of N. Sanity Beach
with his torso and legs missing (head, one arm and tail drawn) and the crate below the crab cut in half. `psx.png`,
the GPU device render of the same ordering table, is torn the same way, so the guest's own table lacked those
polygons: the real frames, not in-betweens (that build, `7f731c8` of 13 November, had no Crash 1 in-betweens; they came
on 15 November) and not a full primitive buffer (the shown context's buffer held 0xD878 of 0x16000 bytes, read from
the report's RAM). That build ran the guest on Lightrec, which psxport removed on 16 November.

## On `main` (2026-12-15)

The state does not load (its GPU layout predates 2026-12-10). The report's `repro.pad` from boot replays to the same
place once its third X press (pad frame 776) is made neutral: `main` skips one screen that build showed, so that
press landed in the level and made Crash jump. 4:3, ires 0, fps60, 3840x2160 sink, unpaced:

- Crash and the crates are whole in every present, real and in-between, through the crab section (pad frames
  2120-2174, 110 presents; `scratch/reports-1215/unp_b2.png`, `unp_b2_crash.png`).
- `[playcheck] cadence:` 0.50 logic ticks per 60 Hz vblank on 4,333 of 4,370 vblanks (Crash 1's logic runs at
  30 Hz; every vblank between two ticks is an in-between); the rest are the boot and load holds.
- `[perf] cpu frame` p50 59.2 M, p99 69.2 M instructions per logic frame (game logic 29.4 M, replay 25.4 M); GPU
  p50 279 draws per present.

Nothing on `main` reproduces "unplayable": the torn models were that build's guest output and do not occur now.
Fullscreen is issue 0046.

Status: resolved; it does not reproduce on `main`.
