<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the S1 spec (the stage's zero-tail check in a guarded cached scope)

For [cdda-s1-zero-tail-cache-spec.md](../../cdda-s1-zero-tail-cache-spec.md),
15 December 2026 (CST). Host only. Nothing was compiled for the Dreamcast,
built, packaged or run on a console. **No game file was read**: the scripts
read our own module files (kept in this repository's evidence), our own
makefiles in dry runs, and an earlier round's output. Python ran with
`python3 -I`. Scratch files (the clean worktree at `3b6a3017`, the dry-run
logs, objdump's temporary payload) stayed in the session's scratch folder.

| File | What it does |
|---|---|
| `recipes.sh` | Dry runs (`make -n -B`, nothing compiled) of every build step of the source inventory of 11 December, A1's CD music recipe (label `75805fbde542`) and the CART lease recipe (`be05b52800ec`). For each, counts the compile lines that carry `-DKUI_NATIVE_ZERO_TAIL=1` and prints the stage units' cache and zero-tail switches (spec 4.1) |
| `modules.py` | Of the module files kept in `docs/evidence/`, which carry the line "VERIFIED ZERO TAIL" (printed only by `native_zero_tail_select`) and which the extent scope's pinned 54-halfword body (spec 4.1) |
| `linked_read.py` | Reads `75805fbde542`'s payload at `8CDFE000` as the diagnosis's `linked.py` does: the extent scope and its literals; `native_zero_tail_select` and its calls; the zero-tail proof and `direct()`: stores by base register, frame, calls, rts, literals (spec 3.1, 3.5) |
| `same_proof.py` | The proof and `direct()` in round 3's `40a75f064390` (where the diagnosis counted the loops) and A1's `75805fbde542`: the same bytes apart from relocated address words (spec 3.5) |
| `zt_baseline.py` | From A1's check 7 output (K-UI `24e67e824a4c`'s records of the 195 READY programs through round 1's stage check, at `8CED8188`): the records that take the zero tail (spec 4.2) |
| `bounds_s1.py` | The saving per zero-tail launch, by the diagnosis's method and assumptions (spec 5) |
| `outputs/*.txt` | Their outputs |

Commands, as run (`S` the scratch folder, `E` this folder, `R` the repository):

    git worktree add --detach $S/wt 3b6a3017; ln -s $R/.deps $S/wt/.deps
    WT=$S/wt DRY=$S/dry bash $E/recipes.sh > $E/outputs/recipes.txt 2>&1
    python3 -I $E/modules.py $R > $E/outputs/modules.txt
    TMPDIR=$S python3 -I $E/linked_read.py $R/docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui \
        $R/.deps/sh-elf/bin/sh-elf-objdump > $E/outputs/linked-read.txt 2>&1
    python3 -I $E/same_proof.py $R/docs/evidence/cdda-f1-later-round-3/retail-native-cdda-40a75f064390.kui \
        $R/docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui > $E/outputs/same-proof.txt
    python3 -I $E/zt_baseline.py $R/docs/evidence/cdda-disc-check-a1/outputs/check7-stage-8CED8188.jsonl \
        > $E/outputs/zt-baseline.txt
    python3 -I $E/bounds_s1.py > $E/outputs/bounds-s1.txt

Each was run twice (first from the scratch copies, then from this folder);
both runs gave byte-identical outputs. `recipes.sh` left the worktree with
no change to a tracked file.

## Results in short

- **Reach** (`recipes.txt`, `modules.txt`): only A1's CD music recipe
  compiles the stage with `KUI_NATIVE_ZERO_TAIL` (96 compile lines, the
  stage unit and `retail_stage.S` among them). K-UI compiles its own check
  on three objects. No other installed recipe, the CART lease reader
  included, has it. Of 118 module files kept, only the five CD music readers
  since round 1 carry "VERIFIED ZERO TAIL"; 90 carry the extent scope.
- **Linked** (`linked-read.txt`): base `8CDFE000` from the extent scope's
  own P2 literal. Extent scope at `8CE241C0` (proof `8CE0D5E8`).
  `native_zero_tail_select` `8CE016B8` to `8CE01724` calls the seed reader,
  the proof `8CE0D370`, then the screen line. The proof: 277 instructions,
  16 stores all through R15, frame 60 bytes, calls only `direct()`
  (`8CE0D08C`, twice), one rts. `direct()`: 20 instructions, no store, no
  call.
- **Same code** (`same-proof.txt`): the proof equals `40a75f064390`'s over
  632 bytes, apart from one relocated word (the address of `direct()`);
  `direct()` is byte-identical.
- **Baseline answers** (`zt-baseline.txt`): 6 of 195 records take the zero
  tail (Star Wars Demolition ×2, Vigilante 8 ×2, Dave Mirra ×2), all replay;
  the base and prototype stage columns are equal in every record.
- **Saving** (`bounds-s1.txt`): today 2.7 to 5.3 s, with S1 0.69 to 1.19 s,
  saving 1.6 to 4.5 s per zero-tail launch [estimate].

## Inputs

| Input | SHA-256 |
|---|---|
| `docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui` | `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd` |
| `docs/evidence/cdda-f1-later-round-3/retail-native-cdda-40a75f064390.kui` | `9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a` |
| `docs/evidence/cdda-disc-check-a1/outputs/check7-stage-8CED8188.jsonl` | `deb7a55da0b44ed64f07f60e89ce0111e4fe3b2d1403f42007905dabe81cf7cd` |

## Files

| File | SHA-256 |
|---|---|
| `recipes.sh` | `892b78bbd39d28854b1d79c9699a2e493c94aa48e0aaad1b489815173c24dc2d` |
| `modules.py` | `c6222e3c9a0064878f369fb77ee1028865fa74f9bf676d183073ac66c9ed2dbc` |
| `linked_read.py` | `b338e5893cef3adbc29ef6f70083526a2266c4fe39500be46626fd584d31ac5f` |
| `same_proof.py` | `7670ff06d3f53c4cbcfb4479505f735600fa3e818201126795594cd62e142d6e` |
| `zt_baseline.py` | `19013497ad0c09a1d5f7b089010309f40e57b90f383bdc0b34068297792d0883` |
| `bounds_s1.py` | `2fb3fb57712f687e03dc14e47d4d242763d6c0ed3b0b0ab5983f9c6642e770b8` |
| `outputs/recipes.txt` | `83df24986855c13cd54e5d771735f9fdfc1a53197eb50e31dc9edfaa57f10fb0` |
| `outputs/modules.txt` | `68b0c690691380acbfa00ccde6938dafde1210c7cd155290f28685e3e84e6228` |
| `outputs/linked-read.txt` | `8d3557d560c8f8e5a245bc1b7d27f802ebf25d6abe5b308967e48a842881449e` |
| `outputs/same-proof.txt` | `0ad9030d37f9068e32cb48dcd28ee9104d3548ce1f99d9937a83a51477623b78` |
| `outputs/zt-baseline.txt` | `47d78625a6df49a3b3eb3a3c9a9ad8fab1000142090fd62c1e6ef6df34d291ed` |
| `outputs/bounds-s1.txt` | `9f225926b75ad0a25b6d1cd83903feb2fd78b554c95d274636e222c4ad0678f4` |

## Limits

- The dry runs read the recipes at `3b6a3017`. The installed modules other
  than the CD music reader were built at older commits; the module-file scan
  (`modules.py`) covers only the module files kept in this repository.
- K-UI's dry run uses `make -k`: the module bundle cannot be made in a dry
  run (exit 2), and the remaining 285 compile lines were read.
- The linked read finds functions by their screen line, their literals and
  their first push; it is a read of our own bytes, not a symbol table (no
  ELF of `75805fbde542` is kept). The build's checks read the ELF.
- The stage check output reused here was made by A1's build (round 1's
  `stage_check.c`); it was not rerun. The build reruns it (spec check 6).
- Every time in `bounds-s1.txt` is an estimate on stated assumptions.
