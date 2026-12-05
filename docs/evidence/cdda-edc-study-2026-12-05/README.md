# The EDC rule's study, 5 December 2026: evidence

For `docs/cdda-edc-rule-study.md`. Host study only: nothing here was
built for a console, nothing was packaged, and nothing here is a console
result. The modules named below are scratch builds of a prototype; none
is a delivery.

No game data is in this folder. The scenarios run on the host model's own
authored sectors; the console tables hold counts from the owner's report
files already kept under `docs/evidence`.

## What was measured

| File | What it holds |
|---|---|
| `console-window-rows.txt` | The window's counts in every console report in the repository: whether a window was ever given up for an error on the owner's console (never), and what the sector checks counted |
| `console-seek-time.txt` | What a programmed block of the window's seek cost on the console, from the 25 reports that carry both its ticks and its blocks |
| `out/*.txt`, `out/totals.txt` | The host model on images whose raw sectors carry a stale EDC, request by request: today's reader beside the prototype rule (55 tables; the arrangements are listed in `tables.py`). `single-r*` are one stale sector in reads of 1, 2 and 16 sectors, and `good-r*-n*` the good image read the same way |
| `wrong-versions.txt` | Fifteen wrong versions of the prototype rule, and which of the tables tells each from it |
| `prototype-builds.txt` | The six scratch builds: sizes, hashes, the parts that are equal, and room |
| `compare-functions.txt` | Test 104 beside the rule, the rule beside rule and row, rule and row beside the control, function by function; the one changed function instruction by instruction; and the two earlier forms of the rule that were rejected, measured the same way |
| `source-flag-uses.txt` | Every use of the flag the rule clears, in the auxiliary as this recipe compiles it, and that this recipe's worker shows it nowhere |
| `linked-check-rule-row.txt` | The recipe's linked checks on the build with the rule and the row: all pass |
| `whole-test.txt` | The whole reader's host test with the rule compiled in: 468,386,124 checks, its log equal to today's line for line, and the rule's word 0 at every step of every scenario |
| `report-fit.txt` | The report's room with the new row, at zero and at the widest, with and without the verified title's movie rows |
| `switches.txt` | Test 104's recipe, as every build here used it |

## Tools

All are study tools. The prototype is written into a scratch COPY of the
committed source; nothing in the repository is changed by any of them.
Run the Python with `-I`.

