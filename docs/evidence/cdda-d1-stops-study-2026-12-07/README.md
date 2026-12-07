# The two D-1 stops, 7 December 2026: evidence

For `docs/cdda-d1-stops-study.md`. Host study only: nothing here was built
for a console, and nothing here is a console result.

The 426 startup programs are the owner's: the CD-audio bundle of 20
November, read in place in the session's scratch folder (the same bundle
as `../cd-audio-corpus-2026-11-20`). No program bytes are in this folder:
the outputs hold titles, product numbers, counts and addresses. The shapes
of the code are named in words in the study. The disassembly read for it
stays in scratch and is not in the repository.

The source is `5cbabe5f`: K-UI `945f4e0a836c`'s rules (round D-1, with
layout rules D2 and D1), the CD music reader `1d6ac3d0ead4`. The groups
are round D-1's (`../cdda-d1-round/corpus-on.json`), with the rule layouts
counted.

## Outputs

| File | What it holds |
|---|---|
| `tables.txt` | `tally.py`'s output: the counts by group, the programs in each count, and the controller shutdown routine by group and by driver family |
| `stops-summary.json` | Per program: the addresses K-UI's own proofs find (driver, layout, heap, record), the controller shutdown routine and how many calls reach it, and every other route into the heap initializer. `trim.py`'s cut of `stops.py`'s full output (about 10 MB, not kept) |
| `reinit.json` | Per program with the routine: the routine, its callers, the word that holds the program's end, the pool it works out, and the initializer it jumps to |
| `starts.json` | Per program: the function holding the record's heap call and the one holding its root call, and every route to each |
| `restart2.json` | Per program: every function that calls the shutdown and then the system start again, with its other routes and whether it is start-up only, and any guard on the heap call |

## Tools

All take paths as arguments and read the programs in place. `B2_CORPUS`
is the unpacked bundle (the folder with `library.json` and `games/`); the
corpus table is B2's `corpus.py` (`../cdda-b2-study-2026-12-05`). Run the
Python with `-I` from the repository's root.

| File | What it does |
|---|---|
| `stops_addr.c` | Harness: one program's addresses, as K-UI's own proofs find them in the D-1 source |
| `stops.py REPO STOPS_ADDR OUT_JSON` | Runs the harness over the 426 programs; finds the controller shutdown routine with the reader's own proof (copied from `vmu_native_controller_shutdown.inc`, any driver family), every route to it, and every other route into the heap initializer |
| `trim.py STOPS_JSON OUT_JSON` | Cuts `stops.py`'s output down to `stops-summary.json` |
| `reinit.py REPO STOPS_JSON OUT_JSON` | The routine that starts the heap again (shape 1), by its exact instructions, with its literals checked |
| `starts.py REPO STOPS_JSON OUT_JSON` | The system start's functions and their callers |
| `restart2.py REPO STOPS_JSON OUT_JSON` | Shutdown, then the system start again (shapes 2 and 3). It replaced a first counter, `restart.py`, whose start functions were wrong on reading; that one is not kept |
| `tally.py REPO EVIDENCE_DIR` | Writes `tables.txt` from the outputs |
| `sh.py` | Helper: calls, jumps, branches and words that reach an address in one program |
| `who.py IMAGE EXTENT ADDR...` | Reading aid: every route to each address |
| `dis.sh IMAGE START END` | Reading aid: disassembly of a range (needs `sh-elf-objdump`). Its output holds the owner's code and stays in scratch |

## Running it again

    R=<repository>; E=$R/docs/evidence/cdda-d1-stops-study-2026-12-07; export B2_CORPUS=<bundle>; W=<scratch>
    DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
     -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
     -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
     -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1 -DKUI_NATIVE_LAYOUT_RULES=1"
    BASE="src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c \
     src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c \
     src/core/vmu_native_patch.c src/core/vmu_native_heap.c src/core/native_sdk_sci_family.c \
     src/core/vmu_native_program.c src/core/vmu_native_layout.c"
    cd $R && cc -std=c11 -O2 -w $DEF -I include -I src/core $E/stops_addr.c $BASE -o $W/stops_addr
    python3 -I $E/stops.py $R $W/stops_addr $W/stops.json
    python3 -I $E/trim.py $W/stops.json $W/stops-summary.json
    python3 -I $E/reinit.py $R $W/stops-summary.json $W/reinit.json
    python3 -I $E/starts.py $R $W/stops-summary.json $W/starts.json
    python3 -I $E/restart2.py $R $W/stops-summary.json $W/restart2.json
    python3 -I $E/tally.py $R $W > $W/tables.txt

`tally.py` reads the three outputs from the folder it is given, so the
last line can also be run on this folder. Run on this folder's stored
outputs, it gives `tables.txt` again byte for byte.

## Limits

- Each disc's startup program only. Programs a disc loads later were not
  read.
- The counters follow direct calls, branches and words that hold an
  address. They do not follow calls through tables or pointers worked out
  at run time.
- A restart whose shutdown and start sit in different functions, or in
  different states of one function, is not counted.
- The hand readings behind the study's set-aside and possible lists were
  done once, with `who.py` and `dis.sh`, and are not stored.
