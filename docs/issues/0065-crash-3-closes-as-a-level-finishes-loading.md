---
id: 65
title: Crash 3 closes by itself as a level finishes loading
status: resolved
symptom: the game stops after CONTINUE or a level load; the log ends with "one retail GpuUpdate waited more than its measured two times"
tags: crash3,crash,loading
state_items: S008, S010
created: 2026-12-23
updated: 2026-12-23
---

# 0065 — Crash 3 closes by itself as a level finishes loading

Player's crash report posted on RecompLauncher, 2026-12-23, Windows, v0.3.x: CONTINUE loads the newest save, and
seven seconds later the port aborts in the frame driver.

## Cause

`Nsf_WaitForPages` `0x80012EAC` draws the loading picture itself with `GpuUpdate(1)`, and ends when the loading frame
count goes to -1. After its last picture CoreLoop goes on to its own `GpuUpdate(0)` in the same pass. Each GpuUpdate
waits for up to two VBlanks. The frame driver counted the waits over the whole pass and stopped the game at the third,
which comes when the level's first picture is ready less than two fields after the last loading picture.

## Fix

The count starts again at each GpuUpdate's first wait (`FrameDriver::deliverDisplayWait`).

Reproduced 2026-12-24 with the released Windows packages under Wine. A debug warp loads without the loading picture; with
it on (`w32 800691FC 1` before `warp`, as a level's portal does), v0.3.3 closes on the first level, with the message and
guest addresses (pc 0x8004B2A8, ra 0x80016AB0) of both players' logs. v0.3.5 loads scenes 1 to 41 one after another that
way, and also with both waits forced (0x80016AA0 and 0x80016ACC as no-ops). Two players reported it on v0.3.3; the fix is
in v0.3.4.
