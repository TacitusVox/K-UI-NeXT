<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The early SDK: the card-interrupt table and the pd 1.07/1.09 drivers, 12 December 2026 (evidence)

For [`docs/cdda-early-sdk-study.md`](../../cdda-early-sdk-study.md) and
[`docs/cdda-early-sdk-spec.md`](../../cdda-early-sdk-spec.md). Host study
only. Nothing here was built for a console, nothing here is a console
result, and no source file of K-UI or a reader was changed.

The 426 startup programs are the owner's: the CD-audio bundle of 20
November, uploaded again on 5 December
(`../cd-audio-corpus-2026-11-20/reupload-2026-12-05.txt`), read in place in
the session's scratch folder with `python3 -I`. `inputs.py` hashes all 426
and compares them with the corpus list
(`../cd-audio-corpus-2026-11-20/games.json`): 426 of 426 equal, bytes and
SHA-256. No program bytes are in this folder. The outputs hold corpus ids,
sizes, full SHA-256 of the programs, library versions, addresses, opcodes
of a few words, counts, flags and hashes of code ranges. The disassembly
read for the study stays in scratch; the study quotes a few short listings
with their addresses.

Baseline:
- source `87157b67` (the working branch);
- K-UI `70cec325e38a`, installed;
- CD music reader `87b0cf7e4123`, accepted 12 December; its stage ends at
  `8CED55A8` (the stage end given to the harnesses below);
- K-UI's exit-rule bits `1ff`, as the F-1 study and round 3 used them.

## Host compiles

Three host programs are compiled by `rerun.sh`, each from production
sources included unchanged, to answer the study's questions. None is a
console build:
1. `g3_rows`: the F-1 study's production harness
   (`../cdda-f1-study-2026-12-11/proto/rows_gates.c`) in the round-3
   configuration, run by `../cdda-groups-b-d-after-e1/run_all.py`. It
   gives today's launch check for all 426.
2. `layout_parts`: `layout_parts.c`, which includes
   `src/core/vmu_native_layout.c` whole, so that each of today's layout
   parts can be tried alone on the early driver.
3. `landing`: `landing.c`, today's heap, call, release, exit, pool and
   placement checks with the early driver's submit window given.

## What is here

| File | What it does |
|---|---|
| `shlib.py` | Helpers: word reads, PC-relative literals, the corpus list, and the card-interrupt fingerprints read from `src/core/native_sdk_sci_family.inc` (so no program bytes are stored in the scripts) |
| `sci_survey.py` | Question 2, the table: the early syInt family's parts as `early_family()` reads them, and two other initializer shapes, "loop" and "unrolled", hashed with the default handler's literal as the one hole |
| `driver_survey.py` | Question 2, the driver: the early MDST start window, the server's consumer call with its gate and ready, the manager cell, the static manager, the lock cell, the driver entry, its wrapper and API, the game's call of the API, the server's entry and its callers |
| `field_uses.py` | Question 1: every load of the lock cell and whether a store follows; the use pattern of the field at manager+0x10BC (early) beside manager+0x10C4 (pd 1.50) |
| `layout_parts.c`, `layout_run.py` | Questions 1 and 2: which of today's layout parts (timers, gun, initializer, wrapper, upper, root forms) recognise the early driver's parts |
| `landing.c`, `landing_run.py` | Question 3: where each of the 41 would land if K-UI and the reader knew its table and its driver |
| `tally.py` | The counts, from the outputs above (no program is read) |
| `inputs.py` | The input inventory: all 426 hashed; the 41 listed with full SHA-256 and library versions |
| `rerun.sh` | Rebuilds the three host programs and reruns every count |

## Outputs

In `outputs/`, from one run of `rerun.sh` (about 42 seconds):

| File | SHA-256 |
|---|---|
| `inputs.txt` | `fd99419acd9589d62fc0de20b5391e28317d0ffecc5ccf0269489c9e47beffca` |
| `rows-gates.json` | `aeed8f8b6e3dc473a04e313511c699121f38e63397fa6cc95d1e87bb19aa9a80` |
| `sci.json` | `8b1fffb98c235816f5916d0f9ae7beff3ab8f87a5470afbe1d90ef03d2845f4e` |
| `driver.json` | `077e1dee85d17342b0c1af47d21010e4424aa8103bde8c3b5f4a8584de378144` |
| `field_uses.txt` | `f66161008bc95d23263e7ef6946e4cc206b542d6d4a4aebb24cdb2cc5de05e00` |
| `layout.json` | `5adb9a1dcd215fa05b481a6f8a8f439e6acf2a35fc614ceb1a0166987a258479` |
| `landing.json` | `c68d2f3d9b7f690225c68ec3b080f8286440cea7594b32afbb99bb8af5137657` |
| `tally.txt` | `d8d11c1d5d7cda32e416ef66501c7df8017336064a45741021c2ad3375b4878b` |

An earlier run of the same scripts in a separate scratch folder gave the
same `sci.json`, `driver.json`, `field_uses.txt`, `layout.json` and
`landing.json`, byte for byte, and equal rows. `landing_run.py` with stage
end `8ced5228` (the reader's before `87b0cf7e4123`) also gave the same
`landing.json`, byte for byte.

`tally.txt` is the one to read first. Its sections: 1, today's groups; 2,
the table; 3, the driver, its roles and the game's call; 3b, today's
layout parts on the early driver; 4, where each would land, the 41 one by
one and the 23 soundtrack discs.

## How to run it again

From the repository root, with the bundle unpacked outside the
repository:

    sh docs/evidence/cdda-early-sdk-2026-12-12/rerun.sh BUNDLE OUT

`BUNDLE` is the folder with `library.json` and `games/`; `OUT` is an empty
scratch folder outside the repository. It prints the SHA-256 of each
output; they should equal the table above.

## Read-only checks at the base, for the spec

At `87157b67`, without a build:
- `python3 tests/test_games_native_witness.py` fails at its statement on
  line 121 (the layout step's text from before the layout rules), before
  its pins run. Computed with its own `pinned()`, four of its five pins
  hold; the layout step's does not. That text
  (`src/core/vmu_native_layout.c:755-806`) hashes to
  `23f5ba568654f9134d994ad0055e0a84d5c405b53165af4d02971e82f28f9b7d`.
  The delivery record of F-1 and F-2 round 1 notes the same failure.

## Limits

- `landing.c` runs today's production gates. The table rule, the driver
  family and its layout are the study's design, not code: a program
  "lands in A" when every production gate that exists today passes with
  the early driver's submit window given, its table has a recognised
  initializer, and its game call has a literal layout input that one of
  today's root forms matches. The spec's build must count them again with
  its own code.
- The F-1 model's pools (`model-base.jsonl`) and start order
  (`start-order.jsonl`) are the F-1 study's, read as they are.
- `field_uses.py` compares instruction classes, not meanings. The meaning
  of manager+0x10BC is an inference.
- The pd 1.07 driver was read only as far as question 2 needed; its
  allocator (syMalloc 1.01) was not read.
