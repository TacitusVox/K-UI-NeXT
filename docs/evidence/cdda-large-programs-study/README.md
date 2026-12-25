<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Incoming (Europe, US), L.O.L. (Japan) and Expendable (Japan) with CD music On

For [the study](../../cdda-large-programs-study.md), 25 December 2026 (UTC). Host work only: nothing here ran on a
console, no reader and no K-UI was built, and no source changed. The programs are the owner's. They are read in place,
and this folder holds addresses, sizes, counts and hashes only.

The folder numbers used everywhere below: 581 Incoming (E), 582 Incoming (US), 662 L.O.L. (J), 1098 Expendable (J).
For comparison: 583 Incoming (J), 424 Expendable (US), 742 Millennium Soldier - Expendable (E).

## Run everything again

    bash rerun.sh CORPUS SCRATCH [READER_BUILD]

`CORPUS` is the folder that holds `games/` and `library.json`. `SCRATCH` is an empty folder outside the repository, on a
disk with 100 MB free. `READER_BUILD` is the build folder of any finished CD music reader (it is only read); without it
the last check, `compile.txt`, is left out. The script makes every file of `outputs/` again but `wince.txt`, and prints
`same` or `DIFFERENT` for each. It takes about 20 minutes on a busy machine. It needs the repository's own toolchain
(`.deps`), a C compiler and, for `sound-ports.txt` only, the Python packages `unicorn` and `capstone`.

The whole set was run twice and came out the same. The last part, the proposed changes on a copy of the source, was also
run on this thread's line at `691b5806`, where Yamazaki's and Cleopatra Fortune's readers are merged:

    SOURCE=CHECKOUT OUT=DIR bash trial.sh CORPUS SCRATCH [READER_BUILD]

This was done with the K-UI line of the day, `claude/hopeful-franklin-iw92h9` at `691b5806`: the changes go in without
a change, and every answer, record and test is the same. Only `compile.txt` differs, because that line's
`games_retail.c` is larger to begin with (142,437 bytes before, 142,801 after).

**The second reader** ran `rerun.sh`, `wince.sh`, and `trial.sh` on `691b5806` once more on 25 December: every file the
same. The one exception is `compile.txt`, made with Cleopatra Fortune's build folder as `READER_BUILD`: the start-up
part's three sizes are each 216 bytes larger, because it embeds that reader's files. What the proposed changes add is
the same, 764 bytes.

## What each part answers

`export B2_CORPUS=CORPUS` first for the single scripts. Those that end in `.py` run with `python3 -I -B`.

| Output | What it answers | Made by |
|---|---|---|
| `programs.txt` | Size, CRC-32, SHA-256, date, tracks and end address of the seven programs; how much of each file is zeros | `identity.py ID...`, `zero_spans.py 4096 ID...` |
| `callers.txt` | Who asks each game's pool for memory, and how much where it is a constant | `callers.py ID ADDRESS[,ADDRESS] NAME` |
| `tail-routine.txt` | What the six bytes past the pool's start are, and that nothing can call the routine they end | `tail_routine.py ID...` |
| `once-only.txt` | That the start-up routine and the sound driver's file are each reached once, from the start of `main`; and that the "start another program from the disc" routine has no caller | `once_only.py` |
| `disc-commands.txt` | The disc commands each program can send, and who sends the CD music ones | `gd_requests.py ID` |
| `incoming-memory.txt` | Incoming's pool at its largest start-up request and in play, for each language, with no reader and with each lease | `incoming_memory.py` |
| `expendable-world.txt` | Expendable (J)'s 9,000,000-byte block: where the size stands, what each level puts in it, and what is left after the cut; and the same block in the US and European programs, where it fits | `expendable_world.py` |
| `model.txt` | The games' own start-up code run on the PC: every request for memory and its answer, with no reader, with each lease and with the cut; whether anything writes into the reader's places first; the stack | `models.sh CORPUS SCRATCH`, with `model.sh` and `runs.py` |
| `sound.txt` | Which other discs carry the same sound driver files; which addresses in sound memory the programs hold | `driver_hashes.py ID...`, `sound_memory_words.py ID...` |
| `sound-ports.txt` | How many sound ports each game opens, and whether L.O.L.'s driver leaves the reader its pair | `sound_ports.py REPOSITORY` |
| `same-code.txt` | How much of each program stands in its already playing relative, and that the routines the reader hooks are the same | `same_code.sh`, with `same_code.py` and `same_routines.py` |

