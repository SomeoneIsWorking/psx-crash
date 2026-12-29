---
id: "0090"
title: "Crash 3: a smashed crate shows stray polygons for a moment"
status: resolved
symptom: "as a crate breaks, torn polygons show for a picture or two"
state_items: []
tags: [crash3,fps60,interpolation,user-report]
created: 2026-12-29
updated: 2026-12-29
---

A player of v0.3.4 on Windows, on Quiver, passed on by the user on 2026-12-29. Looks like 0078, fixed in v0.3.10: an in-between that mixes the poses of two models.

Checked on 2026-12-29: eight crates of Toad Village broken by spins, every picture looked at at 60 fps. The crate, its
planks and the fruit are whole in each; the in-between of the change from crate to planks shows the later tick. 0078's fix covers it.
