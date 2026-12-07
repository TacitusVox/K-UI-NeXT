# Groups C and D, 7 December 2026: evidence

For `docs/cdda-groups-c-d-study.md` (the coverage plan's step B4). Host
study only: nothing here was built for a console, and nothing here is a
console result.

The 426 startup programs are the owner's: the CD-audio bundle of 20
November, read in place in the session's scratch folder, equal to the
recorded corpus in every program's hash (`../cd-audio-corpus-2026-11-20`).
No program bytes are in this folder: the tables hold titles, counts,
sizes, addresses and classes. The shapes of the code are named in words;
the disassembly and the instruction signatures read for the study are not
in the repository.

The source is `62b006ed` (today's K-UI rules: B2 round 1's six exit rules,
the data-word proof, UT's reviewed second heap start, and the rule that
refuses a pool meeting the stage). The CD music reader's stage end is
`8CED3728`, its lease `0x47000`.

## Tables

| File | What it holds |
|---|---|
| `today.txt` | Today's group of every program against the plan's group of 4 December, the discs that moved, and C and D by their first refusal |
| `group-c.txt` | Group C's 45 programs by what lies where the pool and the program meet: pool, program and overlap sizes, and the short-tail rule's answer |
| `group-d.txt` | Group D's 43 programs by the shape of their controller root: where the layout proof stops, the other gates, and each layout rule's answer |
| `rules.txt` | The four candidate rules over all 426 programs: every row that changes, against today |
| `today.json` | `gates.c` per program (every gate of the record path, then K-UI's pool rules and the reader's placement) |
| `why-layout.json` | `why_layout.c` per group D program: the furthest refusal in each form of the layout proof, the upper wrappers, the uniform root's count and buffers |
| `other-gates.json` | `dgates.c` per group D program: the gates other than the layout |
| `why-tail.json` | `why_tail.c` per group C program: each condition of the program extent's short-tail trim |

## Tools

All take paths as arguments and read the programs in place. `B2_CORPUS`
is the unpacked bundle (the folder with `library.json` and `games/`); the
corpus table is B2's `corpus.py`. Run the Python with `-I` from the
repository's root.

| File | What it does |
|---|---|
| `gates.c` | Harness: each gate of K-UI's CD music admission in the record path's order, the record as K-UI builds it, the pool rules and the placement check |
| `run_gates.py REPO BINARY STAGE_END OUT_JSON` | Runs a `gates` binary over all 426 programs |
| `tally.py` | Today's group from a `gates` row (A: record and no pool rule; F: no SCI family; E: heap, pool call or release; D: driver or layout; C: record, then a pool rule; B: the rest) |
| `run_each.py REPO BINARY TODAY_JSON GROUP OUT_JSON` | Runs a one-argument harness over the programs of one group today |
| `make_traced_layout.py REPO OUT.c` | A copy of the layout proof that records the furthest refusal line of each form; its decisions are unchanged |
| `why_layout.c` | Harness over the traced copy |
| `dgates.c` | Harness: the gates other than the layout, without a layout (so its exit check has no patch windows: an approximation) |
| `why_tail.c` | Harness: the conditions of the extent's short-tail trim |
| `recinfo.c` | Harness: the record's heap and pool-call fields of one program |
| `make_direct_tail.py REPO OUT.c` | A copy of the program extent with the short-tail rule for DIRECT32 (group C's candidate) |
| `make_layout_proto.py REPO OUT.c` | A copy of the layout proof with the three layout rules behind `PROTO_D1`, `PROTO_D2`, `PROTO_D5` |
| `tables.py` | Writes the four tables |
| `roots.py`, `rootsig.py` | Reading aids: the code before each call of the upper wrapper, as disassembly or as a normalized signature. Their output holds the owner's code and stays in scratch |

## Running it again

    S=<scratch>; R=<repository>; E=$R/docs/evidence/cdda-c-d-study-2026-12-07; export B2_CORPUS=<bundle>
    DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
     -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
     -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
     -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1"
    BASE="src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c \
     src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c \
     src/core/vmu_native_patch.c src/core/vmu_native_heap.c src/core/native_sdk_sci_family.c"
    PROG=src/core/vmu_native_program.c; LAYOUT=src/core/vmu_native_layout.c
    cd $R
    python3 -I $E/make_direct_tail.py $R $S/direct_tail.c
    python3 -I $E/make_layout_proto.py $R $S/layout_proto.c
    python3 -I $E/make_traced_layout.py $R $S/layout_traced.c
    cc -std=c11 -O2 -w $DEF -I include -I src/core $E/gates.c $PROG $LAYOUT $BASE -o $S/gates
    cc -std=c11 -O2 -w $DEF -I include -I src/core $E/gates.c $S/direct_tail.c $LAYOUT $BASE -o $S/gates_dt
    for v in D1 D2 D5 ALL; do F="-DPROTO_$v=1"; [ $v = ALL ] && F="-DPROTO_D1=1 -DPROTO_D2=1 -DPROTO_D5=1"
      cc -std=c11 -O2 -w $DEF $F -I include -I src/core $E/gates.c $PROG $S/layout_proto.c $BASE -o $S/gates_$v; done
    cc -std=c11 -O2 -w $DEF -I include -I src/core $E/why_layout.c $S/layout_traced.c src/core/vmu_native_discovery.c \
       src/core/vmu_native_runtime.c src/core/hash.c src/core/data.c src/core/vmu_native_patch.c -o $S/why_layout
    cc -std=c11 -O2 -w $DEF -I include -I src/core $E/dgates.c $PROG $LAYOUT $BASE -o $S/dgates
    cc -std=c11 -O2 -w $DEF -I include -I src/core $E/why_tail.c $PROG $LAYOUT $BASE -o $S/why_tail
    python3 -I $E/run_gates.py $R $S/gates 8ced3728 $E/today.json
    for b in gates_dt gates_D1 gates_D2 gates_D5 gates_ALL; do python3 -I $E/run_gates.py $R $S/$b 8ced3728 $S/$b.json; done
    python3 -I $E/run_each.py $R $S/why_layout $E/today.json D $E/why-layout.json
    python3 -I $E/run_each.py $R $S/dgates $E/today.json D $E/other-gates.json
    python3 -I $E/run_each.py $R $S/why_tail $E/today.json C $E/why-tail.json
    python3 -I $E/tables.py $S/gates_dt.json $S/gates_D1.json $S/gates_D2.json $S/gates_D5.json $S/gates_ALL.json
    python3 -I $E/tally.py $E/today.json

A run of `run_gates.py` over the 426 takes a minute or two; the others
take seconds.

## Limits

- `gates.c` builds the record as K-UI does (round 1's rules, the data-word
  proof, the reviewed second heap start) and prints its fields. It does
  not encode, decode or replay the record, and it prints no record digest:
  "no other row changes" in `rules.txt` compares the printed fields only.
- The layout rules are prototypes. `PROTO_D2` and `PROTO_D5` sit in the
  first pass of the uniform proof, and `PROTO_D1` after the zero fallback
  of the variable proof; the spec puts each in a final pass of its own.
  No program changes other than the listed rows either way.
- `other-gates.json` runs the exit check with no patch windows, since the
  windows need the layout. The whole record path with the rules
  (`rules.txt`) has the windows for the programs the rules give a layout.
- Group C's classes come from each program's last bytes (the guard word,
  zero or not); what refers to the Ready 2 Rumble block and where the
  start-up stack's register is set were read in the disassembly (four
  programs of the 21 for the stack).
- Group D's classes (the `READ` table in `tables.py`) are by reading, with
  `roots.py` and `rootsig.py` as the mechanical part.
- `why-layout.json` and `why-tail.json` were made again from this folder's
  tools; `today.json` and `other-gates.json` are the study's own runs, from
  these tools' sources unchanged. `tally.py` and `why_tail.c` were changed
  for this folder afterwards (an importable module; JSON output), with the
  same answers.
- K-UI's memory for a whole program (7,704,576 bytes at start-up, 4,730,880
  after some use) is from `docs/background-launch-checks.md`; the host does
  not run that check.
