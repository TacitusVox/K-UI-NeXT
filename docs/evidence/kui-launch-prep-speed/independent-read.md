<!-- SPDX-License-Identifier: GPL-3.0-only -->
# K-UI launch-preparation speed-up: the independent read (15 December 2026)

One independent read at high effort, as the spec requires, of dc992ce6, d92673ce, a2ea2243, the merge 58dc6829,
CONTROL 4a668b1a and the ZIP (SHA-256 `cdb3dd3f4612df9b27ccba59286a1781e8b04efb53d01084643d119e93491e64`).

**Verdict: clean. Nothing blocks delivery.** No way found for the index, the 74 converted loops or K2 to give a
different answer on the console. Packaging matches every claim.

## Confirmed
- All 74 `KUI_SCAN_FOR` sites: start values (all at most 0x53c, fit the 16-bit fallback start), conditions,
  step, class sets and bodies read; no body changes its loop variable; every acted-on first test is in the class
  set; pointer helpers imply WORD; anchors are in their classes; WORD alignment to load holds because every
  caller refuses `load&3`.
- Bounds, odd starts, parity, 128 KiB pages, more than n/4 entries, 255 pages, 4 classes or a failed allocation
  all fall back to today's stepping. The image is `const` between attach and `finished:`.
- Memory: one malloc (largest about 1.32 MB, KOF 2002), no later allocation competes, freed at `finished:` and
  on the disc path, and before any re-attach. Free heap unmeasured; a failure falls back with the same answers.
- K2: the listing and lookup use the same 15 bits; non-ASCII names or a readdir/closedir error make the map
  unknown; a missing folder gives today's answer; the `f_stat` wrapper does not redirect `GMCACHE/`; records are
  published after preparation. K2 cannot skip a name that exists.
- Timing file: append, the 256 KiB fresh start, per-block crc32 line, read back only the appended bytes; a
  failure only logs and continues; the report I/O stays outside `action_to_ready`.
- Room: `.text` ends 8C2202E0, second segment 8C222000, third 8C3CA23C; 106,044 bytes under 8 MiB, 279,564
  under 4 MiB payload. No code depends on the old addresses.
- ZIP: KUI 58dc682931a2 (CRC 86CB1131), CONTROL 4a668b1a8459 (CRC 4DAD7298), reader 713ffc33dbcf (CRC
  E9CBD75C, identical to S5's evidence copy); no KUP, bank, user or game data; README asks no videos, one
  launch per game, one control with its reason, launch-timing.txt once, no Diagnostics photo.

## Findings (records, not code)
1. `scan_index_entries` above 0 in every Part B block is wrong for a stored-record hit (likely C1): no
   discovery runs, so it shows 0. Amended in the delivery record.
2. "Every route that runs discovery gains" is not established: the index build (about five walks) is paid even
   when few walks follow (MDK2 repeat hits, 4 Wheel Thunder's early refusal). Listed under Not established.

## Notes
- A 0 metric has several causes; no separate fallback metric.
- The 426 sweep kept no per-site shadow counts; the disc preflight, fallback path and loops not called there
  rest on this reading.
- The README's way back copies CONTROL, which carries round 2b's delivered (not accepted) rows, not
  5e555cf70a86.
- `docs/gui-lines.json` records 58dc682931a2 as installed before any console run.

## Ran / not checked
Ran: a parser over the 74 sites; one 64-bit host build of `tests/test_native_scan_index.c` (passed, mutations
included); ZIP extract, hashes, `runtime_package.py verify`. Not checked: any console run; a 32-bit host run
(headers missing); reruns of the 426 sweep, shadow, K2 fixtures, reader rebuilds, `check_gui_lines.py`, VGA or
the room script (outputs accepted as recorded); instruction counts for finding 2's launches.
