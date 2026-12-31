---
id: 82
title: "Bonus stages lack parts at the sides of the wide picture"
status: resolved
symptom: "Player report: a Crash 2 bonus stage does not show parts of itself ahead of and behind the 4:3 picture"
state_items: S007
tags: crash1,crash2,crash3,widescreen,bonus,user-report
created: 2026-12-27
updated: 2026-12-31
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

Not seen then: 0x20's stages (seen 2026-12-31, below), 0x15's, and the paths `11-Z` and `10-hH`.

Before (above) and after (below) at 21:9: `docs/media/crash2-turtle-woods-path.jpg`, `docs/media/crash2-side-path-17.jpg`.

Released in v0.4.1 and answered on GitHub issue 5, 2026-12-30.

## The ice caves (2026-12-31)

The player again, GitHub issue 5: gaps in the ice and at the left edge in the second level of the first warp room, and in a bonus stage.
The camera was flown over the paths of every Crash 2 level (`fly`, `zones`) with the undrawn parts of the picture in magenta (psxport's
`holes` channel).

- The side views of the ice caves 0x0E (Snow Go), 0x11 (Snow Biz) and 0x13 (Cold Hard Crash) ended short of the edge.
  Their zones' names start with a digit there, so they did not count as side paths (`kSideZones`), and 0x0E's bonus stage and secret path were not listed at all. All of them are filled now.
- Snow Go's first stretch, seen from behind (`a6_eZ` nodes 8-12), had a grey corner at the lower left. Filled the same way. The ragged edge of its
  ice and the ice in front of the building are the original's own: 4:3 shows them too.
- The warp room (0x02) had a black strip beside a pillar, and the levels 0x06 and 0x09 a gap at one side. They are mirrored too.
- Air Crash (0x20) was in no list: the sky of its bonus stage and parts of its secret path were missing at both edges. It is listed now.
- Turtle Woods (0x1E) has no gap left in any of its zones.
- Left: the sewer 0x0D, zone `Be_dZ` path 2, has a dark upright gap at the right, which begins inside the 4:3 picture. 0x1B's zone `19_pZ` path 2
  has one at the upper right.
- Black that belongs there: the night levels, space, the dark caves, the pits of the snow levels and what stands behind half-transparent ice.
- At one or two nodes each, 0x15 and Bear Down (0x22) show the clear colour at the left. It is the sky's own and passes for it. The Pits (0x1F)
  has one such node too, seen only in magenta.
- A flight's forced restart in 0x24 can wait for a free page for ever. It does so at 4:3 too, and only the flight restarts a level that way.
- Not found: a polygon missing under an enemy in Turtle Woods' bonus stage.

Released in v0.5.0 and answered on GitHub issue 5, 2026-12-31.
