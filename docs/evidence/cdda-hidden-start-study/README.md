<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Marionette Handler (Japan) and Seventh Cross Evolution (US), "SDK not recognized"

For [the study](../../cdda-hidden-start-study.md), 25 December 2026 (UTC). Host work only: nothing here ran on a
console, no reader and no K-UI was built, and no source changed. The programs are the owner's: they are read in place,
and this folder holds addresses, sizes, counts and hashes only.

The numbers in front of the games are their folder numbers: 714 Marionette Handler, 1108 Seventh Cross Evolution (US),
715 Marionette Handler 2, 1107 Seventh Cross (Japan). The last two play today and stand beside the first two as controls.

## Run all of it

```
bash run.sh REPO CORPUS SCRATCH STANDARD_BUILD DIRECT_BUILD OUT
```

| Name | What it is |
|---|---|
| `REPO` | This repository with `.deps` and commit `8f2bfe5d` in it. Nothing in it changes |
| `CORPUS` | The folder that holds `library.json` and `games/` |
| `SCRATCH` | An empty folder outside the repository, about 300 MB. It will hold launch records and the game's own words in them: delete it afterwards |
| `STANDARD_BUILD` | A finished build folder of the everyday reader: `bash ../cdda-run-fix/build.sh standard DIR` |
| `DIRECT_BUILD` | A finished build folder of a reader with the DIRECT32 restart: recipe `g` of the same folder, or any made with `TOY_HEAP_DIRECT=1` |
| `OUT` | Where the texts go. Compare them with `outputs/` |

It takes about ten minutes. One step can be run alone: its commands are in `run.sh`, numbered as below.

## The files

| Step | Files | What they show |
|---|---|---|
| - | `restart-callers.patch`, `fit-row.patch`, `kui-rows.patch` | The proposed change, as prototypes: the reader's restart row for Marionette Handler, the reader's memory row for Seventh Cross Evolution, and K-UI's two layout rows with their route. Not applied to the tree. They apply with `patch -p1` at `8f2bfe5d`, and on Cleopatra Fortune's branch at `a2eb65f4` |
| - | `trees.sh`, `build.sh` | Two copies of `8f2bfe5d`, one with the three patches, and this study's host programs from each |
| - | `run.sh`, `SHA256SUMS` | Every step in order, and the checksums of this folder's files |
| 1 | `facts.py`, `outputs/facts.txt` | Who each program is; who names each of the two start-up routines the library holds; how far each routine is from K-UI's tables; every start of the memory pool; the sound drivers; who asks for a CD track |
| 2 | `counts.py`, `outputs/counts.txt`, `outputs/admission.txt` | The same question over all 426 programs, how many share the two games' forms, the step that refuses each game today, and which programs change with the two rows |
| 3 | `records.c`, `outputs/records.txt` | The whole launch record K-UI would make, and the same record read back with K-UI's code as it is today |
| 4 | `model.sh`, `bind.c`, `outputs/model.txt` | Each game's own start-up beside the reader's memory, then the reader's live check of the controller library on the memory that start-up leaves |
| 4 | `movie_work.py`, `outputs/movie_work.txt` | The largest single request each game makes of its memory pool: the movie player's work area, worked out by the game's own library |
| 5 | `lock_uses.py`, `outputs/lock_uses.txt` | Every use of the lock that Seventh Cross Evolution's row is about |
| 6 | `reach.py`, `outputs/reach.txt` | Which routines and which hardware Marionette Handler's set-up and tear-down of a mode reach |
| 7 | `fit_row.c`, `fit_row.sh`, `outputs/fit_row.txt` | The memory row through the reader's own headers, and which per-program tables name any of the four games today |
| 8 | `restart_callers.py`, `outputs/restart_callers.txt` | Marionette Handler's five callers, its own memory routines and the reader's own restart code together, in the SH model of `tests/test_native_heap_restart.py` |
| 9 | `reader_objects.sh`, `outputs/reader_objects.txt` | What the two switches change in a reader build, without building one |
| 10 | `routes_rows.sh`, `routes_differ.py`, `outputs/routes.txt` | K-UI's real launch answer for all 426 programs, before and after, with the new reader's route and without it |

## What to know before trusting it

- **The texts in `outputs/` come from one run of `run.sh`** from an empty folder, with the finished reader builds of
  earlier rounds as `STANDARD_BUILD` and `DIRECT_BUILD`. A second reader found that `run.sh` as first written stopped at
  step 2 (`records` answers 1 when a program has no record), corrected it, and ran all of it again from an empty folder:
  all 12 texts are the same.
- **`model.sh` runs the game's code, not the reader's.** It makes the allocator calls the reader's stage makes, in the
  same order. It has no interrupts, no drive and no graphics chip. For Marionette Handler it steps over the graphics set-up
  (`8C018846` to `8C018A70`) and one wait in the library, so what the skipped part does is read, not run. The emulator is
  `../cdda-odd-yamazaki/model.sh`'s; the script checks its SHA-256. Its 16 MB memory files hold the programs and are
  deleted after each check.
- **In the model nothing catches Marionette Handler's second memory start**, so its last lines show the game taking the
  reader's memory back. That is the fault, not an error of the model. Step 8 is the same start with the reader's code.
- **`restart_callers.py`** runs a linked handler from another reader build. The patch does not change that handler's source
  (`src/loader/vmu_native_passive_hooks.S`); its block is 8 bytes longer, and the new words come after the ones the
  handler reads. `outputs/restart_callers.txt` is the same with a `TOY_HEAP_DIRECT=1` build and with reader `g`'s (recipe `g`
  needed a correction in the script, made by the second reader). The real reader still has to be built and run through the
  same tests (the study's host check 3).
- **`counts.py`** counts a routine as named when a load that is followed by a call, or a branch, reaches it. "Neither" also
  holds programs whose library is too old or too new for these two routines.
- **`reach.py`** follows calls whose target is a constant. The calls it could not follow are counted in the text.
- **Step 10** uses the everyday reader's file, `../cdda-run-fix/retail-native-cdda-1897440c59f4.kui`, in place of the new
  one, which does not exist yet. K-UI reads the reader's published abilities from that file, and the new reader publishes
  the same ones.
- **The odds and the sizes** on the page are estimates. They rest on nothing in this folder.
