---
id: 77
title: Black strips beside the pause screen's panels at 16:9
status: resolved
symptom: "Crash 2 and 3, paused at 16:9: thin black strips between the window and panels and the level at the sides"
state_items: S006
tags: crash2,crash3,widescreen,pause
created: 2026-12-26
updated: 2026-12-26
---

# 0077 — Black strips beside the pause screen's panels at 16:9

Cause: the game's own black covers (0x80016C58, Crash 3 0x80017834) leave 9 columns at the left and 11 at the right of its
panels, which a television hid. The held sides ended at the 4:3 edge, and were linked before the covers.

Fix: the sides are held after the covers (`HudQueue::pauseCover`), from the first covered picture on, and reach over those columns.
4:3 is as before.

Seen from the press to the level again: Crash 2 0x1E, Crash 3 0x15 and 0x0B; the level meets the panels on both sides.

Also looked at, no defect found: Crash 3's step back by a picture when pausing or resuming. Seven filmed pauses (0x0B, 0x1D, 0x0A,
0x15, pressed on different pictures) show each picture once and in order, in-betweens included.
