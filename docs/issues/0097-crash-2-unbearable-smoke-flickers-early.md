---
id: "0097"
title: "Crash 2: the shooter's smoke on Unbearable's secret path flickers before the shot arrives"
status: open
symptom: "the smoke of the lab assistant's bullet flickers ahead of the bullet"
state_items: [S007]
tags: [crash2,graphics,60fps,user-report]
created: 2026-12-30
updated: 2026-12-30
---

Source: psx-crash GitHub issue 7, 2026-12-30, a player at 50% of Crash 2 and 39% of Crash 3. No version or system given; the newest release then was v0.3.11.

## Cause and fix (2026-12-30)

The gun (ABanC) puts out a puff of smoke every 2 ticks that lives about 16. A dying puff's place in the object pool goes to the new puff within the
same tick, so the in-between took the two for one object and drew it midway between them, ahead of the shot. An object now counts as new from its
`Obj_Init` (`crash::DrawnRuns::began`), in all three games.

The fix is in, by reading only; open until it is seen: the gun was not reached.

Released in v0.4.0 and answered on GitHub, 2026-12-30.
