---
id: "0089"
title: "Sound effects sometimes do not play"
status: resolved
symptom: "now and then a sound effect is missing"
state_items: [S010]
tags: [audio,user-report]
created: 2026-12-29
updated: 2026-12-30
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

## Cause and fix (2026-12-30)

The game cuts off a sound, or leaves the new one out half of the time, when its eight effect voices (16 to 23) are all busy. In Crash 2 and 3 the
least important sound now plays on in a voice of psxport's beside the 24 (eight of them, `psx::audio::spu::keepPlaying`) and the new one takes its place
(`crash::EffectVoices`); a looping sound is not moved. Crash 1 is as it was.

Seen in 0x15 with the effects cut to one voice for the test, 150 quick jumps and spins: 34 sounds that would have been cut off played on. In Crash 3, 0x0B, with all eight voices, some did in ordinary play. Not listened to.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
