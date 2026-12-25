---
id: 75
title: "The left stick hardly reaches the diagonals"
status: resolved
symptom: "Player report (GitHub #2): with the left stick Crash walks in straight lines and turns diagonal only at one narrow angle"
tags: crash1,crash2,crash3,input,user-report
created: 2026-12-25
updated: 2026-12-25
---

# 0075 — The left stick hardly reaches the diagonals

Cause: psxport turned each axis into a direction on its own past 22000 of 32768, so both were on together in 6 degrees of a turn only.
Fixed in psxport (its issue 0302): eight equal directions from a push of 16000.

Crash 1 went on having eight directions, from the table `g_move_states` its movement reads with the d-pad's bits. `crash1::StickWalk`
puts the stick's own angle and push in that table's entry while `Gool_ObjectPhysics` runs (psxport plan 0303). Crash 2 and 3 read
the stick's full angle and push already.
