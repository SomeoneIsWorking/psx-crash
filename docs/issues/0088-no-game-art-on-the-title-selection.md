---
id: "0088"
title: "No game art on the title selection"
status: resolved
symptom: "the title selection shows no pictures of the games"
state_items: []
tags: [picker,windows,user-report]
created: 2026-12-29
updated: 2026-12-29
---

A player of v0.3.4 on Windows, on Quiver, passed on by the user on 2026-12-29.

Fixed in psxport on 2026-12-29 (its issue 0320): the selection showed no picture until every game's scene was there.

The first start still showed empty tiles for the 3 to 10 seconds until a game's own title screen was up. Since
2026-12-29 each game gives the selection a still of its title screen (`panelArt`, psxport plan 0266), made from the
models and pictures on the player's disc in about a tenth of a second (`titles/crash*/panel/title_art.cpp`; the scenes'
measurements are in the decomps' `docs/notes/title-scene.md`). The running title screen takes its place at the same size.
The share of the picture inside the black borders (`panelScene`) was measured before the port cut the borders off, and
made the running screens 11% too large in their panels; measured again.
