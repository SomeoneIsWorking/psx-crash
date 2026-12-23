---
id: 0062
title: Crash 1 closes when the player dies on N. Sanity Beach
status: resolved
symptom: "The game closes a moment after a crab hits Crash; the log ends with 'Crash 1 object walk required a completed guest call, but execution exited as budget-exhausted at 0x80013B10'"
state_items: S011
tags: crash1,abort
created: 2026-12-23
updated: 2026-12-23
---

# 0062 — Crash 1 closes when the player dies on N. Sanity Beach

Found while testing plan 0061: `warp scene 0x09`, hold up and jump until the first crab hits Crash. Every run ended there.

## Cause

The player's death asks for a page of the level that is not in memory, and the game waits for the disc inside the
object's script (`Ns_PageTranslate`'s caller, 0x80013B10). That takes more than one field. The owners the draw replay
puts around the object update and its list walk demanded that the call finish inside the turn, and stopped the program.

## Fix

Both hand the wait to the frame loop, which goes on with the walk in the next turn, as Crash 2 and 3's shared owner
already did (`crash::ObjectWalk::forEachList`). Such a frame is shown once, with no in-between.

Seen: the same walk with five deaths, a game over and the way back into the level.
