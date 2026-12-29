---
id: 0072
title: Takes for a trailer of the three games
status: done
created: 2026-12-25
---

# 0072 — Takes for a trailer

The Crash part of psxport plan 0294: the takes only. Music, cut, captions, end card and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`:

    python3 coord/ally.py run psx-crash --minutes 60 -- python3 tools/trailer.py

- **A moment** is a warp from a saved base, stepped a fixed number of game frames and saved as a state. A take loads its moment, so two takes
  of one moment show the same movement picture by picture. The base is made at a fixed frame of the paused game, so every run of the script
  makes the same moments; a pair is filmed up to three times until the player stands at the same place at the end.
- **One game frame is two pictures.** 4:3 and 60 fps off are read when a game starts, so they get a run of their own over the states the
  plain run saved. The 30 fps take is filmed at 30 and the three times faster one at 90, then put at 60.
- **60 fps is all three games** (S007); every picture of the Crash 3 takes moves. The pair is filmed on Crash 1.
- **Touch** buttons come with the first touch and stay, so a touch take has a run of its own and touches once before it begins.

## What was filmed (2026-12-25)

27 takes at 1920x1080, all looked at as contact sheets; `tools/trailer.py --list` names them.

- Every pair ended at the same place but the 30 fps one, which is at most a game frame off its 60 fps partner at the end.
- `c1-wide`: a flat blue patch beside the wreck at pictures 110 to 135, at 4:3 too; cut around it.
- Left out: draw distance (no such option), loading removal (nothing to compare it with), and the plane levels of Crash 3, whose sky ends
  inside the 16:9 margins (issue 0060).

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
