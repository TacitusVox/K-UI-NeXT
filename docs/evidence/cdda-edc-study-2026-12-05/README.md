# The EDC rule's study, 5 December 2026: evidence

For `docs/cdda-edc-rule-study.md`. Host study only: nothing here was
built for a console, nothing was packaged, and nothing here is a console
result. The modules named below are scratch builds of a prototype; none
is a delivery.

Two forms of the rule were prototyped. The **first form** is the spec of
commit `f0fe8b99`: a window counted at its stall limit. The **corrected
rule** is the one the spec holds now, written after one independent
read: a window that holds nothing is given up at its next sector's
second failed check. The tables in `out/` are the corrected rule's. The
files marked "first form" below were not made again for it: the owner
stopped further measuring on 5 December.

No game data is in this folder. The scenarios run on the host model's own
authored sectors; the console tables hold counts from the owner's report
files already kept under `docs/evidence`.

## What was measured

| File | What it holds | Of which form |
|---|---|---|
| `console-window-rows.txt` | The window's counts in every console report in the repository: whether a window was ever given up for an error on the owner's console (never), and what the sector checks counted | Neither: today's reader |
| `console-seek-time.txt` | What a programmed block of the window's seek cost on the console, from the 25 reports that carry both its ticks and its blocks | Neither |
| `out/*.txt`, `out/totals.txt` | The host model on images whose raw sectors fail as stored, request by request: today's reader, the corrected rule, the first form and the control, 126 tables (the arrangements and the paces are listed in `tables.py`) | Corrected rule; `*-first.txt` the first form |
| `whole-test-corrected.txt` | The whole reader's host test with the corrected rule compiled in: 468,386,124 checks pass and the rule's word is 0 at every step of every scenario | Corrected rule |
| `source-flag-uses.txt` | Every use of the flag the rule clears, in the auxiliary as this recipe compiles it | Today's source |
| `switches.txt` | Test 104's recipe, as every build here used it | |
| `whole-test.txt` | The same test's log, equal to today's line for line | First form |
| `wrong-versions.txt` | Fifteen wrong versions of the rule, and which table tells each from it | First form |
| `prototype-builds.txt` | Six scratch builds: sizes, hashes, the parts that are equal, and room | First form |
| `compare-functions.txt` | Test 104 beside the rule, the rule beside rule and row, rule and row beside the control, function by function; and two earlier forms that were rejected | First form |
| `linked-check-rule-row.txt` | The recipe's linked checks on the build with the rule and the row: all pass | First form |
| `report-fit.txt` | The report's room with the new row (`OW ER BAD LB ST SRC`) | First form's row |

## Tools

All are study tools. The prototype is written into a scratch COPY of the
committed source; nothing in the repository is changed by any of them.
Run the Python with `-I`.

| File | What it does |
|---|---|
| `console_rows.py EVIDENCE_DIR OUT` | Writes `console-window-rows.txt` |
| `seek_time.py EVIDENCE_DIR OUT` | Writes `console-seek-time.txt`, from the same files |
| `rule_prototype.py TREE [--first-form] [--row] [--control]` | Writes the corrected rule under `TOY_WIRE_SHUT` into a copy of the source; `--first-form` writes the first form in its place; `--row` adds the report row (`OW ER WT BAD ST SRC`) and the test number; `--control` adds the control's switch |
| `scenario.py TREE` | Adds the measuring scenario to a copy of `tests/test_toy_wire_integration.c` and a clock to `tests/test_toy_sdk_liveness.c` (failing sectors by a stale EDC or another header address, a jump, a new start, the statistics gesture, damaged card blocks, the verified title's movie, the pace of the game's calls) |
| `tables.py TODAY RULE FIRST CONTROL OUT_DIR` | Runs the scenario in every arrangement and writes `out/` |
| `word_seen.py TREE` | Has the whole test note the largest value of the rule's word over all its own scenarios |
| `mutants.py` | The first form's wrong versions. Its texts are the first form's and do not match what `rule_prototype.py` writes now; it is kept as the record of how `wrong-versions.txt` was made |
| `report_fit.c` | Test 104's report fit check without its fixed expectations of the last rows |
| `shape_diff.py A.elf B.elf FUNCTION` | One function of two linked images, instruction by instruction, addresses left out |

