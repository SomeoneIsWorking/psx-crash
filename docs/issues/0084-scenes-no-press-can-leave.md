---
id: 84
title: "Boss entrances, the crate count and the map's camera rides cannot be skipped"
status: open
symptom: In these scenes no key skips; Esc opens the port's menu (Crash 1) or tries the pause and then opens it (Crash 2 and 3)
state_items: S018
tags: crash1,crash2,crash3,start-skip
created: 2026-12-27
updated: 2026-12-27
---

# 0084 — Scenes no press can leave

Every scene of the three games was warped to and watched on 2026-12-27. Each film, logo, demo and talking head leaves on
Esc, Enter, Space and the pad's Start and Cross (`crash::FilmSkip`, `game/front_end/film_skip.*`). What is left has no
end of its own to take, because its last step is the start of play and not a scene request:

- **Boss entrances**, 3 to 10 seconds. Crash 1: Papu Papu (0x0A), Ripper Roo (0x17), Koala Kong (0x21), Pinstripe (0x08),
  N. Brio (0x1B). Crash 2: Ripper Roo (0x06), the Komodo brothers (0x08), Tiny (0x03), N. Gin (0x09). Crash 3: Tiny
  (0x06), Dingodile (0x03), N. Tropy (0x04), Cortex (0x07). The boss's own GOOL code walks the camera and the boss to the
  fight, one animation after another; jumping over it would start the fight with the boss out of place.
- **The crate count after a Crash 1 level** (0x2D): the missed crates fall one by one, and only then does GamOC's state 18
  test Start and Cross. Longer with every missed crate.
- **The camera between the islands of Crash 1's map**: IsldC moves it along the path in one trans block.

A skip for a boss needs each entrance's states read, and the fight's first state entered with the camera at its path's
end. The crate count needs the box drops of GamOC and BoxsC read; its end state is known.
