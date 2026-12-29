---
id: 92
title: "Crash 2: a bounce crate gives one fruit a bounce"
status: wontfix
symptom: "Player report: bouncy boxes give one fruit at a time"
state_items: S007
tags: crash2,crates,user-report
created: 2026-12-30
updated: 2026-12-30
---

# 0092 - Crash 2: a bounce crate gives one fruit a bounce

Reported with v0.3.11 (243356); the log is Crash 2's (SCUS_941.54).

The game does this itself. The crate is the object `BoxsC`, subtype 6: each landing on it throws one fruit, and the tenth one breaks it, so ten
bounces give ten fruit. Seen on 2026-12-30 in 0x1E, with Crash dropped on the crate in zone 05 and left alone: 23 ticks from bounce to bounce, the
counter one higher each time, the crate gone at the tenth. The ticks and heights are the same with 60 fps off and on, so nothing the port adds has a
part in it.

Crash 3 differs, which may be what the player compares with: in 0x0B its crate throws two fruit a bounce and breaks at the fifth, ten fruit in all
too, again the same with 60 fps off and on.
