---
id: 1
title: Guest addresses from the decomp symbol map
status: done
created: 2026-11-13
---

# 0001 — Guest addresses from the decomp symbol map

RE knowledge lives in the decomp repository; the port reads its guest addresses from the decomp's symbol map as
generated constants, never a hand copy.

| title | decomp | symbol map | names in code |
|---|---|---|---|
| Crash 1 `SCUS_949.00` | `external/crash-bandicoot-decomp` (our fork; no licence) | `configs/USA/sym.main.txt` | `crash1::exe::` |
| Crash 2 `SCUS_941.54` | `external/crash2-decomp` (our fork; GPL-3.0) | `config/symbol_addrs.txt` | `crash2::exe::` |
| Crash 3 `SCUS_942.44` | `external/crash3-decomp` (ours, MIT) | `config/symbols/scus_942.44.txt` | `crash3::exe::` |

## Design

`external/symbol-constants` (github.com/SomeoneIsWorking/symbol-constants, shared by every port) reads each decomp's
`config/images.toml` during the build and writes one header per map under `build/`.
`titles/<t>/entry/executable_symbols.h` gives it the short name `exe`.

- Names are the map's. A name found wrong is changed in the decomp; each decomp's `docs/our-names.md` lists what the
  names rest on, and in Crash 1 the upstream names that mislead.
- A place inside a routine is `exe::Routine + 0xNNu`, a routine's range ends at `exe::Routine_size`, and the world
  renderer's instruction counts are `run(exe::Routine, first, last)`.
- `executable.json` holds only the disc's identity: hashes, the PS-X EXE header, the region markers.

A new address goes into the decomp's map first (a decomp commit, with the submodule bump in the port change that uses
it).

## Progress

- 2026-12-23: Crash 3, then Crash 1. Every object file is byte for byte what it was, except three words of the two
  `entry/facts.cpp`: the hand-written ends of Crash 1's `CORE_Loop` (0x80012560, really 0x80012580) and Crash 3's
  `Gfx_EndFrame` (0x80016CE8, really 0x80016CE4) were wrong. Nothing but a range check reads them.
- 2026-12-23: Crash 2, with 55 names given in its decomp's C and map together (the retail SHA-1 holds). Every object
  file is byte for byte what it was. Each game was warped into two or three levels after its change.
