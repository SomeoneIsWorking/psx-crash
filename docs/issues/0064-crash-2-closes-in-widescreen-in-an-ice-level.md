---
id: 64
title: Crash 2 closes in widescreen in an ice level
status: resolved
symptom: "Crash 2 closes in widescreen on running down the first hall of level 0x20: a polygon names vertex 1576 of 1293"
state_items: S006
tags: crash2,widescreen,crash
created: 2026-12-23
updated: 2026-12-24
---

# 0064 — Crash 2 closes in widescreen in an ice level

`warp scene 0x20` at 16:9, running forward for a second or two, ended with "Crash 2 Gfx_DrawWorlds: a polygon names
vertex 1576 of 1293", in v0.3.1 too.

Some worlds on the disc end their triangle or quad table with a record of padding that the count includes (`2__wW`'s last
quad names vertices 1576 and 1831 of 1293; 7 of level 0x20's 28 worlds have one). No sort list names it, so the retail
renderer never reads it. The widescreen margins go through every record of a world and took it for a fault.

`mayReachMargin` (`game/render/world_margins.cpp`) leaves out a polygon that names a vertex the world lacks. The margins
also leave out a world whose page is not in memory (`loadedHeader`), whose record holds no valid addresses.

Checked with `warp scene 0x20` at 16:9: five seconds of running down the hall, and the swim after it.
