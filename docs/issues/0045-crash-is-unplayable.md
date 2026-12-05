---
id: 45
title: Crash is unplayable
status: open
symptom: "User report: Crash is unplayable"
state_items:
tags: crash1,user-report
created: 2026-12-03
updated: 2026-12-05
---

# 0045 — Crash is unplayable

User, 2026-12-03, Fedora (feedback report `20261203-200917-crash-is-just-unplayable`, Crash Bandicoot): Crash is unplayable, and fullscreen cannot be turned on either

## Reproduction

The report folders (`~/.config/psxport/bug-reports/20261203-200917-crash-is-just-unplayable` and the others named) hold the screenshot the user marked (`screen.png`),
the machine state at the report (`state.bin`, loaded with `PSXPORT_LOAD_STATE`) and the input up to it.

Not yet reproduced.

Note (2026-12-05): this report was made on the stale 13 November binary the shortcut launched (issue 0046), not on what
`main` held that day; it has to be reproduced on the current build.

## Where it stands (session transcripts, 2026-12-05)

Transcripts (2026-12-05): no user remark after the report and no reproduction on a current build. Its fullscreen half is issue 0046 (resolved by 7355d44, waiting on the user's check); "unplayable" stays open until reproduced on `main`.
