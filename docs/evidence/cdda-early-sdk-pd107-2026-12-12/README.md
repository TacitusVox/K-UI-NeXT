<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the pd 1.07 study, 13 December 2026

For [the study](../../cdda-early-sdk-pd107-study.md) and
[the spec](../../cdda-early-sdk-pd107-spec.md). A host study. No source
change, no build for a console, nothing run on a console.

## Inputs

- The owner's 426 programs, the CD-audio bundle of 20 November, read in
  place from a scratch folder outside the repository. Corpus list and
  paths: `docs/evidence/cd-audio-corpus-2026-11-20/games.json`, through
  `../cdda-early-sdk-2026-12-12/shlib.py` (`corpus()`), as the early-SDK
  study reads them. Each program's size and SHA-256 are in that list.
  Original-backed: every count below runs on the supplied programs.
- Libraries per program: `docs/evidence/cdda-coverage-plan-2026-12-09/banners.json`.
- Source: this repository at `c15eff6668b8` (round 1's console result
  recorded). Round 1's builds, for reference: K-UI `daa1ec0316e1`, CD
  music reader `2e92c839c1aa` (stage end `8CED59E8`).
- Build defines for the host harnesses:
  `../cdda-groups-b-d-after-e1/DEF.txt` (K-UI's set, with
  `KUI_NATIVE_HEAP_V201`), and `../cdda-groups-b-d-after-e1/stub.c`.

Nothing of the programs is stored here: ids, addresses, offsets, counts,
SHA-256 values and the opcodes of single words only. The scripts hold the
fingerprints they search for (SDK library words, as the repository's
reviewed tables do).

## Scripts

Run from the repository root; Python only as `python3 -I`.

| File | Question | What it does |
|---|---|---|
| `sci107.py` | 1 | Every 0x54-byte window hashed against the unrolled initializer's fingerprint; the early INTEVT stub, its handlers and the EXPEVT stub per program; initializers per program |
| `drv107.py` | 2 | The pd 1.07 submit window over all 426; the driver's parts from it, compared over the ten; the facts the hook rests on |
| `layout107.c`, `layout107_run.py` | 2 | Today's `timers()` and root forms (`src/core/vmu_native_layout.c` included whole) on the ten |
| `heap101.py` | 3 | syMalloc 1.01's initializer, cells, entries, release head, module hash, references, start-up call and a static start order |
| `exit107.py` | 4 | The pd 1.07 exit pair (syBt 1.01), its census and what reaches its windows |
| `design_heap.py` | 3, 4 | Writes `heap_design.c`, a copy of `src/core/vmu_native_heap.c` with the study's three allocator assumptions (`outputs/heap_design.diff`) |
| `landing107.c`, `landing107_run.py` | 4 | Production gates with the design: metadata, the start-up proof, release's head, today's exit check, the five-window scan (plain and island proof), the pool rules and the stage placement |
| `tally107.py` | 4 | The counts and the landing table (reads the outputs only) |
| `dis.py` | | Scratch disassembly of one range; its listings were never stored |
| `rerun.sh` | | All of the above: `sh rerun.sh BUNDLE OUT` |

The two C harnesses are host builds of production sources (`cc`, C11),
not console builds.

## Outputs

`outputs/`, written by `rerun.sh` into a fresh folder and copied here.
A second full run reproduced every file byte for byte (about 31 s).

| File | SHA-256 |
|---|---|
| `sci107.json` | `8f0a8a9776bad4af8dfa8939cbe0eb5cfa148a5e73039bc6ec4bb6cb5d85bda6` |
| `sci107.txt` | `9c067cc2e97e26aa31c12a58d17626f2de20c90f598feb16608098520465d6e2` |
| `drv107.json` | `ba0524babd85bc46ea0e6ccc789b536124bfa62b41e0646d03238b7aa9e2b52d` |
| `drv107.txt` | `096740bcc47353901cf7fb8520e9262d8487c9ed0a82a8daad7241de88c6f96e` |
| `layout107.json` | `6d01246eb74c8773a5e015c87ab96a599ad7467216a1c73793124541dfd354b0` |
| `layout107.txt` | `492f189b68b8535bbc78c9d917bd60e8b81dab171a3a44179c70d4d587f12f9f` |
| `heap101.json` | `0cef576793d51620dce7a6c4dcb8dc1160fd0488fa2f038195f017a5f2a705e6` |
| `heap101.txt` | `9dae052e5887d5446858175dba99ff977e99de39eeca81f1d5227c6dee1f794b` |
| `exit107.json` | `db94e984de2437fe656992a4ec0f1d6c83f3837209b977c4c9e8d62395121275` |
| `exit107.txt` | `c9b9b1a04700e4130f95761f676d0e134a236ef8373b43ebb72d4ca1ee7af162` |
| `heap_design.diff` | `71f3fe78e735ba800f508f37e2248a6ea376cfce24186accd77590a039d14a15` |
| `landing107.json` | `b2adb7d3720a8d53ec206f6c03fcfad921fbbb8946a06b1dee909c061345b4d7` |
| `tally107.txt` | `0f2322757cf99d11199f45c0878d90f69af6939b697448bf983317a8da4926ba` |

`landing107.txt` and `layout107.txt` are the runners' one-line counts.

## Corrections to the early-SDK study

- The unrolled table's pad: the 9 programs with `58a8629b…` have `FFFF`
  before the literal; Monaco Grand Prix Racing Simulation 2 (753) and
  Dream Passport (292), with `d55fa601…`, have `0000`. The early-SDK study
  had them the other way round (`sci107.json`, `pad`).
- The TMU dispatchers match today's witness in all ten. What fails in
  today's `timers()` is TMU1's registration order (`drv107.json`,
  `timer1`).
- Monaco's root, an addition rather than a correction: none of today's
  first-pass root forms finds it, as the early-SDK study says; layout
  rule D2 does (`layout107.json`).

## Limits

- The field-by-field reading of the driver's manager (study 3.3) was done
  by hand on PenPen 868's disassembly (`dis.py`, not stored). The scripts
  show the parts are the same code in all ten, not what each field means.
- The start order is a static read (a routine reached by calls), not a
  run. The F-1 start-order model reached none of the ten.
- The designs are run as a copy of one production file
  (`heap_design.c`) and as stand-ins in `landing107.c`. The table rule,
  the driver family, the exit rule and the RAM-end tolerance are not
  code here: the tally assumes them as the study states them.
- Godzilla Generations' and Monaco's start-up calls are read by hand in
  the study; no harness proves them.
- Nothing here ran on a console.
