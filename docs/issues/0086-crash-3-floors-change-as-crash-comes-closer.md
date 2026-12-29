---
id: "0086"
title: "Crash 3 floors wear odd textures until Crash is close"
status: open
symptom: "floor textures look wrong at a distance and turn right as Crash walks up, in levels and in the warp room"
state_items: []
tags: [crash3,textures,user-report]
created: 2026-12-29
updated: 2026-12-29
---

A player's report on RecompLauncher, passed on by the user on 2026-12-29. Seen in several levels and in the warp room.

## One cause mended (2026-12-29)

Crash 2 and 3 keep two to four copies of a texture, each half the size of the one before (64 to 8 texels), and `Gfx_DrawWorlds` picks one by
distance, tuned for the console's 512 columns. `crash::world`'s `Pass::lookupTexture` now always takes the full-size copy, whose page is loaded
with the others. Seen against the build from before: the tents in 0x0F were coarse blocks and hold their pattern. Crash 1 has no copies.

Not seen on a floor: in the warp room, 0x0A, 0x0B, 0x0F and 0x12, 20 pictures at rest and on the way up, the floors are the same before and
after. The player's floor is still to be found; a place or a picture from the report would settle it.
