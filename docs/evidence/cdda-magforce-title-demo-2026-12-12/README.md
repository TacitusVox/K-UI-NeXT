<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: MagForce's title goes to the demo at once, 12 December 2026

This folder supports
[../../cdda-magforce-title-demo-study.md](../../cdda-magforce-title-demo-study.md).
It is a read-only study. No reader or K-UI was built, no source file was
changed, and nothing ran on a console.

The game programs are the owner's and stay private. They are not in the
repository. The scripts print addresses, register names, literal values,
counts and the study's own one-line descriptions of single instructions.

## Inputs

| Input | Bytes | SHA-256 |
|---|---|---|
| MagForce Racing (PAL, T40207D 50, library id 697) `1ST_READ.BIN`, CRC32 `A367AE01` | 537,376 | `afaae83a2631ee61fa0b157373d8094eeeb3f9dfe99fcf661edb7c325c6f3a0c` |
| MagForce Racing (US, T40208N, library id 698) `1ST_READ.BIN`, CRC32 `FF1143D5` | 535,880 | `8daa659f15e1ad90bee424211cefc47bb7e4eda710ab7b74a4ab8f590e391ea3` |
| 697 `IP.BIN` | 32,768 | `a2b35f6c1d33ec6ada90f029da95e90963bfb95626c01521a0d9a98c38b5de2c` |
| 698 `IP.BIN` | 32,768 | `36e4fa16ae188f2094976db6778c742f7ffbfb67faa7c86ab9c0d78e4b90c18e` |
| K-UI `70cec325e38a` runtime, the K-UI of the 11 December run: `docs/evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui` (in the repository) | 3,866,924 | `890b59429fffb6982d1f4388b72c285315e322bb76483d52985695d1ce60ae0d` |
| CD music reader `4cb9553b3834`, the reader of the E run: `docs/evidence/cdda-magforce-stack-round-1/retail-native-cdda-4cb9553b3834.kui` (in the repository; the delivered file, `package-SHA256SUMS.txt:3` there) | 364,140 | `6b6f3400959d5545448f6301bb9bbeb881f175c4f7fb8f179a875d1e3770182f` |
| New dual reader `f8807cb16561`: `build/review9/verify-route/mods/retail-native-dual-f8807.kui` | 290,104 | `09c1480c6c470166b3e584f54218d98679ef4a34a8765d47bde4d2187889481a` |
| Standard physical reader `f8807cb16561`: `build/review9/verify-route/mods/retail-physical-f8807.kui` | 76,336 | `2791f9052bc89fb87103eff71608f3c8e7ab9d04ab470154a43d1b3f21af199f` |
| Standard VMU-On reader `9e3295bcfaec`: `build/review9/route/probe/std-9e3295.kui` | 237,816 | `13791d32f34d65978f489ffd1fdb16a40fb9f6df8da52a2dc8d1f0ba3b1465a8` |
| `tests/sh4_mini.py` (in the repository; imported unchanged by `clock_model.py`) | 18,283 | `ffd4a459001cb4ca23bc18b51853dc8cf9863c2f7a25fa76172ba3b1548467a7` |
| KallistiOS `fcfa7d869471` `kernel/arch/dreamcast/kernel/timer.c` (read, not run) | 11,363 | `f83f610d000f416f0f88030491a93f8934c85d02905c1de1ebdf54abede5416b` |

About these inputs:
- **The modules under `build/`.** `build/` is ignored by Git, so those
  three files are not in the repository. Their hashes are the files the
  owner is expected to have installed:
  - dual `09c1480c...`: `docs/evidence/native-shared-f8807cb/five-vmu-layout.json:513`;
  - physical `2791f905...`: `docs/evidence/native-shared-f8807cb/physical-auditor.json:150`;
  - VMU-On `13791d32...`: `docs/distribution-maintenance.md:14` and
    `docs/startup-fixes-every-reader.md:57`.
- **Which reader ran.** Routing follows
  `docs/startup-fixes-every-reader.md:54-58`. The US run's reader was not
  recorded, so both possibilities were read: New dual, and Standard
  (physical with VMU Off, VMU-On with VMU On).
- **KallistiOS.** The source is at `.deps/kos` (also ignored by Git), at
  the commit `toolchain-checkpoint/manifest.json:4` pins. `exec.c` and
  `init.c` beside `timer.c` were read for the shutdown order.
- **Repository sources** were read at commit `728baf2e`.

## Scripts and what each shows

Run the scripts that read a game program with `python3 -I`. Every script
stands outside the game folders and takes its inputs' paths as arguments.
`-B` keeps Python from writing a bytecode folder beside the scripts.