| File | What it does |
|---|---|
| `console_rows.py EVIDENCE_DIR OUT` | Writes `console-window-rows.txt` |
| `seek_time.py EVIDENCE_DIR OUT` | Writes `console-seek-time.txt`, from the same files |
| `rule_prototype.py TREE [--row] [--control]` | Writes the rule under `TOY_WIRE_SHUT` into a copy of the source; `--row` adds the report row and the test number; `--control` adds the control's switch |
| `scenario.py TREE` | Adds the measuring scenario to a copy of `tests/test_toy_wire_integration.c` (stale sectors, the statistics gesture, damaged card blocks, the verified title's movie) |
| `tables.py TODAY RULE CONTROL OUT_DIR` | Runs the scenario in every arrangement and writes `out/` |
| `mutants.py RULE_TREE SWITCHES TABLES_DIR OUT` | Builds each wrong version in a scratch tree and runs it against the rule's tables; writes `wrong-versions.txt` |
| `word_seen.py TREE` | Has the whole test note the largest value of the rule's word over all its own scenarios |
| `report_fit.c` | Test 104's report fit check without its fixed expectations of the last rows |
| `shape_diff.py A.elf B.elf FUNCTION` | One function of two linked images, instruction by instruction, addresses left out (a rough view; see its note in `compare-functions.txt`) |

## Running it again

    R=<repository>; E=$R/docs/evidence/cdda-edc-study-2026-12-05; S=<scratch>
    export PATH=$R/.deps/sh-elf/bin:$PATH
    SW="$(cat $E/switches.txt)"
    # scratch trees
    for t in today rule row control; do mkdir -p $S/$t && (cd $R && git archive HEAD) | tar -x -C $S/$t; ln -s $R/.deps $S/$t/.deps; done
    python3 -I $E/rule_prototype.py $S/rule
    python3 -I $E/rule_prototype.py $S/row --row
    python3 -I $E/rule_prototype.py $S/control --control
    # the host model, with the scenario
    for t in today rule control; do python3 -I $E/scenario.py $S/$t; done
    (cd $S/today   && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW BUILD=build/h toy-wire-integration-host-test)
    (cd $S/rule    && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 BUILD=build/h toy-wire-integration-host-test)
    (cd $S/control && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_WIRE_SHUT_CONTROL=1 BUILD=build/h toy-wire-integration-host-test)
    B=build/h/test-toy-wire-integration
    python3 -I $E/tables.py $S/today/$B $S/rule/$B $S/control/$B $S/out
    # the wrong versions (about 25 minutes; in a copy of the rule's tree, which it edits and puts back)
    cp -a $S/rule $S/mut && python3 -I $E/mutants.py $S/mut $E/switches.txt $S/out $S/wrong-versions.txt
    # the whole test with the rule (about 51 seconds): the same binary without EDC_PROTO
    ASAN_OPTIONS=detect_leaks=0 $S/rule/$B
    # the modules (each about two minutes)
    (cd $S/today   && make -f Makefile.vmu-native-toy-suite $SW BUILD_ID=1693ca28a8cd BUILD=build/t104 build/t104/retail-toy-test-104.kui)
    (cd $S/rule    && make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 BUILD_ID=1693ca28a8cd BUILD=build/t105a build/t105a/retail-toy-test-104.kui)
    (cd $S/row     && make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 BUILD_ID=1693ca28a8cd BUILD=build/t105b build/t105b/retail-toy-test-105.kui)
    (cd $S/control && make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_WIRE_SHUT_CONTROL=1 BUILD_ID=1693ca28a8cd BUILD=build/t105c build/t105c/retail-toy-test-105.kui)
    (cd $S/row     && make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 BUILD_ID=1693ca28a8cd BUILD=build/t105b toy-wire-linked-check)
    python3 -I $R/docs/evidence/cdda-background-test-103/compare_linked.py $S/today/build/t104/native-ra-aux.elf $S/rule/build/t105a/native-ra-aux.elf

`scenario.py` makes the built test take, in place of its own scenarios,
`EDC_PROTO` (which sectors are stale: `none`, `all`, `LO` or `LO-HI`),
`EDC_R`, `EDC_N`, `EDC_AT`, `EDC_GESTURE`, `EDC_CRC` and `EDC_MOVIE`; its
header explains each and the columns it prints.

## Limits

- The prototype is a measuring tool, not the round's source. The round
  writes the rule anew from the spec, with its own scenarios and wrong
  versions in the repository's tests.
- The host model counts card bytes, programmed blocks, commands and the
  game's calls. It has no clock a console time could be read from: the
  times in the spec are worked out from console reports and are marked as
  inference there.
- The model's fixture is the verified Toy Commander's configuration. The
  tables but `movie-*` read outside its movie files, where a request is
  treated as in any title.
- `calls` in the `movie-*` tables are the game's polls while a request was
  pending; in the others they are the rounds of the game's status loop.
  The `movie-*` tables end with a line of their own: the requests the low
  reader's movie path began again on the plain path after its own EDC
  check.
- `wrong-versions.txt` was run over sixteen arrangements, before the
  `single-r*` and `good-r*-n*` tables were added and before the `movie-*`
  tables got their last line. Run again, `mutants.py` compares each wrong
  version with the tables as they are now.
- `gone` adds the reader's two counts of windows given up for an error.
  They count the same window twice where its error arises in a call with
  no read waiting and the window cannot be cleared at once: once in all
  the tables, in `crc26-all` (the window behind the damaged blocks).
- `crc26-all`: 26 is the number of damaged blocks that gives this model's
  low reader eight read stalls before the stale sector is read whole
  once (25 give seven stalls and two failed checks, 27 nine stalls and
  none). A scenario of the round should find the number by the counts,
  not fix it.
- The scratch builds carry Test 104's label so that they can be compared
  with it byte for byte. A build of the round carries its own commit's.
- `compare_linked.py` cannot read the low readers' linked images; their
  binary parts are compared by hash (`prototype-builds.txt`).
- The control's switch answers every sector that takes the EDC as failed.
  It stands in for an image without a valid EDC only as far as the window
  is concerned: the image's data is good, so what the game then reads by
  the low reader is right.
