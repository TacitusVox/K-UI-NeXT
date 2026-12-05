# Study B2, 5 December 2026: evidence

For `docs/cdda-group-b-exit-study.md`. Host study only: nothing here was
built for a console, and nothing here is a console result.

The 426 startup programs are the owner's. They were read in place in the
session's scratch folder (the CD-audio bundle of 20 November, uploaded
again on 5 December and equal to the recorded corpus in every program's
hash: `../cd-audio-corpus-2026-11-20`). No program bytes are in this
folder: the tables hold titles, counts, offsets, platform constants and
digests. The disassembly read for the study is not in the repository.

## Tables

| File | What it holds |
|---|---|
| `group-b.txt` | Group B's 39 discs: the rule that admits each, or why none does |
| `full-path.txt` | The whole record path on all 426 programs: today, and with the six rules |
| `full-path.json` | The same per disc: family, kind, entries (offsets), record digest, pool, replay |
| `single-rule.txt` | Each rule on alone against all six at once: the 14 pass by one rule each and give the same record either way |
| `rule-d-question.txt` | What rule d's question answers beside each kind of loader, and what a refusal on a negative answer would change |
| `scanner-sources.txt` | The 12 discs only the scanner holds back: the refused window, what refers into it, and the load that reads the same word as a literal |
| `audio64.txt` | The 173 programs on discs that carry AUDIO64, by who picks the sound ports |
| `audio64-classes.json` | The same per disc, with the picker's shape id and its offset |

`full-path.json` is the reference a production build of round 1 must give
again: `today` for every program, `rules` for the six rules with rule c
held as family 1 holds its loader, `rules_closure` with the whole-body
closure.

## Tools

All take paths as arguments and read programs in place. `B2_CORPUS` is the
unpacked bundle (the folder with `library.json` and `games/`). Run the
Python with `-I`, from the repository's root.

| File | What it does |
|---|---|
| `corpus.py` | The corpus table: plan group, driver family, tracks, program path |
| `make_proto.py REPO OUT` | A scratch copy of the production exit check with candidate rules behind a run-time mask |
| `proto.c` | Harness for the exit check alone, one answer per mask |
| `make_proto2.py REPO OUT` | Scratch copies of the exit header and the record code with families 12 to 17 and kind 6 |
| `proto_full.c` | Harness for the whole record path: today's check, then one second pass, the result renumbered to its rule's family; `-DB2_PROD` builds the unchanged production code, `-DB2_SINGLE` runs each rule's bit alone as well |
| `run_proto.py CORPUS BINARY OUT_JSON` | Runs a harness over all 426 programs |
| `tables.py` | Writes `group-b.txt`, `full-path.txt`, `full-path.json` |
| `single_rule.py` | Writes `single-rule.txt` from the `-DB2_SINGLE` run |
| `rule_d_question.py` | Writes `rule-d-question.txt`: runs the `-DB2_SINGLE` binary with the prototype's two variants of mask bit 8 |
| `interior.py`, `scanner_sources.py` | What refers into a window, and whether the source is a loaded literal |
| `closure.py` | What refers from outside into a loader's body |
| `census.py` | Where a program loads the two firmware addresses the exit check counts |
| `am_census.py`, `am_classes.py` | The AUDIO64 library's functions by their error texts, and who picks the ports |

The harness's mask bits are the prototype's own: 1 rule a, 2 rule b (and,
wider than round 1, either loader beside either pair), 4 rule c (with 64:
no whole-body closure), 8 rule d, 16 rule f, 32 rule e. The spec numbers a
rule's bit by its family: `1 << (family - 12)`.

