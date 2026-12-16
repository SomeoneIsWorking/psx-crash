---
id: 52
title: "Boot logos hold for seconds before Start skips them"
status: open
symptom: From boot with Start pressed, the menu still takes about 9 s (Crash 1), 10 s (Crash 2) and 20 s (Crash 3) of logos and flybys
state_items: S018
tags: crash1,crash2,crash3,start-skip
created: 2026-12-16
updated: 2026-12-16
---

# 0052 — Boot logos hold for seconds before Start skips them

Measured 2026-12-16 on `main` (hidden, unpaced, `scratch/startskip/`): each title from boot, idle and with Start
pressed every 32 pad frames (`PSXPORT_FORCE_BUTTONS=FFF7`), shots every 50-100 presents.

- Crash 1: the title state word `g_island_cam_state` (0x800618D4, `Title_RequestState`, crash-bandicoot-decomp
  `src/main/engine/state.c`) goes SCEA 10, Universal 7, Naughty Dog 8, menu 5. Idle: 7 at host frame 153, 8 at 311,
  5 at 617. With Start: 7 at 65, 8 at 161, 5 at 257. Every screen answers Start, each only after a hold; the stores
  come from 0x800167A4, GOOL code of the screen's object.
- Crash 2: title menu at about present 300 with Start against 800 idle (SCEA, Universal, Naughty Dog, flyby).
- Crash 3: about present 600 against 1,000; the Naughty Dog crate opening and the clock still play with Start held.

The retail games skip, so the screens are not unskippable. What remains is each screen's minimum hold before its
GOOL object takes the press. Shortening it means reading those GOOL objects (each title's logo objects and the
event or state they move to on the press) and sending that event at the first press, one screen at a time.

## Crash 1 (2026-12-16)

Read in crash-bandicoot-decomp `src/gool/GamOC.gool`: the logos are GamOC subtypes 19, 17 and 14 (states 12, 11
and 13). Each trans block stores the next screen into GOOL global 18 (`g_island_cam_state`) on Start once 60 frames
(data[178]) have passed, or by itself after 150; Title_Update then fades to it. `crash1::LogoSkip` stores that same
screen on the frame after the press the guest saw (`g_pad_driver_state` slot 0's pressed word, Start 0x0800),
whatever the hold. Hidden, Start pulsed every 32 frames: Sony presents, Universal and Naughty Dog each leave on the
first pulse, the menu shows by host frame 120.

## Crash 2 (2026-12-16)

Read from the title scene's NSF (`S3/S000003C.NSF`, TitOC, through crash-bandicoot-decomp's `gool_lisp.py` with
Crash 2's opcodes 47 to 70 mapped onto Crash 1's): TitOC's root (state 0) spawns the Universal logo (subtype 2,
state 7), the Naughty Dog logo (subtype 6, state 8), the flyby (subtype 15, state 9) and the title (subtype 19,
state 15), waiting for each one's event 3584. Each of the first three trans blocks takes Start (pad 0x083840) only
after its hold (data[44] 90, data[28] 60, data[83] 81 frames), then fades its sound and sends 3584; the title's hold
is 3 frames. `crash2::LogoSkip` changes the three hold compares to compare against 0 in the resident TitOC (old
words checked) when a TitOC object is spawned, so Start takes each screen's own exit from its first frame. Hidden,
Start tapped every 16 frames: the menu shows by host frame 109 (was about 300).

Crash 3 remains.

