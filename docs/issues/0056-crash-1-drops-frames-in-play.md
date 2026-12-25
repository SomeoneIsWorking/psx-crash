---
id: 56
title: "Crash 1 drops frames in play"
status: open
symptom: "User report: fps drops"
state_items: S007
tags: crash1,performance,user-report
created: 2026-12-22
updated: 2026-12-25
---

# 0056 — Crash 1 drops frames in play

User, 2026-12-21, Fedora (report `20261221-155727`, Jungle Rollers, aspect wider than 4:3, 60 fps on): fps drops.

The report's draw list holds 6,363 world polygons, most of them the margin drawer's own by issue 0055.

Measured 2026-12-22 from the report's state, 400 frames, sink 3840x2160, two runs each (they agree within 0.1%):

| median | player's build | new build, psxport ed4c3df2 |
|---|---|---|
| instructions per logic frame, all threads | 507.5 M | 110.1 M |
| render thread | 276.8 M | 21.2 M |
| triangles per present | 5,951 | 2,111 |
| pixels copied per present | 348 M | 24 M |

The two builds also differ in psxport, so issue 0055's fix is not the whole difference. On 2026-12-25 another scene took 45.1 M a frame before
and after that day's changes, and nothing further was found. Pacing on the player's display
was not measured; this stays open until a play shows the drops gone.
