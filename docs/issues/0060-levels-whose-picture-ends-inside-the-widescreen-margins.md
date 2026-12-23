---
id: 60
title: Levels whose picture ends inside the widescreen margins
status: open
symptom: "At 16:9 the sky, the haze or the world stops at or just past the 4:3 edge in some levels"
state_items: S006
tags: crash1,crash3,widescreen
created: 2026-12-23
updated: 2026-12-23
---

# 0060 — Levels whose picture ends inside the widescreen margins

Seen at 16:9 on 2026-12-22 and 23, the same in v0.3.1 and after issue 0044's fix. None is traced.

- Crash 1 `warp scene 0x14` and `0x16` (the rope bridges): the white haze over the picture stops at the 4:3 edges, so a
  vertical seam runs down both sides, and the sky ends short at the top corners.
- Crash 1 `warp scene 0x12`: the world stops exactly at the 4:3 edges and the sky fills the margins.
- Crash 1 `warp scene 0x20` (left), `0x22` (right) and `0x11` after the first fall (both): the walls or plants end and
  the clear colour shows.
- Crash 1 title screen: a narrow darker strip just outside the 4:3 picture's right edge.
- Crash 1 N. Sanity Beach at 21:9: the sky ends at both top corners.
- Crash 3 N. Gin (`warp scene 0x05`): the moon and the sky end in ragged black edges.
