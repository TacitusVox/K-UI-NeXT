<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the five discs that load their sounds straight into sound memory

For [the study](../../cdda-sound-memory-games-study.md). 24 December 2026 (CST).
Host work only: no reader or K-UI was delivered and nothing ran on a console.
The owner's programs are read in place. These files hold addresses, sizes,
hashes, counts and our own new halfwords, never a program's bytes or listing,
or disc data. The rows for the source hold a program's old halfwords too, so
the script writes them only to a file you name, outside the repository.

## Inputs

- `TREE`: this repository at `d6d839b8`, with `.deps`.
- `B2_CORPUS`: the unpacked bundle of 20 November 2026, with `games/`.
- `WORK`: a new folder outside the repository. About 65 MB; delete it after.
- `KUI_SH`: the folder of `sh-elf-as` and the other SH-4 tools (default: the
  main checkout's `.deps/sh-elf/bin`).
- `KUILOG`: the output of `make -n -B -f Makefile.dc BUILD_ID=0` in `TREE`.

## Rerun

    export B2_CORPUS KUI_SH PATH="$KUI_SH:$PATH"
    python3 -I read_rows.py                                > results/rows.txt
    python3 -I read_test.py                                > results/read-test.txt     # 3 to 7 minutes
    python3 -I apply_test.py                               > results/apply-test.txt
    bash start_model.sh $B2_CORPUS WORK/s                  > results/start-model.txt   # a minute
    bash trial_link.sh TREE WORK/t                                                     # 40 seconds: two trial readers
    python3 -I linked_rows.py WORK/t/b                     > results/linked-rows.txt
    python3 -I exit_page.py WORK/t/b                       # results/exit-page.txt, first half; WORK/t/a: second half
    python3 -I page_offsets.py WORK/t/tree WORK/t/b.log WORK/t/b > results/page-offsets.txt
    python3 -I replay.py TREE KUILOG WORK/r                > results/hydro-us-replay.txt   # after TREE/.deps/kos/environ.sh
    bash model.sh BUILD WORK/m                             > results/one-sector.txt    # some minutes

`BUILD` in the last line is a build folder of the everyday reader
`1897440c59f4` (`../cdda-run-fix/build.sh standard BUILD`).

`launch-answers.txt`, `hydro-us-what-if.txt` and the launch answers in
`trial-link.txt` are K-UI's own launch check, shortened to the answer, the
bytes that K-UI names, the start of the record and the printed lines:

    ../cdda-b1-build/routes.sh TREE KUILOG READER.kui OUT.jsonl 1018 1019 131 571 573

without an ID it runs all 426 programs. From `691b5806` on use
`../cdda-cleopatra-build/routes.sh`, with the same arguments: K-UI has one
source file more there, and the older script stops at the link step. For the what-if, `TREE` is a copy with
`hydro-us-what-if.patch` applied.

## Files

| File | What it is |
|---|---|
| `read_rows.py` | Our replacement for the read routine of each program, assembled, as rows. Checks each program's CRC-32 first |
| `read_test.py` | Each game's own routine before and after the rows, on `tests/sh4_mini.py`, with the game's own copy and the sound library's own writer |
| `apply_test.py` | The rows through the reader's own row code, with the size the reader has there and with the row's own. Looks for other rows at the same places |
| `trial_link.sh` | Two trial readers in a patched copy: A with kit I's recipe and `TOY_HEAP_DIRECT=1`, B with this study's switches too |
| `linked_rows.py` | The rows as the linked start-up part writes them |
| `exit_page.py` | What the linked low part does when a game quits to the console's menu |
| `page_offsets.py` | The stop page's 33 fixed offsets against this low part's own layout |
| `start_model.sh` | Hydro Thunder's start-up in the evidence emulator: the US version's pool values; the European version with the reader's memory taken |
| `replay.py` | K-UI's record for Hydro Thunder (US), made with the patch, checked by the reader's start-up code without it |
| `model.sh`, `t_onesector.c`, `t_onemusic.c` | Load times in the SH-4 model of `../cdda-run-review/sim`, one large request against one for each sector |
| `reader-switches.patch` | The reader's three commits as they were linked, without the rows. **Not applied to the tree** |
| `hydro-us-what-if.patch` | The two places in K-UI for Hydro Thunder (US). **Not applied to the tree** |

| Output | What it shows |
|---|---|
| `rows.txt` | 166 rows for five programs, and where they go |
| `read-test.txt` | 201 reads alike before and after, 136 of them into sound memory; 40 failing reads answered as before |
| `apply-test.txt` | Every row list applies. For Centipede nothing is written with the size K-UI names |
| `launch-answers.txt` | K-UI's answer for the five with four reader files |
| `hydro-us-what-if.txt` | With the two places, 1 of 426 programs changes its answer |
| `hydro-us-replay.txt` | The reader does not need the two places |
| `start-model.txt` | The pool of Hydro Thunder (US), the same for six fillings of unknown memory; the first requests of the European one beside the reader |
| `one-sector.txt` | Load times and no wrong byte |
| `trial-link.txt` | Sizes and free room of the two trial readers, and K-UI's answers with B |
| `linked-rows.txt`, `exit-page.txt`, `page-offsets.txt` | The three checks on the linked files |

## Limits

- `read_test.py` answers the disc library's read, the divide helpers and the
  two calls that hold back the library's own sound transfers. It says nothing
  about time.
- The load model has no sound bus. The copy into sound memory is a wait of
  0.3, 1 or 2 ms a sector, with interrupts open or closed.
- `linked_rows.py` names the matched row itself. It does not test that the
  start-up part finds the row from the disc's header. The second reader did,
  on the PC, with the five discs' own headers and the reader's own test: each
  program finds its row, and every old halfword matches. No script was kept.
- No model runs a whole game. The discs' data files are not on hand.

## Second reader, 25 December 2026 (UTC)

All scripts but `model.sh` were run again and gave the same output, at
`d6d839b8`. `trial_link.sh`, `linked_rows.py`, `exit_page.py`,
`page_offsets.py` and `replay.py` also at `691b5806`, with the same output.
The launch check was run only there, on the five programs, with trial link B
and the what-if patch: the same answers and records as in
`hydro-us-what-if.txt`. `replay.py` got one more source file in
its list for that; at `d6d839b8` it is not there and is left out.

`SHA256SUMS` covers every other file in this folder.
