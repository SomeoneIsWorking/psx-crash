---
id: 46
title: Fullscreen cannot be turned on
status: resolved
symptom: "User report: fullscreen cannot be turned on"
state_items:
tags: launcher,fullscreen,user-report
created: 2026-12-03
updated: 2026-12-05
---

# 0046 — Fullscreen cannot be turned on

User, 2026-12-03, Fedora (feedback report `20261203-200917-crash-is-just-unplayable`, Crash Bandicoot): Crash is unplayable, and fullscreen cannot be turned on either

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-200917-crash-is-just-unplayable` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.



## Cause (2026-12-05)

The report's build is `7f731c8+psxport-9ad90835-dirty`: Crash's 13 November commit on a psxport from before fullscreen
existed (psxport 9944a660, 15 November, added the saved choice, the menu row, F11 and Alt+Enter). The user's shortcut ran
that binary on 3 December because `tools/run.py:launch` executed `build/player/crash_port`, while products have built
into `build/player/bin/` since psxport ed7f413b (15 November). The launcher's build check looked at `bin/`, so with
`PSXPORT_RUN_BUILT=1` it found the new build and then launched the stale one left at the old path. Nothing Crash shipped
after 13 November reached the shortcut, so this report and 0045 describe that old build.

## Fix

`tools/run.py` launches `build/player/bin/crash_port`; the stale `build/player/crash_port` is deleted and the player
build rebuilt from `main` (`3178b0e+psxport-d92e3168`). The launcher's plan (`PSXPORT_RUN_BUILT=1
PSXPORT_LAUNCH_PLAN=…`) now names `build/player/bin/crash_port`, whose binary carries the fullscreen row and keys; the old
one had none. Fullscreen itself needs the player's shown window, which agent runs never open, so the toggle is for the
user to confirm (F11, Alt+Enter, or the menu's Fullscreen row).

C-12, Vagrant Story and Crash Team Racing's `tools/run.py` launch the same old path (`build / "<product>"`); they are
other agents' repositories and are reported, not edited here.

Status: resolved by `7355d44`; the toggle itself waits on the user's check in the shown window.
