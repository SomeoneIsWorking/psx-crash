---
id: 74
title: "Crash 2 and 3: textures, waves and lights a tick ahead in the in-betweens"
status: resolved
symptom: "At 60 fps some moving textures of Crash 3 step ahead and back; measured by packets, not yet seen in play"
state_items: S007
tags: crash2,crash3,fps60,interpolation
created: 2026-12-25
updated: 2026-12-25
---

# 0074 — Crash 3: some animated textures run a tick ahead in the in-betweens

Found by issue 0072's check of a replay at t = 1 against the real frame, every scene for about 400 frames with Cross and up held. Not caused
by 0072's change: the scenes below but 0x05 do not have its flag. The polygons have the same corners and colours and other texture
coordinates, and in 0x05 and 0x18 the replay's are the ones the real frame has a tick later.

| scene | frames that differ |
|---|---|
| 0x05 | 342 of 393, two polygons |
| 0x0A, 0x11 (the tiger) | 179 of 395, 383 of 397 |
| 0x0F, 0x18, 0x1D, 0x1E | 21 of 397, 76 of 397, 140 of 394, 178 of 396 |
| 0x0D, 0x19, 0x21, 0x27 (the jet ski) | 74 of 396, 324, 324, 306: some polygons at the picture's edge also have other corners |

First measurement, 2026-12-25. Equal in every frame past the level's first: 0x02, 0x04, 0x07, 0x0B, 0x0C, 0x10, 0x13, 0x16, 0x1A, 0x26. Crash 2 was not looked at.

## Causes and fixes

A replay runs after the tick's objects, but the real world was drawn before them. Whatever the objects or the frame changed by then, the
replay read a tick late. `crash::ViewEntry` now records these at the real `Gfx_UpdateView` and puts them back for the replay's:

- An object's own texture clock (+0xE4), moved by an object updated after it: `crash::ObjectWalk` keeps it as queued (0x05).
- A far polygon's texture level is looked up past the end of the 32-byte table in the scratchpad, in what the frame before left there. The
  real call's scratchpad is put back (0x0A, 0x0F, 0x1D, 0x1E).
- The jet ski's wake (`g_WakePoints`), whose points its object moves on (0x0D, 0x19, 0x21, 0x27).
- Crash 2's wave heights (`g_WaveHeights`), stepped once a tick between the view and the world, and so twice with a replay (0x19 to 0x21).
- The scripts' globals, which the scene's lights come from: Crash 2's lightning, and the places of the glow levels' lamps (0x0C, 0x25, 0x27).

## Left

Crash 3 0x18: one enemy's model is at its next tick's pose for runs of 40 to 60 frames in 400. Probably an object updated
after it changes it once it is queued, not traced; its place and pose would then have to be kept as queued.
