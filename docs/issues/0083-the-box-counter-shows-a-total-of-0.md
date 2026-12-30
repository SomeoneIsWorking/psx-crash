---
id: 83
title: "The box counter counts toward a total of 0"
status: resolved
symptom: "Player report: in a level whose box gem is already collected the counter shows and counts, as 5/0"
state_items: S007
tags: crash3,hud,user-report
created: 2026-12-27
updated: 2026-12-29
---

# 0083 - The box counter counts toward a total of 0

GitHub issue 6, passed on by the user on 2026-12-27: with the level's box gem collected the counter still shows and counts broken
boxes toward 0. The player expects none there. The attached video was not opened.

## Cause and fix (2026-12-29)

The original does it, in one place: Crash 2's Turtle Woods. The counter's script (`DispC` state 28) puts 0 into the level's total when the
box gem is held, the blue gem is not and a box is broken, since the blue gem wants none broken. The word is no longer changed
(`boxTotalCode` in Crash 2's facts), so the end counts toward the level's own total. Crash 3's counter only shows with a total.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
