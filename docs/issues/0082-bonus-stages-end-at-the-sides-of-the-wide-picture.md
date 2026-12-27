---
id: 82
title: "Bonus stages lack parts at the sides of the wide picture"
status: open
symptom: "Player report: a Crash 2 bonus stage does not show parts of itself ahead of and behind the 4:3 picture"
state_items: S007
tags: crash1,crash2,crash3,widescreen,bonus,user-report
created: 2026-12-27
updated: 2026-12-27
---

# 0082 - Bonus stages lack parts at the sides of the wide picture

GitHub issue 5, passed on by the user on 2026-12-27: in a bonus stage of Crash 2 pieces far ahead and behind are not there in
widescreen. Neither the round nor the version is named; the attached video was not opened. The user wants the bonus stages
of all three games checked at their sides. See 0060 for what the sides of other levels lack.

## Where it stands (stopped on 2026-12-27 at the user's word)

Not started: no bonus stage was looked at. Next:

1. Reach the bonus stages: try `spawn <n>` in Crash 2 and 3, and Crash 1's scenes. Where neither leads there, a debug route to the bonus
   platform's own transition is needed.
2. Film each at 16:9 and 4:3 and hold the sides against 0060's known gaps. In Crash 2, ask first whether the level has geometry past the
   edge that the sort list leaves out (`crash::world` margins, `Title::listedOnly`, `Title::rooms`) or none (`crash::mirrorEdges`).
3. "Far ahead and behind" can also mean depth: whether the missing parts come in late along the path at 4:3 too.
