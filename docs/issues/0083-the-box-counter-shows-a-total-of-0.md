---
id: 83
title: "The box counter counts toward a total of 0"
status: open
symptom: "Player report: in a level whose box gem is already collected the counter shows and counts, as 5/0"
state_items: S007
tags: crash3,hud,user-report
created: 2026-12-27
updated: 2026-12-27
---

# 0083 - The box counter counts toward a total of 0

GitHub issue 6, passed on by the user on 2026-12-27: with the level's box gem collected the counter still shows and counts broken
boxes toward 0. The player expects none there. The attached video was not opened.

To find: which games and levels do it (gem collected, levels without boxes, bonus and death routes, time trial), and whether the
unmodified original does. If it does, Vanilla keeps it and Revamped mends it; if only the port does, it is mended for all.

## Where it stands (stopped on 2026-12-27 at the user's word)

Not started. Known: Crash 3's counter is `DispC` (0x4E938CCD) subtype 22, and 15 in the bottom row (crash3-decomp
`docs/notes/hud.md`); in Toad Village on a new game it shows 0/42. Next: find where its script reads the total and whether the collected
gem clears it, with `gool_lisp.py` on `DispC`; then run it with the gem's bit set, in the port and in the unmodified original.

Another player on GitHub says the original does the same (2026-12-29); still to be checked.