## Running it again

    S=<scratch>; R=<repository>; E=$R/docs/evidence/cdda-b2-study-2026-12-05
    mkdir -p $S/proto $S/proto2
    python3 -I $E/make_proto.py $R $S/proto
    python3 -I $E/make_proto2.py $R $S/proto2
    DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
     -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
     -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1"
    REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c \
     src/core/vmu_native_runtime.c src/core/vmu_native_heap.c src/core/vmu_native_patch.c \
     src/core/vmu_native_stage_placement.c src/core/hash.c src/core/data.c"
    cd $R
    cc -std=c11 -O2 $DEF -I include -I $S/proto -I src/core $E/proto.c src/core/vmu_native_resolution_cache.c $REST -o $S/protobin
    cc -std=c11 -O2 $DEF -I $S/proto2 -I include -I $S/proto -I src/core $E/proto_full.c \
       $S/proto2/vmu_native_resolution_cache.c $REST -o $S/protofull
    cc -std=c11 -O2 $DEF -DB2_PROD -I include -I src/core $E/proto_full.c src/core/vmu_native_exit.c \
       src/core/vmu_native_resolution_cache.c $REST -o $S/prodfull
    cc -std=c11 -O2 $DEF -DB2_SINGLE -I $S/proto2 -I include -I $S/proto -I src/core $E/proto_full.c \
       $S/proto2/vmu_native_resolution_cache.c $REST -o $S/protosingle
    python3 -I $E/run_proto.py $B2_CORPUS $S/protobin  $S/proto.json
    python3 -I $E/run_proto.py $B2_CORPUS $S/protofull $S/full_proto.json
    python3 -I $E/run_proto.py $B2_CORPUS $S/prodfull  $S/full_prod.json
    python3 -I $E/run_proto.py $B2_CORPUS $S/protosingle $S/full_single.json
    B2_CORPUS=... python3 -I $E/single_rule.py $S/full_single.json $E
    B2_CORPUS=... python3 -I $E/rule_d_question.py $S/protosingle $S/full_single.json $E
    B2_CORPUS=... python3 -I $E/tables.py $S/proto.json $S/full_proto.json $S/full_prod.json $E
    B2_CORPUS=... python3 -I $E/am_census.py $S/am_census.json
    python3 -I $E/am_classes.py $S/am_census.json --list --json $E/audio64-classes.json > $E/audio64.txt

The harness runs take about a minute together, the AUDIO64 census
about 70 seconds.

## Limits

- The prototype is a measuring tool. It marks which rule carried a result
  after the fact (`proto_full.c`); production code decides it inside the
  check.
- Where the prototype is wider than the spec, and why the tables hold for
  the spec all the same:
  - Its second pass stands in front of every guarded call of the exit
    check: the record builder's call for programs with an SDK allocator,
    its call for reviewed programs without one, and the replay's own
    re-run for programs whose controller start-up is the deferred form.
    The spec puts it at the first of these only. None of the 14 has no SDK
    allocator (heap families 1 and 3, each with an initializer slot) and
    none has the deferred start-up (`single-rule.txt`, and the `deferred`
    field the harness prints). The program-extent step called the
    unwrapped check, today's rules, as the spec says.
  - It asks rule d's question (`firmware_exit_extra` beside one loader)
    beside any one loader and acts on a positive answer only. The spec
    asks it beside the compact loader only and refuses on anything but a
    positive answer. `rule-d-question.txt`: refusing on a negative answer
    beside the compact loader changes no program of the 426; refusing on
    one beside any loader would lose Boku Doraemon (its PVR loader's data
    word makes the answer negative).
  - Mask bit 2 also tries the PVR or the compact loader beside an
    ordinary pair, bit 4 the PVR loader beside the early pair, and bit 16
    discounts a word in any one loader's table. The classification
    afterwards refuses each of these, so no table row comes from them.
- `full-path.json` was made with rule sets 0, 63 and 127 only. That each
  of the 14 passes under its one rule alone, with the same record, is
  `single-rule.txt`.
- The source commit the copies were made from is `60cd7c8e`.
- The classes of the 25 discs no rule admits are by reading, with
  `scanner_sources.py`, `census.py` and `closure.py` as the mechanical
  part (`tables.py` holds the reading).
- The AUDIO64 census finds library functions only where their error texts
  are in the startup program, and callers only where a call or a pointer
  to the function is encoded plainly.
