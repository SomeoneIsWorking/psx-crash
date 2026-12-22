---
id: 55
title: "Crash 1 margin polygons flicker and cover the picture"
status: resolved
symptom: "User reports: pieces of the scenery flicker at the left edge; a dark shape like a shadow comes and goes on the path"
state_items: S006
tags: crash1,widescreen,flicker,user-report
created: 2026-12-22
updated: 2026-12-22
---

# 0055 — Crash 1 margin polygons flicker and cover the picture

User, 2026-12-21, Fedora: the flickers are still not fixed (`20261221-155429`, N. Sanity Beach, the left edge), and a
dark thing like a shadow appears and disappears, perhaps a distant texture (`20261221-155639`, Jungle Rollers, the far
end of the path).

What the reports show: over the last second of `155429` pieces of the stone totem at the left edge are there in one
present and the clear colour in the next while the camera barely moves. In `155639` a dark strip lies over the top of
the path from the 18th present on; `psx.png`, the guest's own picture of that frame, has none. The draw list holds
7,357 world polygons where the guest built about 630: the rest are `crash1::WorldMargins`' own, and over 4,000 of them
lie wholly inside the 4:3 columns, which the margin drawer is meant to leave alone.

Cause: `Margins::collect` read each projected corner with `Gte::projected(kSxy0 + corner)`; the accessor takes the
screen entry (0 to 2), so the test ran on MAC0 to MAC2 and on memory past the places. Polygons were picked by numbers
unrelated to the screen. Those the sort list leaves out because something hides them were drawn over the picture, and
margin polygons came and went. It is in the drawer's first commit (744e417); issues 0044 and 0051 changed the order and
the table size around it.

psxport c2afd5d4 aborts on an entry above 2, so Crash 1 wider than 4:3 also closes with the old call.

## Fix (2026-12-22)

The test reads entries 0 to 2, and the drawer's packets are margins-only (`PacketView::marginsOnly`), so they stay out of
the 4:3 columns. A polygon with a corner behind or near the eye is still skipped.

Shown hidden with psxport ed4c3df2 on both reports' recorded sessions, every present of the last second dumped:
- `155429`: the totem's lower piece comes and goes in the player's build and stays in the new one.
- `155639`: the strip at the far end of the path is gone, and so are the dark wedge and trunk by the teal plant.
- The 4:3 columns of the 16:9 picture match the same session's 4:3 picture (no channel over 8 apart) in all 96
  presents compared, in-betweens included.
- 9,010 frames of the `155408` session at 16:9 run without an abort.
