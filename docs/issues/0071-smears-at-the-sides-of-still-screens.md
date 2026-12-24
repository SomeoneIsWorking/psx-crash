---
id: 71
title: "Smears at the sides of the Game Over screen (Crash 1) and of the race pause screen (Warped) at 16:9"
status: open
symptom: "At 16:9 moving pieces leave copies of themselves in the side strips while the middle of the picture is still"
state_items: S006
tags: crash1,crash3,widescreen
created: 2026-12-24
updated: 2026-12-24
---

# 0071 — Smears at the sides of still screens at 16:9

Seen in v0.3.7's Windows package, `aspect=1`:

- Crash 1's Game Over screen: Crash's gloves and the wooden sign repeat downwards in both side strips.
- Warped, Hog Ride, paused: the place number repeats diagonally in the left strip as it slides out.

The likely cause, not checked: these screens clear or restore only the 4:3 picture each frame, so the strips
keep what was drawn there before.