| Script | Output | What it shows |
|---|---|---|
| `tmu_refs.py FILE...` | `tmu_refs.txt` | For both programs, both IP.BINs, the K-UI runtime and the four readers: every word that names a timer register or IPRA, every load of one, and what the next straight-line instructions do through it. In a K-UI module it also finds the stage's jump into bootstrap 2, unpacked. Main results: the game's only TCOR2 write sits in a routine nothing calls; IP.BIN's TMU2 code lies below `8C00B000`, where K-UI does not enter; K-UI's runtime writes TCOR2 once (`8C1F906C`), beside TCNT2 ← `00BE41F0` (`8C1F906A`); no reader writes a TMU2 register through a literal |
| `title_facts.py E_FOLDER U_FOLDER` | `title_facts.txt` | Both programs, read in place. The title screen's rule instruction by instruction, the pad reader's Start bit, the millisecond clock, the TMU2 routines under it, the caller that turns the flag into the demo, the two screens before the title, and the per-frame drive poll. Then every reference in each whole file to the routines named. It ends `checks: all match` |
| `clock_model.py E_FOLDER U_FOLDER` | `clock_model.txt` | The game's own clock routine run in `tests/sh4_mini.py` against a model of TMU2. It first checks the game's divide routines against Python on 306 cases. Then it shows which registers the game's TMU2 start-up writes, the clock across one underflow, and when the title's rule takes the demo, for the reset reload `FFFFFFFF` and for K-UI's `00BE41F0` |

As run, with `BUNDLE` the owner's CD-audio bundle of 20 November,
unpacked outside the repository, and `REPO` the repository:

    E=BUNDLE/games/697-T40207D-50-MAGFORCE-RACING
    U=BUNDLE/games/698-T40208N-MAGFORCE-RACING
    D=REPO/docs/evidence/cdda-magforce-title-demo-2026-12-12
    cd /tmp
    python3 -I -B $D/tmu_refs.py $E/1ST_READ.BIN $E/IP.BIN $U/1ST_READ.BIN $U/IP.BIN \
        REPO/docs/evidence/cdda-f1-f2-round-1/kui-runtime-70cec325e38a.kui \
        REPO/docs/evidence/cdda-magforce-stack-round-1/retail-native-cdda-4cb9553b3834.kui \
        REPO/build/review9/verify-route/mods/retail-native-dual-f8807.kui \
        REPO/build/review9/verify-route/mods/retail-physical-f8807.kui \
        REPO/build/review9/route/probe/std-9e3295.kui > $D/tmu_refs.txt
    python3 -I -B $D/title_facts.py $E $U > $D/title_facts.txt
    python3 -I -B $D/clock_model.py $E $U > $D/clock_model.txt

All three exited with status 0. Run a second time at the end of the
study, all three gave outputs identical, byte for byte, to the stored
ones.

## How to read the results

- **Original-backed host readings:** `title_facts.txt` and the game
  part of `tmu_refs.txt`. The two programs and their IP.BINs were read.
  Neither program ran, on a console or in a model, except as below.
- **A model of the program's own routine:** `clock_model.txt`.
  - The game's clock routine and its divide routines run in the
    interpreter. TMU2 is a model: Pck/4 at 12,468,720 Hz, reloading
    from TCOR2.
  - The title's rule is replayed from the program's constants (600,
    60,000) at 60 frames a second. It is not executed. Its drawing and
    pad calls were not run.
  - The entry times in that file are the model's own clock. Only the
    differences matter.
- **Linked modules:** the K-UI and reader part of `tmu_refs.txt`.
  - The straight-line follow can miss an access. It does not invent one.
    Each line can be checked against a disassembly at its address.
  - The CD music reader also writes the timer it takes through a
    computed address (`src/loader/toy_wire_stream.c:201-207`), which a
    literal scan cannot see. Its console report says it took TMU1, not
    TMU2, in the run studied.
- **Source and records** are cited by file and line in the study.

## Not run

- No reader build, no K-UI build, no console run.
- No sweep of other programs and no mutation testing (the brief's rule).
- The two screens before the title were not modelled.
- Which GD command each Audio64 entry sends was not traced.
- No second review of the reading.

## Deviations

- During the study the two `disc.gdi` files were printed, and the US game
  folder was listed, with shell tools rather than `python3 -I`.
- The allowed disassembler read both programs and both IP.BINs directly.
  Its output stayed in a scratch folder outside the repository and was
  deleted at the end of the study.
- Nothing from the game files was written to the repository beyond what
  the three outputs carry: addresses, values, counts, and about 40
  single-instruction encodings per program in `title_facts.txt`, each
  checked at its address.
