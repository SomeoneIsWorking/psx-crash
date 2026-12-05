---
id: 44
title: Culling not fixed
status: open
symptom: "User report: the culling was not fixed (Crash Bandicoot, 16:9)"
state_items: S006
tags: crash1,widescreen,culling,user-report
created: 2026-11-21
updated: 2026-12-05
---

# 0044 — Culling not fixed

User, 2026-11-21, Fedora (feedback report `20261121-104821-no-culling-fix`, Crash Bandicoot): that the culling was not fixed

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261121-104821-no-culling-fix` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

The guest-cull widening this report is about is issue 0030 (open).

## Where it stands (session transcripts, 2026-12-05)

Transcripts (2026-12-05): the report's build is `7042632-dirty+psxport-17d669a1` (15 November), which already carries the 14 November cull work (issue 0030), so unlike 0045 it is not the stale-binary report of issue 0046. The coordinator listed it open on 2026-11-24 and 2026-11-26 ("No culling fix. Open, outside the focus"); no fix has landed since. Stays open.
