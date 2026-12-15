<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the S5 spec (the heap call's route searches in a guarded cached scope)

For [cdda-s5-cached-route-bind-spec.md](../../cdda-s5-cached-route-bind-spec.md),
15 December 2026 (CST). Host only. **Nothing here is delivered.** No module
was packaged and nothing was run on a console. The prototype reader built for
the room, pin, model and stack counts was built in a scratch worktree and
then discarded. Its source edits are kept as `proto.patch`.

The original game files were read in place, for reading only, from the
corpus folder outside the repository. The scripts that read them ran with
`python3 -I`. They live outside the game folders. Model RAM dumps and logs
stayed in the session's scratch folder. **No game byte is in this folder.**
The outputs hold only IDs, step numbers, addresses, CCR and SR values,
counts and results.

## Files

| File | What it does |
|---|---|
| `make_emu_ccr.py` | Writes `emu_ccr.c`: round 3's late start-up model (`emu_late.c`, from `docs/evidence/cdda-f1-later-round-3-spec/make_emu_late.py`) with one more opt-in option, `EMU_CCR=1`. CCR becomes a register that starts at 0 (bootstrap 2 writes 0, and the relay exits with `0 \| 0x808`). A write stores `value & 0x81A7`, because ICI and OCI read back 0. The model prints the CCR at the first break, the heap call the stage hooks (spec 4.1) |
| `ccr_at_call.py` | Runs `emu_ccr` on every READY row of S1's check 5 (`docs/evidence/cdda-s1-zero-tail-cache/outputs/check5-route-E-s1.jsonl`, K-UI `24e67e824a4c` with reader `84b6a23bde6c`, route E). For each program it records the CCR at the call and the CCR writes before it (spec 4.1) |
| `ccr_at_site.py` | For the 18 READY programs where the base model's break did not hit, it runs the model to the stage's hooked call site, taken from the round's stage records. It reports the CCR there, or where the run ended (spec 4.1) |
| `live_reads.c` | Host program. It builds the stage's own discovery (`src/core/native_sdk_sci_route.c`, with the stage's early-family flags) and the image-only finder (`src/core/native_sdk_sci_family.c`), and runs them on a model RAM dump taken at the heap call. The callback is the stage's `native_read` over the dump. It logs each call's address, area and 32-byte line, and whether an earlier call already read that line (spec 3.5) |
| `live_points.py` | Takes the dump at each program's heap call (`EMU_DUMPAT`), runs `live_reads` on it, and writes one line per program (spec 3.5) |
| `proto.patch` | The prototype's source edits at `f6c87a08` (spec 3.2 to 3.6). **Scratch only.** The build follows the spec, not this patch |
| `build.sh` | The two prototype builds: S1's recipe with the switch off, and with `TOY_ROUTE_BIND_CACHED=1` |
| `pin_scopes.py` | Pins each linked heap-call scope to the standalone SDK scope's 272-byte shape. Only the parts the spec changes may differ: the admitted CCR, the restore value, the leaf, and the output size (spec 3.2) |
| `literals.py` | Lists which linked functions hold a literal naming each search, scope and leaf (spec 3.3) |
| `same_code.py` | Compares the S1 build and the prototype. The two searches, `native_read`, SHA-256 and the admission are the same code apart from relocated words (spec 3.3) |
| `scope_model.py` | Runs each linked scope in the standalone scope's instruction model (`tests/test_native_stage_discovery_scope.py`), changed only where S5 changes it. It also tracks cache lines. Includes the mutations (spec 7, check 3) |
| `stack_depth.py` | Closed stack depth of the bind's chain, in both builds (spec 3.5) |
| `room.sh` | Sections, stage end, the other parts' bytes, and the new symbols (spec 3.7) |
| `outputs/*` | Their outputs |

## Inputs

- Repository at `f6c87a08` (S1 accepted). The prototype worktree was
  detached at the same commit.
- The model chain was regenerated from the repository's generators. The
  first two hashes equal the earlier rounds' records:
  - `emu_r3s.c`: SHA-256 `8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63`
    (`docs/evidence/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py`);
  - `emu_late.c`: `838a61f79245ad0a93a11e6229b111ce8a256a59798e6322ac685a1b19c70bee`;
  - `emu_ccr.c`: `10072f182df76491c3794d588948f12e5f8741a508f7233d61614ef5e797113d`.
- `docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl`: the model's
  per-program bases and breaks.
- The corpus: the original game files of the 426 programs, read in place.

## Commands, as run

