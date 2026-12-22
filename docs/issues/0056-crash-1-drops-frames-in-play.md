---
id: 56
title: "Crash 1 drops frames in play"
status: open
symptom: "User report: fps drops"
state_items: S007
tags: crash1,performance,user-report
created: 2026-12-22
updated: 2026-12-22
---

# 0056 — Crash 1 drops frames in play

User, 2026-12-21, Fedora (report `20261221-155727`, Jungle Rollers, aspect wider than 4:3, 60 fps on): fps drops.

The report's draw list holds 6,363 world polygons, most of them the margin drawer's own by issue 0055.
