---
id: "0098"
title: "Crash 2: the music does not fade while a floating head talks"
status: resolved
symptom: "warp room music plays on at full volume during the talking heads"
state_items: [S010]
tags: [crash2,audio,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

The original fades it out.

## Cause and fix (2026-12-30)

The port wrote its music setting into the game's volume word at every frame, over the fade the heads' script makes. The word is now left alone
while the game holds it lower itself (`crash::GameOptions`). Crash 3's heads and Crash 2's other fades (GamOC) had the same fault.

Seen in the warp room, 0x2: the volume word goes to 0 as Cortex's head starts to speak, stays there for its 11 seconds and is back at the setting after.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
