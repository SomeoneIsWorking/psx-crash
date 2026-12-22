---
id: 58
title: "Some Crash 1 animations step at the logic rate"
status: resolved
symptom: "User report: some of Crash's animations look not interpolated"
state_items: S007
tags: crash1,fps60,interpolation,user-report
created: 2026-12-22
updated: 2026-12-22
---

# 0058 — Some Crash 1 animations step at the logic rate

User, 2026-12-21, Fedora (report `20261221-155549`): some Crash animations look not interpolated.

The last second shows Crash fall, land and straighten up.

Cause: many animations set a frame every second tick or slower. `PoseBlend` blended across the one tick the frame
changed in, so the pose moved for two presents and stood still for two.

## Fix (2026-12-22)

With fps60 on, a frame the guest holds for 2 to 4 ticks (the wait the anim-frame ops push on the object's GOOL stack) is
reached evenly over its hold, in the real pass too. The pose shown is therefore up to three ticks behind the guest's;
nothing else reads it. Longer holds are rests and are reached in one tick, as before.

Shown hidden on the report's recorded session, the landing: the pixels that change in Crash's box from present to
present go 4728 4071 1484 1602 3679 3500 1333 2541 in the player's build and 4211 3896 2989 3099 3305 2861 2613 3686
in the new one.
