---
id: 59
title: "Crash 3's title stays black or half built when Start is pressed during it"
status: resolved
symptom: "the title menu comes up on a black screen, or over a logo that stopped halfway"
state_items: S007
tags: crash3,title,start-skip
created: 2026-12-23
updated: 2026-12-23
---

# 0059 — Crash 3's title stays black or half built when Start is pressed during it

The change that lets Start leave the boot logos at once (`FrontEndFacts::logoHolds`) also took the holds off the clock
(TitOC subtype 5, state 12) and the title (subtype 6, state 35). The camera moves to the title's place while the clock
is up; the title's pieces are spawned two fields after its scene starts and fly together over about 480 fields. The
menu's state stops both where they are. A Start on the title's first fields left a black screen, a later one half a
logo, and one on the clock left the logo too low for good (still so 20 seconds later). With both holds kept the camera
lands about 12 seconds after the menu comes up. Found by the selector, whose way to the title presses Start on every
fourth pad frame.

Fix: the clock and the title keep their own holds, as on the console. The Universal logo and the Naughty Dog crate
still leave at once.
