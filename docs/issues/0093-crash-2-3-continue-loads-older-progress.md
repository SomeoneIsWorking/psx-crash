---
id: "0093"
title: "Crash 2 and 3: the automatic save can be older than a save by hand"
status: resolved
symptom: "Continue can bring back a game a level or two behind the last save by hand"
state_items: [S019]
tags: [crash2,crash3,saves,autosave,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

To find out: what Continue takes when a save by hand is newer than the automatic one, and which moments the automatic save misses.
Continue is to load the newest save of either kind.

## Cause and fix (2026-12-30)

Only the automatic save became the copy Continue loads: a save by hand in Crash 2 and 3 never did. The automatic one was also built as the hub
opened, before the hub (Wil2C) credits the crystals, gems and relics just won, so it lacked them. Now each save by hand is kept as the newest
copy too, and the automatic one has the awards still to be credited (`crash::GameSave`).

Seen: the automatic save is kept on arrival at the warp room. Not seen: a save by hand, and one with awards still to be credited (by reading).

Released in v0.4.0 and answered on GitHub, 2026-12-30.
