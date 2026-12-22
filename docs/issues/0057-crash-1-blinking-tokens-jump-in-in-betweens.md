---
id: 57
title: "Crash 1 blinking tokens jump in in-betweens"
status: open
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
