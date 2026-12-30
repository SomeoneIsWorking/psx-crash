---
id: "0095"
title: "Crash 2: fruit pops in at the sides of the wide picture"
status: open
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
