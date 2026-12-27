---
id: 80
title: "The HUD jumps about for a moment as it is called up at 60 fps"
status: resolved
symptom: "Player report: with 60 fps on the HUD moves wildly for a moment when its button is first pressed"
state_items: S007
tags: crash2,crash3,fps60,interpolation,hud,user-report
created: 2026-12-27
updated: 2026-12-27
---

# 0080 - The HUD jumps about for a moment as it is called up at 60 fps

The user, 2026-12-27, passing on a YouTube comment about Crash 2 and 3 at 60 fps. Which HUD part and which game was not said.

Seen in Crash 3 on every press of the button, as the HUD comes in: one in-between shows the fruit, the crate and Crash's face at
their final places, the next but one a crate digit as large as half the picture, while the real pictures beside them show no
HUD yet. Crash 2 does not have it: nothing there is on the screen halfway.

Cause: `crash::ReplayTracks` blended an object from the place it held while it was hidden. Hidden HUD icons wait at height 0
and start their slide at 166, above the picture, so halfway is their place at rest; a digit is spawned hidden with its creator's
scale. `crash::DrawnRuns` now names each object's unbroken run of drawn ticks and an object pairs only within one, in all three
games: an object that was not drawn the tick before is drawn as it is now.

Proof: the press filmed picture by picture (at rest, and again midway), before and after; no in-between shows what neither real
picture has.

Crash 1 draws the press, a run and a stand picture for picture as v0.3.10 does, and `tests/pose_model_switch.py` passes. Not
filmed: 4:3, the HUD called up by a pickup or a broken box, the lives and pause displays. They run through the same rule.
