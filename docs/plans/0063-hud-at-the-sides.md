---
id: 0063
title: HUD at the sides of the widescreen picture
status: done
created: 2026-12-23
---

# 0063 — HUD at the sides of the widescreen picture

psxport plan 0270 for Crash 1, 2 and 3: a counter that stands left or right in 4:3 stands at that side of the wide
picture. What stands in the middle and the menus stay, and 4:3 is unchanged.

The HUD is GOOL objects placed in pixels from the picture's centre (each decomp's `docs/notes/hud.md`). A title lists its
elements by NSF entry and subtype (`crash::HudFacts`): those that stand by themselves, and the digits and icons that
follow the object that made them. `crash::HudPlacement` gives an object's shift, the margin on its side. A fruit or life
flying to its counter gains the shift along the way. The packets an object drew are moved on the host
(`moveHudElement`), so guest memory is as in 4:3. Crash 1 moves them around `Gool_ObjectTransform`; Crash 2 and 3 where
`Gfx_DrawObjects` walks the queue and where a text is drawn (`crash::HudQueue`; Crash 3's `Gfx_DrawText`).

Moved: fruit and lives, the boss health bars, the plane, jet-ski and motorcycle gauges, and Crash 3's time trial clock.
Left in the middle: crates, tokens, and the pause and menu texts.
