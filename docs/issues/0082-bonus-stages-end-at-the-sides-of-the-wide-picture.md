---
id: 82
title: "Bonus stages lack parts at the sides of the wide picture"
status: resolved
symptom: "Player report: a Crash 2 bonus stage does not show parts of itself ahead of and behind the 4:3 picture"
state_items: S007
tags: crash1,crash2,crash3,widescreen,bonus,user-report
created: 2026-12-27
updated: 2026-12-29
---

# 0082 - Bonus stages lack parts at the sides of the wide picture

GitHub issue 5, passed on by the user on 2026-12-27: in a bonus stage of Crash 2 pieces far ahead and behind are not there in
widescreen. Neither the round nor the version is named. The user wants the bonus stages
of all three games checked at their sides. See 0060 for what the sides of other levels lack.

## Cause and fix (2026-12-29)

The player's video shows Turtle Woods' side path: the rock wall stops near the 4:3 edge where the path starts, and black stands beside it.
The levels have no wall there, so it goes on as its mirror image behind everything else (`crash::mirrorEdges`), as in the
levels of issue 0060. In Crash 2 the
mirror now also covers the bonus stages and side paths of eleven levels, by their zones' names. Not the whole levels: in the start rooms of
0x11, 0x1B and 0x23 the image shone through the half-transparent ice. 0x16 is left out: its bridge ends inside the picture and showed its
mirrored corners.

- Seen, 138 pictures of the starts and ends of those paths before and after: every side that was black in ten levels (0x0A, 0x0D, 0x10,
  0x17, 0x19, 0x1B, 0x1F, 0x21, 0x23, 0x24) is filled, and nothing odd shows. Crash 1's bonus rounds and Crash 3's, 122 pictures, fill
  their sides already.

- The objects are no part of it: fruit and crates already come and go outside a 16:9 picture. Holding them further out was tried
  and taken back: it brought nothing in Crash 2 and lost the objects in Crash 3.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
