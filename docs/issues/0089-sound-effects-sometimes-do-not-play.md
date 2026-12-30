---
id: "0089"
title: "Sound effects sometimes do not play"
status: open
symptom: "now and then a sound effect is missing"
state_items: []
tags: [audio,user-report]
created: 2026-12-29
updated: 2026-12-29
---

A player of v0.3.4 on Windows, on Quiver, passed on by the user on 2026-12-29. No game or sound named. To do: count the sounds a game asks for against the voices that start.

## Found (2026-12-29)

- Crash 2, Turtle Woods, 500 ticks of running, jumping and spinning: the game started 53 sounds and 53 voices were keyed.
  Nothing is lost between the game and the sound chip.
- The game itself leaves sounds out: it has eight voices for effects (16 to 23), and with all busy `Snd_AllocVoice` takes the quietest
  or, half of the time, plays nothing. The original does the same.
- Left: the other games. It needs the game's name, or more voices for the effects (the second sound RAM of psxport 3b8efe2e brings some).

## Second report (2026-12-30)

psx-crash GitHub issue 7, Crash 2: some effects cut out, crates at times, and the sound of leaving a level is wrong now and then.
They also see flickering graphics and textures (0081, fixed after v0.3.11).
