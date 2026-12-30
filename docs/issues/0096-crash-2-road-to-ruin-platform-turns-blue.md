---
id: "0096"
title: "Crash 2: the turning platform on Road to Ruin's death route is blue at times"
status: open
symptom: "the slippery turning platform is drawn blue now and then"
state_items: [S006]
tags: [crash2,graphics,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

## Cause and fix (2026-12-30)

The platform (RPltC subtype 3) is drawn with the shiny shade, which mixes in the packet's far colour. `Gfx_QueueObject` writes that colour only for
a tinted object, so an untinted one took what an earlier packet had left at that place, blue at times. It is now written for the shiny shades
without a tint too (`crash::setFarColour`).

The fix is in, by reading only; open until it is seen: the platform was not reached.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
