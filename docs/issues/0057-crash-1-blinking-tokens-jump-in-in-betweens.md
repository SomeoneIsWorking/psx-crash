---
id: 57
title: "Crash 1 blinking tokens jump in in-betweens"
status: resolved
symptom: "User report: positional flicker; the bonus tokens at the top of the screen"
state_items: S007
tags: crash1,fps60,interpolation,flicker,user-report
created: 2026-12-22
updated: 2026-12-22
---

# 0057 — Crash 1 blinking tokens jump in in-betweens

User, 2026-12-21, Fedora (report `20261221-155924`): positional flicker, marked on the row of bonus tokens.

The last second shows the second of three tokens blinking, three logic ticks on and three off. In the one present
between two such states it is drawn to the right of the third token instead: halfway between its place and where it is
kept while off.

Cause: `DispC` state 13 hides a token by adding 0x12C00 to its x and shows it by taking that off again, three frames
each. The replay blended the step like a move.

## Fix (2026-12-22)

An x that changes by exactly the title's blink step takes the newer value (`TrackFacts::blinkStep`). Shown hidden on the
report's recorded session: over the last 36 presents the player's build draws the misplaced token at each blink edge,
the new build at none.
