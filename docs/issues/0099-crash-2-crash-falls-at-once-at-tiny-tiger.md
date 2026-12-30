---
id: "0099"
title: "Crash 2: Crash falls to his death as the Tiny Tiger fight starts"
status: resolved
symptom: "the fight begins with a fall right after the opening scene; the second try is normal"
state_items: [S018]
tags: [crash2,gameplay,skip,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

Suspects: the skipped or shortened opening scene, and what is loaded when it ends.

## Cause and fix (2026-12-30)

An entrance left to play out killed Crash every time; one skipped by a button was well, at any moment. The camera's path has 311 nodes, one
a tick. The platforms (TazOC) wait 180 ticks, then rise by real time: 66 units a tick at the port's steady 30 a second, so when the path ends
they carry Crash 3000 units below the arena, whose zone kills him there. At three fields a tick, about what a console must need for this scene,
they arrive in time. The second try starts without the entrance. The end now sends the event a skip sends (0x4300), which puts the platforms and
Crash in place (`crash::EntranceSkip`); they go the last 3000 units in one picture. Also, a button held since the level opened skips nothing until it was let go (Crash 2
and 3): the event would come before the arena's objects ran their first code (by reading).

Seen, entrance left alone and Cross held from before: at tick 311 Crash stands on the front platform and the fight goes on; before, he died there both times. The hop of the platforms shows.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
