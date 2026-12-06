# The data-word proof study: tools and tables

The study and round 2's spec:
[docs/cdda-data-word-proof.md](../../cdda-data-word-proof.md). Host
reading only, from source commit `cd0c1018a63d` (K-UI `f178e0bc09d5`'s
record path with round 1's six rules). No console, no build for delivery.

Nothing here holds program bytes. The tools read the corpus's programs in
place and print titles, ids, offsets, counts and digests.

## The tables

| File | What it holds |
|---|---|
| `proof.txt`, `proof.json` | The proof on the whole record path for all 426 programs: every program where the proof was asked, its answer as specified (variant 97) and with a MOVA read counted (99). `tables.py` asserts that the 136 programs the path passes today keep the same record and digest, and that the proof is asked only where today's path refuses |
| `audit.txt` | The independent check (`dw_audit.c`): islands by the proof's rule against a recursive descent from the program's entry, also in two weakened forms (any halfword opens; a call opens). Overlap of a proved island with reached code |
| `windows.txt` | The interior scanner alone on each window the B2 study found refused (`scanner-sources.txt` there), without and with the proof |
| `shapes.txt` | The shape of each guarded source in those windows: opener, delay slot, halfword and word entries (`shapes.py`) |
| `closure.txt` | Rule c's whole-body closure on Giga Wing J and U, without and with the proof: not cleared |

## The tools

| File | What it does |
|---|---|
| `make_dw.py` | Writes a scratch copy of `src/core/vmu_native_patch.c` with the literal island proof behind today's pool proof, switched at run time by `dw_on` (bits: 1 on, 2 MOVA counts, 4 RTS only, 8 no halfword entries, 16 no self-discharge, 32 no BRAF/RTE, 64 no second island). The spec's form is 97 (1, 32, 64); 99 adds MOVA |
| `dw_full.c` | Harness for the K-UI record path (round 1's rules on); the proof only after today's path refuses; replays every record with the proof off |
| `run_dw.py` | Runs a harness over every program of the corpus |
| `dw_audit.c`, `run_audit.py` | The independent check above |
| `dw_window.c` | The scanner on given windows of one program |
| `dw_closure.c` | Rule c's closure, as two scanner windows split at the thunk |
| `shapes.py`, `tables.py` | Write the tables |

`tables.py` and `shapes.py` use `corpus.py` from
[../cdda-b2-study-2026-12-05](../cdda-b2-study-2026-12-05) (it needs
`B2_CORPUS`, the unpacked bundle with `library.json` and `games/`).

## Running it again

    S=<scratch>; R=<repository>; E=$R/docs/evidence/cdda-data-word-study-2026-12-06; C=<unpacked bundle>
    mkdir -p $S/dw/proto
    python3 -I $E/make_dw.py $R $S/dw/proto
    DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
     -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
     -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
     -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1"
    REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c \
     src/core/vmu_native_runtime.c src/core/vmu_native_heap.c src/core/vmu_native_stage_placement.c \
     src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c"
    printf 'unsigned dw_on;\nstruct {unsigned a[18];} dw_stats;\n' > $S/dw/stub.c
    cd $R
    cc -std=c11 -O2 $DEF -I include -I src/core $E/dw_full.c $S/dw/proto/vmu_native_patch.c $REST -o $S/dw/dwfull
    cc -std=c11 -O2 $DEF -I include -I src/core $E/dw_full.c src/core/vmu_native_patch.c $S/dw/stub.c $REST -o $S/dw/dwprod
    cc -std=c11 -O2 -I include $E/dw_window.c $S/dw/proto/vmu_native_patch.c -o $S/dw/window
    cc -std=c11 -O2 -I include $E/dw_closure.c $S/dw/proto/vmu_native_patch.c -o $S/dw/closure
    cc -std=c11 -O2 -w $E/dw_audit.c -o $S/dw/audit
    python3 -I $E/run_dw.py $C $S/dw/dwprod $S/dw/prod.json 0
    python3 -I $E/run_dw.py $C $S/dw/dwfull $S/dw/proof.json 97 99
    python3 -I $E/run_audit.py $C $S/dw/audit $S/dw/proof.json $S/dw/audit-rules.json 0
    python3 -I $E/run_audit.py $C $S/dw/audit $S/dw/proof.json $S/dw/audit-mova.json 1
    python3 -I $E/run_audit.py $C $S/dw/audit $S/dw/proof.json $S/dw/audit-any-halfword.json 0 1
    python3 -I $E/run_audit.py $C $S/dw/audit $S/dw/proof.json $S/dw/audit-calls.json 0 2
    B2_CORPUS=$C python3 -I $E/tables.py $S/dw/prod.json $S/dw/proof.json $S/dw $S/dw/window $E
    B2_CORPUS=$C python3 -I $E/shapes.py $R/docs/evidence/cdda-b2-study-2026-12-05/scanner-sources.txt > $E/shapes.txt

`closure.txt` is the scanner closure binary run on the two Giga Wing
loaders (offsets in the file) with variants 97, 99 and 1, beside the B2
study's `closure.py`. Each harness run takes well under a minute.

## Limits

- The prototype is a measuring tool, not round 2's code. The spec places
  the proof in the scanner behind `KUI_NATIVE_EXIT_RULES`; round 2 builds
  it from the spec, with its own fixtures and host checks.
- The corpus is the bundle's copy of each disc. The owner's pressings can
  hold another program.
- The independent check is a recursive descent from the program's entry.
  Code reached only through computed jumps it cannot follow is not
  reached; a proved island over such code would not show as an overlap.
- No console. No independent read of the study was made.
