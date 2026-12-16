---
id: 53
title: "No autosave and no Continue"
status: open
symptom: Every title saves only by hand and its title menu has no Continue
state_items: S019
tags: crash1,crash2,crash3,saves
created: 2026-12-16
updated: 2026-12-16
---

# 0053 — No autosave and no Continue

The workspace rule: a title that saves only by hand also autosaves on its area transitions to an autosave slot of
its own, keeps the newest copy and three backups through psxport's `CardAutosave`, and leads its title menu with a
selected Continue that loads the newest save.

All three save only by hand: Crash 1 through its memory card state machine (`Card_`, crash-bandicoot-decomp
`docs/names.md` 2.2) from its save screens; Crash 2 and 3 from the warp room's save screen. Their title menus are
NEW GAME / LOAD GAME (Crash 2, 3) and START / LOAD GAME / PASSWORD / OPTIONS (Crash 1).

Needed per title: the save routine's entry and the state it serialises (card file name and block layout), a
transition owner to call it from (level exit back to the map or warp room), and the title menu's item list and
load path for Continue. None of that is read yet. Parked 2026-12-16 as large: three card state machines and three
menus to read before any code.
