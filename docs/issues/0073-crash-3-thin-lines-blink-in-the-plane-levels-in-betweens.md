---
id: 73
title: "Crash 3: the thin line an object's script draws is missing from the in-betweens"
status: open
symptom: "In the plane levels 0x17 and 0x1F a 7-pixel line (a shot's trace) is drawn on every second picture only"
state_items: S007
tags: crash3,fps60,interpolation
created: 2026-12-25
updated: 2026-12-25
---

# 0073 — Crash 3: a line drawn by an object's script is missing from the in-betweens

Found by issue 0072's check of a replay at t = 1 against the real frame: in scenes 0x17 (257 of 394 frames) and 0x1F (382 of 394)
the replay lacks exactly one line and its draw mode packet; everything else is equal. Until 0072 these levels showed no in-betweens.

## Cause

GOOL op 0x51 (handler 0x80039C78, a place in the interpreter that ends with a jump back to its loop, 0x80038E80) links a line between
two of the object's vectors straight into the ordering table while the object's script runs. A replay runs no object logic, so nothing draws
the line again. In the level files the op stands in BarOC, ZeppC, VLAOC, FruiC and PartC, mostly as `0x51E17E08`: from the position
(+0x60) to the vector at +0x9C, in the colours at +0x28 and +0x34.

## Next

The replay has to know which objects drew a line in the tick. The handler is reached by `jr`, so it cannot be an override
(psxport `AGENTS.md`, Image-scoped native calls); a line's object need not be queued, so `Gfx_QueueObject` does not see it. Once known, the
line is the op run again for that object, with +0x9C blended as the position is.
