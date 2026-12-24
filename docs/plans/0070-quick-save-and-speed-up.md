---
id: 0070
title: Quick save, quick load and the speed key in the menu
status: done
created: 2026-12-24
---

# 0070 — Quick save, quick load and the speed key in the menu

psxport plans 0288 (quick save) and 0282 (speed key) for Crash 1, 2 and 3.

- `crash::Runtime::quickSaveReady`: between two iterations of the game loop with no scene load asked for, and not on the title level
  (Crash 1: its island map may), whose owners hold changes of their own to the title's objects. `quickLoadReady`: between two
  iterations, the title included.
- `crash::Session::stateRestored` drops what the native owners remember of the screen before the load.
- The Saves page has quick save, quick load, the older one and undo; the Controls page has how fast and whether the key is held. The key
  names on that page are 0.8 as large, so three of them fit.

## Progress

Played hidden in each game at 16:9, on a card and settings of its own:

- Saved in a level, moved, loaded: Crash is back at the saved place and runs on. The same from another level (into Crash 3's 0x0F from
  the motorcycle's 0x14).
- After a fresh start F9 on the title (Crash 1's menu, the logos of Crash 2 and 3) loads, and the game goes on into a level.
- Saved and loaded on Crash 1's island map and in both warp rooms. "Older quick save" from the menu goes back to the level saved before.
- F5 on Crash 1's title says "Can't quick save here".
- Esc in play and in the pause menu of Crash 2 and 3 stops the game; closing it goes on where it was.

Not played: a save in a boss fight or a bonus round, on a machine or an animal, or on the card screens; "Undo quick load".