## Running the tables again

    R=<repository>; E=$R/docs/evidence/cdda-edc-study-2026-12-05; S=<scratch>
    export PATH=$R/.deps/sh-elf/bin:$PATH
    SW="$(cat $E/switches.txt)"
    for t in today rule first control; do mkdir -p $S/$t && (cd $R && git archive HEAD) | tar -x -C $S/$t; ln -s $R/.deps $S/$t/.deps; done
    python3 -I $E/rule_prototype.py $S/rule
    python3 -I $E/rule_prototype.py $S/first --first-form
    python3 -I $E/rule_prototype.py $S/control --control
    for t in today rule first control; do python3 -I $E/scenario.py $S/$t; done
    (cd $S/today   && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW BUILD=build/h toy-wire-integration-host-test)
    (cd $S/rule    && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 BUILD=build/h toy-wire-integration-host-test)
    (cd $S/first   && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 BUILD=build/h toy-wire-integration-host-test)
    (cd $S/control && EDC_PROTO=none make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_WIRE_SHUT_CONTROL=1 BUILD=build/h toy-wire-integration-host-test)
    B=build/h/test-toy-wire-integration
    python3 -I $E/tables.py $S/today/$B $S/rule/$B $S/first/$B $S/control/$B $S/out
    # the whole test with the rule (about 51 seconds): word_seen.py on a rule tree, built the same way, run without EDC_PROTO

`scenario.py` makes the built test take, in place of its own scenarios,
`EDC_PROTO` (which sectors fail: `none`, `all`, `LO` or `LO-HI`, the
upper end not included), `EDC_KIND`, `EDC_R`, `EDC_N`, `EDC_AT`,
`EDC_JUMP`, `EDC_RESTART`, `EDC_GESTURE`, `EDC_CRC`, `EDC_MOVIE`, and the
pace (`EDC_BLOCK`, `EDC_FRAME`, `EDC_CALLS`); its header explains each
and the columns it prints.

## Limits

- The prototype is a measuring tool, not the round's source. The round
  writes the rule anew from the spec, with its own scenarios and wrong
  versions in the repository's tests.
- **Not made for the corrected rule:** module builds, sizes and room, the
  function comparison, the linked checks, the report's fit, the wrong
  versions, and the log's line-for-line comparison. Four scratch builds
  of modules started for it, the unchanged Test 104 source among them,
  stopped with an error while run side by side; the cause was not looked
  into and they were not repeated.
- The paced tables' clock counts the window's programmed blocks and the
  rounds of the game's loop while a request is pending. The stream's
  bytes and the plain path's blocks cost no time in it. Its ticks say
  which way a window ends; they are not console times.
- A form of the rule without the term `A.verified==A.first` was also run
  and rejected. Its tables were not kept; the totals quoted in the spec
  are what is recorded of it.
- The model's fixture is the verified Toy Commander's configuration. The
  tables but `movie-*` read outside its movie files, where a request is
  treated as in any title.
- `rounds` are the rounds of the game's status loop; in the `movie-*`
  tables, the game's polls while a request was pending. The `movie-*`
  tables end with a line of their own: the requests the low reader's
  movie path began again on the plain path after its own EDC check.
- `gone` adds the reader's two counts of windows given up for an error.
  They count the same window twice where its error arises in a call with
  no read waiting and the window cannot be cleared at once: once in all
  the tables, in `crc26-all`.
- `crc26-all` and `crc-good`: the numbers of damaged blocks (26, 28) are
  what gives this model's low reader the stalls wanted. A scenario of
  the round should find the number by the counts, not fix it.
- The first form's scratch builds carry Test 104's label so that they can
  be compared with it byte for byte. A build of the round carries its own
  commit's.
- The control's switch answers every sector that takes the full check as
  failed. It stands in for an image whose sectors fail as stored only as
  far as the window is concerned: the image's data is good, so what the
  game then reads by the low reader is right.
