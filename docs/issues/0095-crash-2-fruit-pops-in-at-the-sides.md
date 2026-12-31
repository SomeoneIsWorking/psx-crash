---
id: "0095"
title: "Crash 2: fruit pops in at the sides of the wide picture"
status: resolved
symptom: "Wumpa fruit appears at the edge of the wide picture after other objects do"
state_items: [S006]
tags: [crash2,widescreen,user-report]
created: 2026-12-30
updated: 2026-12-31
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

Other objects were reported as good.

## Cause and a first fix, taken out again (2026-12-30)

Each node of a level's camera path lists what comes to life there, chosen for the 4:3 picture. Measured on the disc for 0x0C, 0x0F, 0x15, 0x16
and 0x1E: about half of the fruit in 0x0F, 0x15 and 0x16 is listed 1 to 45 nodes after its place enters the 16:9 picture. Fruit has no other
test of its own. The fruit of the next 16 nodes either way is now spawned ahead of its list, while the object pool has room
(`crash::EarlyFruit`). Crates and enemies keep their nodes: they act on Crash. A fruit listed more than 16 nodes late still appears far away.

Seen: at the levels' openings and along 0x0F's path fruit is spawned ahead (35 times in one run) and its list takes it over. A picture before and after at the same place was not made.

Released in v0.4.0 and answered on GitHub, 2026-12-30.

## Taken out (2026-12-31)

Spawning the fruit early closed the game (0100). The game kills what its lists spawned before it unloads a zone or a level; the early fruit was
in no list, so it outlived its zone, and killing it later ran a script that was no longer in memory. A next try has to put the entity into the
game's own queue (`Zone_QueueEntities`), so that `Zone_QueueKillAll` and the kill lists take it out, and take it out before its zone's page goes.

## Early again, with no row in the game's queue (2026-12-31)

A second report, psx-crash GitHub issue 5: a fruit in a side view is not there until Crash takes a step. Seen on the spot in Turtle Woods' secret path
(zone `T2_uZ`, node 9): the row's last two fruits are missing at the right with the game's own lists.

- The fruit of the next 16 nodes is brought to life by the game's own queue runner in a run of its own right after the game's
  (`crash::EarlyFruit`). The rows go again at once. The game finds an entity without a row by its id, so its list takes the early fruit over.
- What is early is marked in a free bit of the entity's flags, so a saved state holds it. Fruit the camera turns away from is killed in the same
  run. At a restart, a level's end or a 4:3 picture all of it is killed, before the game drops the pages.
- The rows must not stay: the queue has 53, no check, and stands before the frame buffers' pointers. A bonus stage of 0x0E uses 36 by itself.
  A first form of this kept rows and wrote past the end there; it was never released.

Checked: the queue's rows stay the original's own count (36 at most). All 34 places were entered twice in one process with walking, jumping and
camera flights, and the game did not close.

Released in v0.5.0 and answered on GitHub issue 5, 2026-12-31.
