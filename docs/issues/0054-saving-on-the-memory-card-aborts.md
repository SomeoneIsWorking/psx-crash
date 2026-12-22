---
id: 54
title: "Saving on the memory card aborts"
status: open
symptom: "User report: the game closes when a save is written to the card"
state_items: S010,S011
tags: crash1,crash2,saves,crash,user-report
created: 2026-12-22
updated: 2026-12-22
---

# 0054 — Saving on the memory card aborts

User, 2026-12-21, Fedora (reports `20261221-155408`, the crash record, and `20261221-160027`, written from the title
picker right after it): saving crashes Crash 1.

The log ends `[crash-frame:error] frame 8693 reached an unexpected boundary at 0x8003B9AC with ra=0x8003B9AC` and the
frame driver's abort.

Cause: 0x8003B9AC is the return of a `VSync(20)` in `Card_PartWrite` (0x8003B8B8, crash-bandicoot-decomp
`src/main/engine/card.c`), which sits out 20 fields before and after it erases or creates the save file. The driver
accepts only `Gpu_Update`'s and the loading swap's waits. The card code has five such calls (60 or 20 fields: 0x8003AE64,
0x8003AE84, 0x8003B9A4, 0x8003B9C0, 0x8003BB38); Crash 2's has the same five (0x80034B44 to 0x800356D0).
