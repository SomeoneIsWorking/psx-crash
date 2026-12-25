---
id: 76
title: Nothing kept a very full scene inside its packet buffer
status: resolved
symptom: "None reported; the port could draw more than the game's buffer holds and write over what lies behind it"
state_items: S006
tags: crash1,crash2,crash3,widescreen,packets
created: 2026-12-25
updated: 2026-12-25
---

# 0076 — Nothing kept a very full scene inside its packet buffer

Cause: the games build a frame's packets in a fixed buffer (0x16000 bytes, 0x16400 in Crash 2 and 3) and never test its end, and
16:9 draws more objects than they were laid out for.

Fix: with less than 0x8000 bytes free (Crash 1, before each object) or half the buffer used (Crash 2 and 3, before the objects), the
packets built so far move to the host and the buffer starts again (`HostPackets::makeRoom`, psxport 0305).

Left: the object queue of Crash 2 and 3 still drops objects at 0x1770 and 0x1A40 bytes (psxport 0305, phase 3).
