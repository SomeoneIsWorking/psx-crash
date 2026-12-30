---
id: "0101"
title: "Crash 2: picture faults new in v0.4.1 (door vortex, Turtle Woods pits, deformed textures)"
status: open
symptom: "bands flash beside the warp room's door vortex; glitches at the pits the moles come out of in Turtle Woods; textures deformed that were fine"
state_items: [S006]
tags: [crash2,widescreen,regression,user-report]
created: 2026-12-31
updated: 2026-12-31
---

Source: psx-crash GitHub issue 8, 2026-12-31.

- **Door vortex: fixed** (psxport 0335). An object's piece drawn again for the sides had a corner that wrapped and ran across the picture as a
  striped band. A corner the GTE stops at its last column also moved a margin inwards with the piece (`collectMoved`), which bent shapes at the
  sides; it now stays where the projection puts it. This may be the deformed textures of the report.
- **Turtle Woods pits: not seen.** The same steered run through the level in v0.3.11, v0.4.1 and the fixed build, at 16:9, 60 fps off and on,
  shows the mud pit alike in all three. Open until the player looks at v0.4.2.
- Compared besides: the warp room and the first steps of 28 levels, v0.3.11 beside the fixed build at the same frames. Only the straight
  textures differ (psxport 0330).
