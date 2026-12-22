---
id: 54
title: "Saving on the memory card aborts"
status: resolved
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

## Fix (2026-12-22)

A guest `VSync(n)` with n over 1 from anywhere else is a pause inside the frame (`FrameDriver::Boundary::FieldPause`):
the driver delivers its fields and goes on from the call's return.

Shown hidden at 16:9 with psxport ed4c3df2:
- Crash 1, the report's own recorded session from boot: the player's build aborts in the save (frame 8638, 0x8003BB40,
  another of the five waits). The new build shows the slot screen, writes `BASCUS-94900` to the card, returns to the
  level and plays on. Loaded from the title menu with no autosave copy present, slot 1 reads "CRASH (2%)" and opens the
  map at Jungle Rollers.
- Crash 2, a blank card, the game's own save request (`func_8003649C`) called on the open card screen: the player's
  build aborts at 0x800356D8; the new build creates `BASCUS-94154`. The request was made without choosing a slot, so its
  records are empty: this shows the card write, not a player's save from the warp room.

Crash 3's card code is in the hub's module and was not run.
