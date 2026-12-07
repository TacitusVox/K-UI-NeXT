<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament diagnosis evidence

For [the diagnosis](../../cdda-unreal-diagnosis.md). No game bytes are kept here.

| File | What |
|---|---|
| `ut_transfer.py` | Reads the owner's launcher privately; prints its digest, two constants' addresses, the hand-over spans and the lease |
| `ut-transfer.txt` | Its output, 7 December 2026, with `docs/evidence/cdda-sakatsuku-diagnosis/sweep.json` |

## Files the owner supplied, 7 December 2026

Copied by the owner from their own US disc (T15125N) with a GDI extractor.
Kept privately in scratch; never committed.

| File | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| `GINSU.INI` | 365 | `888649db` | `7de52b2131d02d0d9de0359eb07a9164063ea5719f0063612c1549eb88bd164e` |
| `GINXFER.BIN` | 8,436 | `688c64ed` | `fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3` |
| `UTDC.BIN` | 2,609,020 | `46509b88` | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` |

- The sizes match the disc's file list.
- `GINXFER.BIN` is byte for byte Quake III's (the same SHA-256 as in
  `docs/evidence/quake3-runtime-audit-2026-10-15.md`).
- `GINSU.INI` names `UTDC` as the first and default program
  (`\UTDC.BIN`, FirstGDDA 4), `\GINXFER.BIN` as the transfer, and a second
  entry, `PWBROWSER`, that runs `\2_DP.BIN` (FirstGDDA 4).
- Nothing has been studied in these files yet.
