---
id: 67
title: The port closes the game when something is not as it was measured
status: resolved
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

## In psxport

Its aborts that play can reach, for its owner to decide: a host packet put before a node the table's walk never enters
(`HostPackets::endWalk`) and a full host packet store; a record, colour table or upload pool that is full
(`FrameRecord`); a GP0 word behind an unfinished VRAM read (`GpuDevice::gp0`) or a stream the record cannot follow
(`Gp0RecordTap::desync`); a replacement or a move the packet cannot take (`ordering_table.cpp`); a VRAM read-back the GPU
refuses; every record slot held (`FramePresenter`); an unmapped guest read. `callGuestNow` and the `...ToReturn` calls
stop by design; this port keeps them for start-up, the GTE's small leaves and the world modes' setup, none of which can
wait or outlast a field.

## Sweep

Every scene of the three discs by `warp`, 16:9, in-betweens on, infinite lives, moving, jumping and dying in each, with
the loading picture's flag word set in Crash 3. Crash 1: 0x03-0x39. Crash 2: all 37 scenes, the levels again from two
spawn points each. Crash 3: all 42. Then the game over screens of Crash 2 and 3 with the lives run out (Crash 3 with YES
and NO). No guest call outlasted its turn (`PSXPORT_DEBUG=crashcall`) and none of the warnings above was written. Two
scenes ended the program, both only by the debug warp:

- Crash 1's scene 0x04 stops at load: `UNMAPPED RAM read8 @ 0x80800000` in `Title_Loading`. Its `S0000004.NSD` is a
  leftover of 2,160 bytes in an older format, without the loading-picture header that routine reads (the others are
  about 66 KB). No level is known to lead to it. It is a real guest fault, and psxport stops on an unmapped read by design.
- Crash 3's scene 0x3A asks for scene 0 at its end, and the level load stays in the game's own trap until the watchdog
  ends the program (issue 0030). The scene comes from a GOOL global that the warp leaves at 0; every way the game itself
  has into 0x3A writes a real scene there first (crash3-decomp `docs/notes/scene-loads.md`). With the levels' value in it
  the screen ends in the warp room.

The sweep covers the start of a level and its first deaths, not a whole level played through.
