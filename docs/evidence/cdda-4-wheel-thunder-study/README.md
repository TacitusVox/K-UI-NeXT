<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: 4 Wheel Thunder (cause 2)

Scripts and outputs behind
[`docs/cdda-4-wheel-thunder-study.md`](../../cdda-4-wheel-thunder-study.md).
Host work only; nothing ran on a console. The outputs hold addresses,
sizes, hashes, counts and answers. The two programs are private: they are
read in place and never copied. Nothing here changes `src/`: the trials
are written into scratch copies.

## Inputs

- The source tree at `d6d839b8`, with its toolchain in `.deps`. The
  scripts also run on newer source: the second reader ran `lines`,
  `launch`, `route` and `short` on `691b5806`, with the same answers.
- `B2_CORPUS`: the unpacked CD-audio corpus of 20 November 2026. Folders
  007 (PAL) and 008 (US), each with `4WT.BIN` and `IP.BIN`; 15 other
  programs for the comparison in `route.txt`; all 426 for the two counts
  at the end of `facts.txt`.
- The everyday CD music reader `1897440c59f4`
  (`../cdda-run-fix/retail-native-cdda-1897440c59f4.kui`).

## Rerun

    B2_CORPUS=... bash run.sh TREE WORK          # every step; a few minutes
    B2_CORPUS=... bash run.sh TREE WORK route    # one step, after lines
    BUILT=TREE2 B2_CORPUS=... bash run.sh TREE WORK lines launch model bind route

`WORK` is a scratch folder outside the repository, up to about 75 MB.
Between the steps `model` and `bind` it holds two memory images of the
games; `bind` deletes them. Delete `WORK` afterwards. The answers go to
`WORK/out`; `outputs/` is a copy of one full run on 25 December 2026.

The third line is host check 2 of the page, for the build. `TREE` is the
base and `TREE2` a tree that holds the page's three commits. `TREE2`'s own
source and its own make lines then take the place of the trials, so the
new switch must be on in its make file. The four files must be the ones in
`outputs/`. The second reader tried it with the trials put on `691b5806`:
all four came out the same.

| Step | What it does | Output |
|---|---|---|
| `lines` | The compile lines of K-UI and of the everyday reader (nothing is built), and the two trial trees | - |
| `scan` | Sizes, hashes and ends of both files; the program facts by address; two counts over the corpus | `scan.txt`, `facts.txt` |
| `steps` | Today's K-UI code, check by check, on the whole files and without the last 32 KiB | `steps.txt` |
| `launch` | The whole launch record with the trial rows, then replayed by today's K-UI code and by the everyday reader's own switches; with one wrong cell address; and with option B's values | `launch.txt` |
| `model` | The games' own start-up code with the reader's memory taken: 34 runs | `model.txt` |
| `cable` | The same start-up with each of the three video-cable answers, both programs: 6 runs. After `model` | `cable.txt` |
| `bind` | The reader's live check of the controller set-up on that memory: right, wrong and zero cells | `bind.txt` |
| `route` | K-UI's own launch check, today and with the trial rows; 15 programs beside the new rows | `route.txt` |
| `short` | The short start in K-UI's real Games launcher, on made-up discs | `short-route.txt` |

## Files

| File | What it is |
|---|---|
| `run.sh` | Every step above |
| `trial_short.py` | Commit 1 of the page's build spec as a trial: the short start and its test hooks |
| `trial_rows.py` | Commits 2 and 3 as a trial: two start-up rows and layout rule D16 |
| `scan.py`, `facts.py` | Readers of the two files. Addresses, sizes, hashes, counts and file names only |
| `launch.c` | The full launch record: make, encode, replay, and the reader's place, stack and budget checks |
| `bind.c` | The reader's live controller check on the model's memory |
| `emu_cut.py`, `model_lines.py` | Four more options for the F-1 study's start-up model, and one line for each run |
| `route_cut.sh` | `../cdda-cl-batch2-failure/real_route_prod.sh` with the program's last bytes left off |
| `short_route.py` | The launcher test: eight cases beside the unchanged launcher |
| `outputs/` | The answers of one full run; `cable.txt` was added by the second reader |

It also uses, unchanged: `../cdda-b2-seven-games-study` (which check
refuses), `../cdda-f1-study-2026-12-11/emu.c` with the later studies' four
`make_emu` scripts (the start-up model), `../cdda-cl-batch2-failure` (the
real launch check) and `tests/test_games_native_cdda_route.py`.

`SHA256SUMS` covers every other file in this folder.
