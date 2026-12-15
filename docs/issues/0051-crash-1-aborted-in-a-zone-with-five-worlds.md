---
id: 0051
title: Crash 1 aborted in a zone with five worlds
status: resolved
created: 2026-12-15
---

# 0051 — Crash 1 aborted in a zone with five worlds

User, 2026-12-15: a game crashed on the Ally and they did not recall which. The Ally's crash report `20261212-074616-crash` (Crash 1, widescreen)
ends `[crash1-world-margins:error] zone 0x801EE424 has 5 worlds, past the scratchpad table's 4` and an abort.

Cause: the margin drawer (`titles/crash1/render/world_margins.cpp`) took the scratchpad world table to hold 4 worlds
of 0x40 bytes, from `RMemcpy(zone + 4, 0x1F800100, 0x100)`. `RMemcpy` (0x80033FBC) counts halfwords (its tail copies
one `lhu`/`sh` pair per count), so the copy is 0x200 bytes: 8 worlds, the zone header's `worlds[8]`.

Fix: the table holds 8 worlds.
