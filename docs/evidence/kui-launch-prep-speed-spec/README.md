<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: K-UI launch preparation speed spec

For [kui-launch-prep-speed-spec.md](../../kui-launch-prep-speed-spec.md). Made 15 December 2026 (CST) at
`d95b3d6e`. Host counts only. No console run. No game bytes: the originals were read in place, with
`python3 -I` for the corpus list (`docs/evidence/cdda-b2-study-2026-12-05/corpus.py`, the 426 bundled
programs). The outputs hold ids, sizes, counts and K-UI's own log lines.

Tags as in the spec: [count] a host count; [estimate] arithmetic on counts; [code]; [inference].

## Files

| File | What |
|---|---|
| `kspeed_count.sh` | the before counts. The diagnosis's `kprep_run.sh` with the S5 reader `713ffc33dbcf`, S2's and round 2b's K-UI switches, and `REPO`/`MODULE` from the environment. It builds the diagnosis's `kprep_count.c`. |
| `kspeed_lines.sh` | the line split and the after estimate: an `-O0 --coverage` build of the same harness, callgrind per-line counts, gcov per-line counts, `lines.py`, the prototype, `after.py`. It gathers the commands run for the spec into one script; the outputs below came from those commands. |
| `lines.py` | splits each scan file's instructions into walk lines (run at least H/10 times, H the halfword count) and candidate lines. |
| `after.py` | the after model [estimate]: candidate and unmatched lines kept; walk lines scaled by the posting share of their loop kind x 1.5; plus the prototype's build count. Needs `SRC_DIR` (the `src/core` of the tree). |
| `refcount.py` | reference and anchor counts in one executable (used for V8's first 3,400,128 bytes). |
| `index_proto.c` | a scratchpad prototype of the index's building step only, kept as the record of its count. Not repository code (spec 3.4). |
| `loop-inventory.md` | the whole-image loops, their first tests and classes. |

## Outputs

| File | What |
|---|---|
| `outputs/before-cdda.jsonl` | CD music route, `713ffc33dbcf`: V8, DM, SW (PAL and US), F1 RC, Suzuki (PAL and US), Ms. Pac-Man. Result, log lines, names asked, stored, and inclusive Ir of the named functions [count]. |
| `outputs/before-vmu.jsonl` | Virtual VMU On (`VMU=1`): ChuChu Rocket!, Shadowman, Ms. Pac-Man, F1 RC, Dave Mirra, V8 [count]. |
| `outputs/lines-cd.jsonl` | walk/candidate/unmatched split of builder and extent, CD music route [count]. |
| `outputs/index426.jsonl` | per program of the 426: bytes, halfwords, index entries, 4-byte index bytes plus the prototype's 128 KiB table, and entries per class [count]. |
| `outputs/after-est.jsonl` | per program and route: before, the walk split by loop kind, the posting ratios, the prototype's build count, and the after estimate [count and estimate]. Its walk split replaces an earlier VMU-route split made with a line-counting fault, which is not kept. |
| `outputs/seconds.txt` | the same in seconds at 10.57 ns per host instruction (10.03 to 10.91) [estimate]. |

## Commands

From a clean checkout as `TREE`, a scratch `WORK`, and the corpus folder in `B2_CORPUS`:

    B2_CORPUS=... bash kspeed_count.sh TREE WORK/cd 1399 1400 206 207 1232 1233 425 1284 1285 765 > before-cdda.jsonl
    B2_CORPUS=... VMU=1 bash kspeed_count.sh TREE WORK/vmu 155 1112 765 425 206 1399 > before-vmu.jsonl
    B2_CORPUS=... bash kspeed_lines.sh TREE WORK/cd cd 1399 206 1232 425 1284 765
    B2_CORPUS=... VMU=1 bash kspeed_lines.sh TREE WORK/vmu vmu 155 1112 765 425 206 1399

`index426.jsonl`: `index_proto EXECUTABLE ID` over the 426 (`paths.tsv` from the corpus list as in
`kspeed_count.sh`, every id).

## Key numbers

- V8 CD music: scans 1,180 M before, about 156 M after; discovery about 37 whole passes [count, gcov].
- Walk lines are 95 to 99% of discovery's instructions on every row [count].
- Index entries per halfword: median 0.235, max 0.383. Size with 2-byte paged offsets: median about
  0.30 MB, max 1.32 MB (The King of Fighters 2002) [count and arithmetic].
- The prototype builds V8's index in 47.7 M host instructions [count].
- V8 references in the first 3,400,128 bytes: `bra`/`bsr` 12,470, conditional branches 18,438, `mova`
  2,318, `mov.l` 25,370, `mov.w` 11,772, RAM-area pointer words 18,871 [count, `refcount.py`].
