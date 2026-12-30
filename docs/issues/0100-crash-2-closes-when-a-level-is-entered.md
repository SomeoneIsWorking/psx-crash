---
id: "0100"
title: "Crash 2 closes when a level is entered"
status: resolved
symptom: "the game closes at once when a warp room door is entered, or freezes or closes shortly after"
state_items: [S008]
tags: [crash2,crash,regression,user-report]
created: 2026-12-31
updated: 2026-12-31
---

Source: psx-crash GitHub issue 8, 2026-12-31, after v0.4.1; Crash Dash and Air Crash are named.

## Cause and fix (2026-12-31)

Reproduced with the released packages by entering every level in turn: v0.4.1 died entering 0x0C, 0x13 and 0x1B, v0.4.0 entering 0x15, v0.3.11
entered all 30. Each time `EarlyFruit::retire` (0095, new in v0.4.0) killed a fruit of the level just left, whose script was gone. The early
fruit is taken out. The build without it enters all 30 levels at both spawn points, and plays on in each for 25 s, deaths included.
v0.3.11 was made GitHub's latest release until the fix.

The report's other points: 0101.
