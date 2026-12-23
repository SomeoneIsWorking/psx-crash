---
id: 60
title: Levels whose picture ends inside the widescreen margins
status: open
symptom: "At 16:9 the sky, the haze or the world stops at or just past the 4:3 edge in some levels"
state_items: S006
tags: crash1,crash2,crash3,widescreen
created: 2026-12-23
updated: 2026-12-23
---

# 0060 — Levels whose picture ends inside the widescreen margins

Seen at 16:9 on 2026-12-22 and 23, the same in v0.3.1 and after issue 0044's fix.

## Left

- Crash 1 `warp scene 0x12`: the world stops exactly at the 4:3 edges and the sky fills the margins.
- Crash 1 `warp scene 0x20` (left), `0x22` (right) and `0x11` after the first fall (both): the walls or plants end and
  the clear colour shows.
- Crash 1 title screen: a narrow darker strip just outside the 4:3 picture's right edge.
- Crash 3 N. Gin (`warp scene 0x05`): the moon and the sky end in ragged black edges.
- Crash 2's level entrance rooms (`warp scene 0x0E`, `0x1E`, the first room): the sky shows through openings high on both
  side walls, outside the 4:3 picture. In the factory's (`0x10`, `0x1A`) a pale pipe end shows at the top left.

## Fixed on 2026-12-23

- The haze over the rope bridges (`warp scene 0x14`, `0x16`) stopped at the 4:3 edges and left a seam down both sides. It is
  an additive sprite about 520 columns wide held in front of the camera; `crash1::ScreenSprites` carries it on as its
  mirror image. The factory's steam (`0x05`) is the same kind.
- The sky ended short on the bridges at 16:9, and at N. Sanity Beach's top corners at 21:9. Crash 1's skies are rings or
  curtains fixed to the camera; `crash1::SkyMirror` carries them on past their side edges. Seen filling the margins in
  0x14 at 16:9 and 21:9 and in 0x09 and 0x16 at 21:9; 0x12 and 0x22, whose skies already reached, look the same.
