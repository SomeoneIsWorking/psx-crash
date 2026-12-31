---
id: "0086"
title: "Crash 3 floors wear odd textures until Crash is close"
status: resolved
symptom: "floor textures look wrong at a distance and turn right as Crash walks up, in levels and in the warp room"
state_items: []
tags: [crash3,textures,user-report]
created: 2026-12-29
updated: 2026-12-31
---

A player's report on RecompLauncher, passed on by the user on 2026-12-29. Seen in several levels and in the warp room.

## One cause mended (2026-12-29)

Crash 2 and 3 keep two to four copies of a texture, each half the size of the one before (64 to 8 texels), and `Gfx_DrawWorlds` picks one by
distance, tuned for the console's 512 columns. `crash::world`'s `Pass::lookupTexture` now always takes the full-size copy, whose page is loaded
with the others. Seen against the build from before: the tents in 0x0F were coarse blocks and hold their pattern. Crash 1 has no copies.

Not seen on a floor: in the warp room, 0x0A, 0x0B, 0x0F and 0x12, 20 pictures at rest and on the way up, the floors are the same before and
after. The player's floor is still to be found; a place or a picture from the report would settle it.

## The cause that fits (2026-12-31)

Textures were drawn flat across the screen, without depth, so a long floor polygon bent its pattern: in 0x23 the rails of the far walkway run in
zigzags in v0.3.11. Seen at the same spot today they are straight at every distance (psxport 0330 and 0332). 21 levels were compared, v0.3.11
against v0.4.2; the floors show no other fault. The player named no place, so this is the likely floor, not a proven one. Released since v0.4.0.

The dark and blue slivers on the far paving of 0x0A and 0x11 are broken stones with the sky behind them; the 4:3 picture at 1x has them too.

The report is RecompLauncher 232940 (v0.3.10); the player saw it "fix" when coming closer, in levels and the warp room. Answer there once v0.4.2 or later
is live on the launcher (v0.3.11 on 2026-12-31).
