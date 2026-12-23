---
id: 0061
title: Infinite lives
status: done
created: 2026-12-23
---

# 0061 — Infinite lives

The user (2026-12-23): lives are useless in Crash too (psxport plan 0267).

A setting in the port's menu, off by default, for all three games. The player's script (`WillC`) carries the count while
a level runs, tests it at a death and takes one or goes to the game over (each decomp's `docs/notes/player-lives.md`).
`crash::SpareLife` finds that routine in the resident script and changes two words: the test never leaves for the game
over and the taking takes 0. The count on screen is unchanged, life crates still give lives, and the words go back when
the setting goes off.

Holding the global counter between frames does not work: the script's own copy is what runs out.

Seen with the count at 0: eight deaths in Crash 2 (scene 0x11), four in Crash 3 (scene 0x0A), three in Crash 1 (scene
0x09), no game over. With the setting off Crash 1 reaches its game over.
