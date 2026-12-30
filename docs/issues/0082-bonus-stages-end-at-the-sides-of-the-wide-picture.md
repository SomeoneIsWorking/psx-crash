---
id: 82
title: "Bonus stages lack parts at the sides of the wide picture"
status: resolved
symptom: "Player report: a Crash 2 bonus stage does not show parts of itself ahead of and behind the 4:3 picture"
state_items: S007
tags: crash1,crash2,crash3,widescreen,bonus,user-report
created: 2026-12-27
updated: 2026-12-30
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

## The side paths' ends (2026-12-30)

The player still saw the fault with v0.4.0. The bonus stages were filled, but the side paths were black at the right of their ends:
a sliver at 16:9, 15 to 20 % of the picture at 21:9. Turtle Woods' secret path (0x1E) and those of 0x17 and 0x13 showed it most.

- A side path runs through several zones, and the mirror only knew the letters of some of them. `kPathZones` now holds all of
  them (B, T, h, H, l, L, s, S, Z), and `kMirroredPaths` also lists 0x11 and 0x13.
- The world of the next zone was drawn only once the path entered that zone, so its near end was missing at the edge of the picture until then.
  On a side path the margins now also draw the loaded worlds of the linked zones (`crash::world::linkedWorlds`).

Flown from start to end before and after, at 16:9 the bonus stages and side paths of 0x0A, 0x0D, 0x10, 0x11, 0x13, 0x16 to 0x19, 0x1B, 0x1E,
0x1F, 0x21, 0x23, 0x24 and 0x27, and at 21:9 those of 0x10, 0x13, 0x17, 0x1E, 0x1F and 0x24: the black ends are filled and nothing new
is wrong. Small dark gaps in the rock stay for a moment above the nitro crates of Turtle Woods' path at 21:9. Enemies and crates cross the
edge of the picture whole or cut by it; none was seen beside a stage where it does not belong.

Not seen: 0x20's stages (the test's forced restart hangs that level), 0x15's, and the paths `11-Z` and `10-hH`.

Before (above) and after (below) at 21:9: `docs/media/crash2-turtle-woods-path.jpg`, `docs/media/crash2-side-path-17.jpg`.

Released in v0.4.1 and answered on GitHub issue 5, 2026-12-30.
