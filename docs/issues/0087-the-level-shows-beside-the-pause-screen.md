---
id: "0087"
title: "The level shows at both sides of the pause screen in widescreen"
status: resolved
symptom: "in widescreen the pause screen of Crash 3 covers only the 4:3 middle and the level is seen beside it"
state_items: []
tags: [crash3,widescreen,pause,user-report]
created: 2026-12-29
updated: 2026-12-29
---

Same report as 0086 (2026-12-29). Crash 2's pause screen was seen to leave a thin black strip left and right of its panels at 16:9; check both.

## Cause and fix (2026-12-29)

The sides held the last whole picture of the level (issue 0060's `crash::holdPausedMargins`), so the pause screen stood in the middle of
a level. They are black now, the strips beside the panels included, in Crash 2 and 3 (`crash::blackPausedMargins`). Seen in Crash 3's warp room, Toad
Village and Orient Express. Crash 1 draws the level at full size behind its pause text.
