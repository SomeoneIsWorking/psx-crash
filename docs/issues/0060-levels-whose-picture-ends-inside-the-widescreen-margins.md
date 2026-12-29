---
id: 60
title: Levels whose picture ends inside the widescreen margins
status: open
symptom: "At 16:9 the sky, the haze or the world stops at or just past the 4:3 edge in some levels"
state_items: S006
tags: crash1,crash2,crash3,widescreen
created: 2026-12-23
updated: 2026-12-30
---

# 0060 — Levels whose picture ends inside the widescreen margins

Seen at 16:9 on 2026-12-22 and 23, the same in v0.3.1 and after issue 0044's fix.

## Left

- Crash 3 `warp scene 0x21` (the lava jet-ski level): beside the start the lava itself ends, inside the 4:3 picture
  too; in the margin the black part is larger. The sea of 0x0D ends the same way at one spot: the game's water has an end there.
- Crash 3 N. Gin (`warp scene 0x05`): the sky has a hole behind the Earth, so its mirror image can show a dark disc near the
  right edge.
- Crash 3's opening (0x28): a small black corner at the bottom left.
- Mirrored edges repeat what stands near the 4:3 edge. Where a level's picture turns, the repeat turns the other way.

## Fixed on 2026-12-26

- Crash 2 and 3: objects wholly past the 4:3 columns were missing at the sides, since the game's box test leaves them out.
  `crash::ObjectMargins` watches the one draw of the object queue: which node's box the test refused and on which side it lies
  (worked out on the host), and which node's packets cross an edge. Only those nodes, one or two of about twenty, are drawn
  again with the picture moved by a margin, and what the first draw left out is added at the sides. Seen in Crash 2 0x15,
  0x1E, 0x16, 0x0E, 0x26 and 0x10 and Crash 3 0x28, 0x1D, 0x06, 0x0A, 0x0B, 0x05, 0x21 and 0x19 (the flags of 0x0A's left
  pole and 0x1D's bird were missing before). The queue itself holds no more than before, so its size did not matter.
- Crash 2: 0x16, 0x0E and 0x26 fill their sides at the start; nothing is left of the gaps noted there.

## Fixed on 2026-12-25

- A left-out polygon that reaches into the 4:3 columns could stand in front of what the game shows there, a seam at the edge
  (Crash 3 0x06, 0x1D). `crash::ListedCover` puts it behind.
- Polygons too wide to mirror were skipped; they are cut to the edge's reach first (Crash 3 0x28).
- Crash 3 0x13 and 0x1F mirror their sky too. Crash 1 0x1A mirrors its walls in front of the sky that showed beside them.
- Not a defect in play: Crash 1 scene 0x26 has wrong textures on its objects. It is 0x25's level again without a loading
  picture, an unused bonus round left on the disc.

## Fixed on 2026-12-24

What a level lacks past the 4:3 edge is now drawn as its own mirror image across that edge, behind everything else
(`crash::mirrorEdges`; each title lists its levels):

- Crash 1: scenes 0x06, 0x07, 0x08, 0x0C, 0x0D, 0x11, 0x13, 0x18, 0x1E, 0x20, 0x22, 0x23, 0x2D, 0x37 and 0x39. In 0x12
  the level's sky filled the margins beside the start in front of the gate; a sky the 4:3 list leaves out whole stays
  out there.
- Crash 2: the opening beach (0x29) and the snow levels 0x15 and 0x18 (issue 0069).
- Crash 3: N. Tropy (0x04), the underwater levels (0x0E, 0x1C), the prehistoric bonus level (0x26) and the opening (0x28).
  N. Gin, the jet-ski levels and the night plane level (0x05, 0x0D, 0x17, 0x19, 0x21, 0x27) draw no world: their sky is an
  object, and its untextured polygons are mirrored (`crash3::mirrorSky`).

Also:

- Crash 3's ground, stars and lane markers (`Gfx_DrawTerrain`, `Gfx_DrawStars`, `Gfx_DrawBuoys`) stopped at the 4:3 edges in
  the plane, motorcycle and space levels; `crash3::SceneMargins` draws them in the margins.
- Crash 2's entrance rooms showed the level's sky through their side walls; the margins leave the backdrop out in those
  rooms (`Title::rooms`).
- Crash 2's space chase (0x07) showed pieces of the passed tunnel in the margins, cut off at the 4:3 edge; its margins hold
  only what the 4:3 list names (`Title::listedOnly`), and since issue 0091 what goes on from it past the edge.
- Crash 1's title pictures had a strip of a tile column past their right end (`crash1::SpareColumn`).
- Crash 2 and 3's pause screen showed cut-off pieces of the level and black gaps in the margins. The game goes on drawing
  the level, shrunk into a window of the 4:3 picture, and covers the rest of that picture with black
  (`0x80016C58`, Crash 3 `0x80017834`). `crash::holdPausedMargins` keeps the margins of the last whole picture instead (black since 2026-12-29, issue 0087),
  and the HUD stays out of them while the game is paused. Crash 1 draws the level at full size behind its pause text and
  never had the defect.
- Not a defect: the pale pipe end at the top left of Crash 2's factory rooms is the lit end of the game's own pipe.

## Fixed on 2026-12-23

- The haze over the rope bridges (`warp scene 0x14`, `0x16`) stopped at the 4:3 edges and left a seam down both sides. It is
  an additive sprite about 520 columns wide held in front of the camera; `crash1::ScreenSprites` carries it on as its
  mirror image. The factory's steam (`0x05`) is the same kind.
- The sky ended short on the bridges at 16:9, and at N. Sanity Beach's top corners at 21:9. Crash 1's skies are rings or
  curtains fixed to the camera; `crash1::SkyMirror` carries them on past their side edges. Seen filling the margins in
  0x14 at 16:9 and 21:9 and in 0x09 and 0x16 at 21:9; 0x12 and 0x22, whose skies already reached, look the same.