`R` is the repository, `P` the prototype worktree, `W` a scratch work
folder, `G` the corpus folder and `E` this folder.

    python3 -I $R/docs/evidence/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py ... $W/emu_r3s.c
    python3 -I $R/docs/evidence/cdda-f1-later-round-3-spec/make_emu_late.py $W/emu_r3s.c $W/emu_late.c
    python3 -I $E/make_emu_ccr.py $W/emu_late.c $W/emu_ccr.c
    cc -O2 -w $W/emu_ccr.c -o $W/emu_ccr
    python3 -I $E/ccr_at_call.py $G $W/emu_ccr $R/docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl \
        $R/docs/evidence/cdda-s1-zero-tail-cache/outputs/check5-route-E-s1.jsonl > $E/outputs/ccr-at-call-ready.jsonl
    python3 -I $E/ccr_at_call.py ... 1018 1019 169 170 > $E/outputs/ccr-at-call-2b.jsonl
    python3 -I $E/ccr_at_site.py $G $W/emu_ccr <stage records> 400000000 <the 18 IDs> > $E/outputs/ccr-at-site-18.jsonl
    cc -std=c11 -O2 -I$R/include -I$R/src/core -DKUI_NATIVE_SCI_EARLY_LOOP=1 -DKUI_NATIVE_SCI_EARLY_UNROLLED=1 \
        -c $R/src/core/native_sdk_sci_route.c -o lr_route.o
    cc -std=c11 -O2 -I$R/include -I$R/src/core -c $R/src/core/native_sdk_sci_family.c -o lr_family.o
    cc -std=c11 -O2 -I$R/include -I$R/src/core -c $R/src/core/hash.c -o lr_hash.o
    cc -std=c11 -O2 -I$R/include -I$R/src/core $E/live_reads.c lr_route.o lr_family.o lr_hash.o \
        -Wl,--unresolved-symbols=ignore-all -o $W/live_reads
    python3 -I $E/live_points.py $G $W/emu_ccr $W/live_reads <model-base.jsonl> $W/dumps \
        206:<extent> 207:<extent> 1284:<extent> 1285:<extent> 425:<extent> 1399:<extent> > $E/outputs/live-points.jsonl
    (cd $P && git apply $E/proto.patch)
    REPO=$P bash $E/build.sh s1 84b6a23bde6c     # must give cd62a170...affc
    REPO=$P bash $E/build.sh s5 5e5000000000     # scratch label
    python3 $E/pin_scopes.py $P $P/build/s5p-s5/stage.elf > $E/outputs/pin-scopes.txt
    python3 $E/literals.py ... > $E/outputs/literals.txt
    python3 $E/same_code.py <s1 stage.elf/.bin> <s5 stage.elf/.bin> <names> > $E/outputs/same-code.txt
    python3 $E/scope_model.py $P $P/build/s5p-s5/stage.elf > $E/outputs/scope-model.txt
    python3 $E/stack_depth.py $P $P/build/s5p-s1 > $E/outputs/stack-depth.txt   (and s5p-s5)
    bash $E/room.sh $P 84b6a23bde6c 5e5000000000 > $E/outputs/room.txt

`hash.c` refers to a symbol this host program does not need
(`kui_data_offset`), so the link ignores unresolved symbols. The searches
call only SHA-256 from it.

## Results in short

- **CCR at the heap call, over the 195 READY programs.** `0x105`: 168.
  `0x121`: 2. `0x125`: 2. **`0x000`: 5.** The five are Dave Mirra PAL and US
  (206, 207), Suzuki Alstare PAL and US (1284, 1285) and F1 Racing
  Championship (425), all with SR `0x700000f1`.
- **The 18 with no base-model hit.** At their call sites, 10 read `0x105`.
  8 are unresolved: the model does not reach their call. These are Toy
  Ranger 1352, Toy Commander 1354 and 1355, Toy Racer 1356, Grinch 522 and
  523, and MTV 691 and 692. Each has only the entry write before the point
  where the model stopped.
- **Round 2b's programs** (1018, 1019, 169, and 170 too): `0x105`.
- **Live reads at the heap call.** For each of the five CCR-0 programs the
  discovery makes 1 read, at `8C00FA00` (P1 RAM), and refuses (-1). The
  finder makes 0 reads and returns 1. There are no repeated lines and no
  refused or non-P1 reads. Vigilante 8, which is not admitted to the scope,
  makes 159 reads and binds.
- **The prototype.**
  - With the switch off it gives exactly S1's bytes (`cd62a170…affc`), built
    twice.
  - With the switch on: 377,044 bytes, SHA-256
    `7e5ff2da4048c2c998ef5f9997d67804456253f82d1f6189de697b820cd6c792`
    (scratch label).
  - The stage is +652 bytes, and its end moves `8CED8228` → `8CED84A8`.
  - Both scopes are PINNED. The searches are the same code.
  - Each scope passes 720 model cases (108 engaged) and rejects 21 of 21
    mutations.
  - The bind's closed stack depth goes from 1,100 to 1,156 bytes.
