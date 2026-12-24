---
id: 67
title: The port closes the game when something is not as it was measured
status: open
symptom: "Players keep reporting that Crash closes by itself; each cause so far (0062, 0064, 0065) was one of the port's own checks stopping a game that could have gone on"
state_items: S006, S010
tags: crash1,crash2,crash3,abort
created: 2026-12-24
updated: 2026-12-24
---

# 0067 — The port closes the game when something is not as it was measured

The owners were written with their measured facts as conditions of running: another count of waits, another caller,
another packet or a guest call longer than one field, and the program stopped. A condition stops the program now only when
nothing can go on from it.

## What is left that stops

- Wiring and start-up, which cannot come up in play: a Core with no title runtime or session, an owner asked for that the
  title has no facts for, a step of another Game or out of order, a null boot dispatcher, no title in the catalog, no code
  image at `Gfx_CalcObjectMatrices`.
- A real fault of the guest: an unknown instruction, a fetch outside memory, a turn that runs nothing.

## What goes on

| Was fatal | Now |
|---|---|
| A guest call that outlasts one field: every owner around an original, the port's own calls | `crash::completeOriginal`, `completeGuestCall`: run on past the turn's end; a wait for the disc or a VBlank goes to the frame loop, and the port leaves out what it adds to that call |
| More than two waits in a GpuUpdate or loading swap | each wait is delivered |
| A frame with no wait that the limiter did not skip | one wait's fields are delivered |
| A guest VSync at a place that was not measured | answered as the VSync it is, with the fields it asks for |
| Any other stop at a boundary | one field, and the game goes on from there |
| The loop's end reached with another return address | the routine runs as retail's |
| CNT2 started, or a field delivered, before its setup | the counter waits for its setup |
| The core loop's exit word set | the loop goes on. None of the game's code sets it (`gp_bonus_return`, `g_Quit`): in retail it ends the program |
| The sort list, a zone or a packet not as the margins expect (all three titles) | that entry, packet, batch or zone goes without margins |
| An unknown scene mode or link in `Gfx_DrawWorlds` | the game's own routine draws that frame |
| An object at the eye, or a margin object of an unknown caller (Crash 1) | not drawn |
| A water grid column past the cache (Crash 3) | the cache's last column |
| Menu code or text that is not the title menu's | left alone: no CONTINUE row, no logo skip |

Each writes one warning a run with its numbers (`crash::warnOnce`).
