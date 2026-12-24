---
id: 0066
title: OPTIONS opens one menu with the PC options and the game's own
status: done
created: 2026-12-24
---

# 0066 — OPTIONS opens one menu with the PC options and the game's own

psxport plan 0281 for Crash 1, 2 and 3.

## Why the port's menu, not rows in the games' pages

0281 leaves the form open. Here all three games open the port's menu:

- The games' option pages are GOOL text objects. Their strings and frames are bounded by the bytes of a resident
  executable, so a page of new rows with values ("16:9", "8x") would be rebuilt three times, once per game's page.
- The port's menu already holds every PC option. One document serves the three games; the build fills in each game's
  name, rows and colours (`cmake/crash_menu.cmake`), beside a frame and a cursor of its own (`tools/art/menu_art.py`).

## Where OPTIONS is taken

| game | entry | how |
|---|---|---|
| Crash 1 | the main menu | GamOC state 8 stores screen 6 and stops. `crash1::OptionsRow` changes those two words while the menu is up: the number goes to a spare register of the menu object, and the menu goes on. The frame start opens the port's menu, and holds the 900-tick wait for the demo while it is open |
| Crash 2, 3 | the pause menu | the DispC object changes from state 14 (its rows) to 15 (the options page). `crash::OptionsRow` owns `Gool_ChangeState`: that one change opens the port's menu and enters state 14 again, which is what leaving retail's page does |

Crash 1's pause has no OPTIONS, and the title menus of Crash 2 and 3 have none; Esc opens the menu there.

## The settings

`crash::GameOptions` holds them in the settings file, shared by the three games: music and effects volume in percent,
stereo or mono, and Crash 2's jetpack steering. The game's words (GOOL globals 32 to 35, `GameOptionFacts`) follow at
each frame start, so a new game or a loaded save cannot bring other values back. Crash 2 and 3 pass a changed volume to
the sound library themselves. Crash 1 does that on its title screen only, so the port calls its two routines.

A save made before this may hold other volumes; the settings' win. Until changed they are what a new game starts with:
100%, and 75% for Crash 3's music, which is a setting of its own for that.

## Left out

- CTR, the picture's position on a television.
- VIBRATION (Crash 3): the port drives no motor.
- CALIBRATE, the stick's centre and reach: the host pad arrives calibrated. What a save holds stays.

## Progress

Played headless in each game, the values read back from guest memory and the settings file:

- Crash 1: OPTIONS on the main menu opens the port's menu. Music, effects and mono reached the guest. The demo did not
  start behind it in 34 seconds. Leaving it with Circle came back with the cursor on OPTIONS and nothing pressed.
- Crash 2 and 3: the pause menu's OPTIONS opens it, Crash 2's jetpack bit follows, and leaving it comes back to the pause
  rows; RESUME resumes.
- Each game kept the values over a restart, and a changed one held through CONTINUE and into the level.

The menu's Backup rows show now that the port says these games autosave.
