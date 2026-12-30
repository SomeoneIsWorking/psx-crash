---
id: "0094"
title: "Crash 2: fruit counted out after a bonus stage flies in a bent line"
status: open
symptom: "Wumpa fruit going from the bonus counter to the main counter curves; the original's goes straight"
state_items: []
tags: [crash2,60fps,widescreen,hud,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

Suspects: the counter moved to the picture's edge while the fruit's path is computed for 4:3, or the in-betweens.
