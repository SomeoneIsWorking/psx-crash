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
event or state they move to on the press) and sending that event at the first press, one screen at a time. Parked
2026-12-16: a few seconds a boot against GOOL reading in three titles.