`trial.sh` makes a copy of the source in `SCRATCH`, puts the proposed changes in it, and makes the other seven files:

| Output | What it answers | Made by |
|---|---|---|
| `route-today.txt` | K-UI's answer today, held whole and read in pieces, with the everyday, the Expendable and the ordinary Background New reader | `route.sh`, `route_table.py` |
| `rows.txt` | The three new reviewed records, by the changed `tools/native_large_rows.sh`; today's three come out unchanged | the tool, in the copy |
| `route-trial.txt` | K-UI's answer with the proposed changes: which reader may take which program, at three sizes of free memory | `route.sh`, with `synth_module.py`'s stand-in reader |
| `records.txt` | What K-UI's own proof finds in each program: driver, heap, call and exits | `record.sh`, `record.c` |
| `stage-proof.txt` | The reader's own start-up checks on the original programs with those records | `stage_proof.sh` |
| `handoff.txt` | That today's reader would name Expendable (J)'s memory row and then not apply it, and that the proposed one applies it | `handoff.sh`, `handoff.c` |
| `compile.txt` | The changed objects compiled for the console with their own flags, and their sizes | `compile_check.sh` |
| `tests.txt` | The two repository tests that the rows touch: as they are today, with the proposed changes, and with four mistakes put in | `tests_trial.sh`, `make_trial_tests.py` |

One file stands apart, because its script works from the build line and not from the programs:

| Output | What it answers | Made by |
|---|---|---|
| `wince.txt` | That none of the 24 Windows CE recipes reads a file that the reader commits change (at `691b5806`) | `SOURCE=CHECKOUT bash wince.sh SCRATCH` |

**`make_trial_tree.py` and `make_trial_tests.py` are the prototype.** They hold the exact text of every proposed change,
and each change must match the source exactly once or the script stops. The build spec in the study refers to them.

## What to know before trusting it

- **The stand-in reader is not a reader.** `synth_module.py` copies the everyday reader and sets one bit in the word
  that tells K-UI what a reader can do. It lets K-UI's check be run before the new reader exists. Its code is the old
  reader's: never put it on a card.
- **The start-up model** runs each game's own code and its own memory allocator. It makes the allocator calls that the
  reader's stage makes, in the same order. It has no interrupts, no sound chip and no graphics chip, and the disc
  answers with file sizes only, not with files. So Incoming stops in its first text parser and Expendable (J) in its
  graphics library's error stop, both after every request the study counts. The Italian bank stands for the largest
  language.
- **What follows the start-up** (levels, menus, Incoming's text buffers) is read from the programs and worked out from
  the disc's list of file sizes. `incoming_memory.py` repeats the model's figures where the model was run and stops if
  they differ.
- **L.O.L.'s map files are not on hand.** They hold code that the program calls. What that code asks the pool for is not
  in any of these files.
- **`callers.py`, `once_only.py` and `tail_routine.py`** find calls through a literal, near branches and bare words. A
  routine whose address is worked out some other way would be missed.
- **`route.sh`** is `../cdda-cl-batch2-failure/real_route_prod.sh`, K-UI's own launch code on the PC, with a switch for
  how much memory K-UI has. It has no card and no console timing.
- `tests.txt`: the first lines are failures on purpose. They show that the two tests stop on the new rows until they are
  changed with them.
