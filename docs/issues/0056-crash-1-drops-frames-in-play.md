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

2026-12-26: a replay's ordering table and primitive buffer go back as one copy instead of a log of every store. Median
instructions per logic frame over 150 frames after a warp, a build with and one without it, one run each (repeats differ
by at most 0.1 M):

| scene | before | after |
|---|---|---|
| Crash 1 0x09, 0x37 | 106.3 M, 104.1 M | 102.4 M, 101.0 M |
| Crash 2 0x0D, 0x0A | 70.0 M, 60.4 M | 68.2 M, 59.2 M |
| Crash 3 0x13, 0x05 | 118.7 M, 124.8 M | 117.3 M, 122.8 M |

Same day: `VertexViews` works out each world vertex once in host code, and only polygons that may reach a margin go through
the GTE. On top of the change above, Crash 1 0x09 went from 102.4 M to 88.5 M and 0x37 from 101.0 M to 78.4 M; Crash 2 and 3
have no such pass. With both changes, 241 pictures of 0x0F, 0x1E and 0x2C running and 381 of the first level equal those of
the build before, 16:9 with in-betweens on.
