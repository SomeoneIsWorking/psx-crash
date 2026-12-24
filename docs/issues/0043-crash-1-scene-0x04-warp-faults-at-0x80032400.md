---
id: 43
title: "Crash 1: a warp to scene 0x04 faults in guest code at 0x80032400"
status: resolved
symptom: the product aborts (exit 139) about a second after `warp scene 0x04`, from the title or from scene 0x03
state_items: S011
tags: crash1,crash,warp
created: 2026-11-14
updated: 2026-12-24
---
Reproduce: `scratch/c1cull/diffrun.py <tag> 04` (boot, `warp scene 0x04` once the loop runs, 6 s), or `03 04`. The log's
last line is `[crash-frame:error] frame N left guest execution at 0x80032400 with fault ... (Lightrec execution fault)`,
then exit 139, on every run. It happens with `crash1::ObjectCull` unregistered too (2026-11-14, `03 04 05`): not that
owner's. 0x80032400 is inside `Title_Loading` (0x800322CC, 130 words, the loading splash; crash-bandicoot-decomp
`docs/names.md`). Every other scene in the
warp catalogue loads (0x03, 0x05..0x39, 2026-11-14). Not traced.

## Cause

`Ns_Init` calls `Title_Loading` at each level load to draw the loading picture that follows the level's directory. It
reads a flag, a width and a height from the NSD at 0x40C, 0x410 and 0x414, then walks width x height palette bytes.
`S0000004.NSD` is a leftover on the disc in an older format: 2,160 bytes, a 0x408 header and 141 entries of 8, without
those fields. The routine takes entry-table words for them (width 47, height 671,097,453) and walks off the end of RAM.
Every other NSD on the disc holds either a 432x144 picture or a size of 0 (0x26, 0x2D, 0x38, 0x39). The code and the
data are the game's own; the moment of the warp does not matter (12 of 12 warps fault, from frame 30 to 1500).

## Only the debug warp asks for it

The scene request word is written by the game over (0x19), the return from a bonus round or a demo (the level left),
`Ns_Init` (none) and GOOL's `level-op` 9. In all 193 distinct GOOL programs of the disc's 91 files, op 9 is given 0x19,
0x2D, 0x20, 0x1D, 0x12, 0x0E, 0x0C, 0x0A, 0x38, 0x29 or 0x39, the island map's level list (`IsldC`) or the bonus rounds'
(`DispC`: 0x24, 0x25, 0x33, 0x34). None is 0x04. In the port only `SceneWarp::apply` writes the word.

## Fix

`SceneTable::leftovers` names the scenes whose files the game cannot load, 0x04 for Crash 1. The warp refuses them and
its list no longer shows them, so `warp N` numbers above 0 are one lower than before.

Checked on Linux: 0x04 is refused and the game goes on, and all 43 listed scenes load when warped to one after another,
5 to 500 frames apart, starting 30 frames after boot.
