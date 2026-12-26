---
id: 78
title: "Crash 3: Crash breaks apart for a picture as a spin starts and ends"
status: resolved
symptom: "Player reports: Crash's model breaks for a frame or two after every spin; graphics glitches when spinning"
state_items: S007
tags: crash2,crash3,fps60,interpolation,user-report
created: 2026-12-26
updated: 2026-12-26
---

# 0078 - Crash 3: Crash breaks apart for a picture as a spin starts and ends

User, 2026-12-26: two players of v0.3.9 (Windows 11, NVIDIA) reported it on RecompLauncher, neither naming the game, one of
them also finding widescreen odd without saying how. The user had not seen it and suspected the interpolation.

Seen in Crash 3 on every spin, standing, running and in the air, at 4:3 and 16:9: the one in-between into the spin and
the one out of it show Crash as large torn polygons. With 60 fps off no picture does. Crash 1 and 2 do not have it.

Cause: `crash::PoseBlend::blendPose` compared the models of the two ticks' poses by a word of the vertex frame, and Crash
3's `PoseFacts` named +0xC, which is 0 in every frame: there the animation names the model. The spin has a model of its
own (252 vertices against 309), so the in-between read both models' vertices as one.

The same comparison was too strict in Crash 2: a frame's model word is the entry's id until the frame is first opened and
the entry's address after, so the in-betweens of an animation's first pass were drawn as the later tick.

## Fix (2026-12-26)

The model of a pose is the entry the pose fetch opens for it, block +0x28 in both games. Poses of two models are mixed only
when their frames come from one entry (Crash 3's flag in the plane races is one set of frames drawn with eight models, so
comparing models alone, as the first commit did, made it step); otherwise the in-between shows the later tick's pose. `tests/pose_model_switch.py` counts 2 mixed model changes in Crash 3 before and
none after.

Of about 640 pictures of Crash 3 (spin standing, running, in a jump, twice, a slide, and scenes 0x13 and 0x1F) only those two of each spin
changed. In Crash 2 the first run cycle's in-betweens now lie halfway; Crash 1's pictures are the same. At 16:9 nothing
else looked wrong in those pictures. Not looked at: Crash being hit.

Left in Crash 1, not reported by anyone: the in-between out of a spin shows the whole new model, but facing halfway through the
snap of its angle (0x2AC to 0x800), a direction neither tick has. Nothing is torn. `crash1::PoseBlend` holds the pose there while
the object's rotation still blends.

Released in v0.3.10 (title 9ea70f7, psxport 8389aee5, the Mac packages too). Against the build from before
the fix, its AppImage draws only the in-between into and out of the spin differently, and draws Crash whole there (run, air).
