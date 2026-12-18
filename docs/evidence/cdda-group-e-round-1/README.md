# CD music group E, round 1: Re-Volt (the build's evidence)

The build of `docs/cdda-group-e-round-1-spec.md` on Main `187cea66` with
the CD music reader S5 `713ffc33dbcf` (section 0, the amendment). K-UI
only; no reader changes. The owner's programs were read in place under
`B2_CORPUS` with `python3 -I`; nothing here holds program bytes, disc data
or saves: ids, addresses, sizes, digests and counts only. Scratch paths are
written `$SCRATCH`. Tags: [code], [count], [record], [inference].

## Commits

| Commit | What | Kind |
|---|---|---|
| `a2bb585b` | the spec's section 0: the base `187cea66`, S5, CART, the source checks, step 0's expectations, room | docs |
| `c3acaac7` | commit 1: layout rule D9 (the entry root) under `KUI_NATIVE_ENTRY_ROOT`; `Makefile.dc` `GUI_ENTRY_ROOT ?= 1` on the layout-rule objects and `vmu_native_heap.o` with a config file; the key text `layout rule D9 1`; D9 in the three rule-key lists (5/3, S3's 6/4, 5/3) and the log; host tests | source |
| `4316cf64` | commit 2: Re-Volt's three zero-tail rows (PAL, J, US) in `start_rows[]` after Star Wars Demolition (US), under `KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_ENTRY_ROOT`; the start-row host test | source |
| `2dd9a4d6` | the reader-inputs record (`config/distribution.json`, `a2410ae5…23ff`). No source change. **The new K-UI's source.** | record |

Deviations, each with its reason:
- **The reader-inputs record** (`2dd9a4d6`). The brief expected the
  fingerprint unchanged. It moves [count]: it names `Makefile.dc`,
  `vmu_native_layout.c`/`.h` and `vmu_native_heap.c`, which reader recipes
  list, although they compile them without the switch (check 2). The K-UI
  build stages its inputs through `stage_distribution.py`, which refuses a
  stale fingerprint, so the build cannot run without it. It follows the
  precedent of `4d8a905e` and `f45cecf8`, after check 6 showed every reader
  rebuilds to its recorded bytes.
- **Commit 1 was amended once before delivery.** The first
  `make test-shared-game-launch` failed in `test_games_native_witness.py`.
  It counts the consumers of `GMCACHE_LIST_FIXTURE_FLAGS`, and commit 1
  added a fourth, `test-games-native-cache-entry-root`. The test now
  allows that one, with the switch on it only. Commit 1 (`a2617413` →
  `c3acaac7`) and commit 2 (`fbf4a77d` → `4316cf64`) were rewritten
  locally (nothing was pushed). Their other sources are unchanged
  [code: `git diff fbf4a77d 4316cf64` is that test only]. Step 0, the
  stage, the probes and check 6 ran on those pre-amend trees. None of them
  reads that test.
- **The D9 host test uses authored code at the pass level.** A whole
  authored image that passes every uniform witness (initializer,
  constructor, wrapper, upper, gun, timers) was not feasible. So:
  - `uniform_entry_roots` and `raw_alignment` are tested on authored
    code;
  - "found under D9 only and only with the D12 bit" is shown on the
    originals by `d9_probe` (rules 0 and 2 find nothing for 961 to 964;
    rules 1 and 3 find rule 5) [count: `outputs/d9-probe-switch-*.jsonl`].
- **The start-row host test's authored allocator is TAIL32.** Line 2
  admits TAIL32 and DIRECT32 alike, and there is no authored DIRECT32
  fixture. The rest of the shape is each row's: the whole size, load,
  call 8 bytes on, prefix ending at the 32-aligned pool, pool ending at
  `8D000000`, and a tail of 131,044 zeros.

## Step 0, the launch check over the 426 (S5's actual file, first and repeat launch) [count]

`step0.sh` (S3's replay harness, production switches plus `KUI_NATIVE_ENTRY_ROOT`), `step0_compare.py`.

| Run | READY (first / repeat) | Rows whose answers differ from the base | File |
|---|---|---|---|
| base `187cea66` | 195 / 195 | n/a | `outputs/step0-base.jsonl` |
| commit 1 alone | 195 / 195 | 0 | `outputs/step0-compare-c1.txt` |
| commit 2 alone | 195 / 195 | 3: 962, 963, 964 gain "reviewed zero tail; executable N of M bytes", then the same refusal | `outputs/step0-compare-c2.txt` |
| both | **198 / 198** | **3: 962, 963, 964 UNSUPPORTED → READY**; repeat launches hit the stored record (S3) | `outputs/step0-compare-both.txt` |

Notes on the table:
- Lookup-only fields differ in every row with commit 1: each launch asks
  for one more key, D9's (`asked` +1, `gmcache_skipped` +1). Six
  programs ask for +2 on the first launch. These are not answers
  [count].
- The three records are the spec's digests exactly [count]:
  - 962: `bf8611b1…2114`
  - 963: `76b2b847…e57d`
  - 964: `02b4ee32…0f31`

  Dave Mirra's comparison was not needed.
- Each new record's lines are: the reviewed zero tail, the reviewed
  start-up pool, and layout rule D9.

## The prefix SHA (S2) [count: `outputs/prefix-probe-both.jsonl`]

K-UI's own calls, on the originals:
`kui_sha256_prefix_hash` → `kui_vmu_native_heap_start_row_extent` → `kui_sha256_prefix_digest`.

| | whole | prefix | resumes from mark | rehashed | digest = plain SHA-256 = row |
|---|---|---|---|---|---|
| 962 | 2,940,068 | 2,809,024 | 42 (2,752,512) | 56,512 | yes |
| 963 | 2,940,484 | 2,809,440 | 42 (2,752,512) | 56,928 | yes |
| 964 | 2,937,156 | 2,806,112 | 42 (2,752,512) | 53,600 | yes |

## The stage (S5's source `713ffc33`, end `8CED84A8`) [count: `outputs/stage-compare.txt`]

`stage.sh` is round 1b's `stage_f2b.sh` in S5's check 6 form, with the
model's stack `8C00F3BC` for 962 to 964.
- Base: 195 records.
- Both: 198 records.
- The 195 base records have the same record and the same answers in the
  build.
- The three new ones hold replay, release head, coherence and placement,
  and `stack_today` is true.
- Calls and pools:
  - 962: `8C078678`/`8C078680`, pool `8C2BDCC0`
  - 963: the same call, pool `8C2BDE60`
  - 964: `8C0785D8`/`8C0785E0`, pool `8C2BD160`

## Checks (spec 5)

1. **The base** [count: `outputs/check1-base-kui.txt`]. The recipe is
   `BUILD_ID=67db511b7a9d KUI_CLEAN_HEAD=67db511b7a9d` from `187cea66`.
   - It gives payload CRC32 `743C86AB`, not the installed `C351A138`.
   - `runtime.kui` is 4,011,356 bytes, SHA-256 `5e2c30e7…06be`,
     payload 4,011,292. `boot.kui` = `runtime.kui`.
   - **No CONTROL pair**, and the cause was not chased, as instructed.
     [inference: the installed build's channel or recipe differs from
     `build_distribution_gui.sh --candidate`; untested.]
2. **Switch off: pass** [count: `outputs/check2.txt`].
   - Every unit of every recipe in S1's `recipes.sh` was preprocessed
     without the switch, at the new tree and at a clean `187cea66`.
   - Of 2,180 units: 2,153 equal, 27 fail alike (missing generated
     headers, as S5's 27), 0 different.
   - 119 units open a changed file; all are equal.
   - Only K-UI's runtime recipe carries `-DKUI_NATIVE_ENTRY_ROOT=1`, on
     4 lines: `games_retail.c`, `vmu_native_heap.c`,
     `vmu_native_layout.c` and `vmu_native_resolution_cache.c`.
   - A first run with a base worktree that held a K-UI build gave 9
     "different" units. Each includes a generated `build/` file
     (splash art, TLS roots, KOS network units). It was rerun against a
     clean base.
3. **Host cases: pass** [count].
   - Exit-rules runner, all 17 states on commit 1 (the run was split by a
     container restart) and states marks, store, direct and entry on
     commit 2: `outputs/check3-exit-rules-commit*.txt`.
   - Layout rules: 7,367 checks with the switch off, 7,747 with it on.
   - Start-row test: 330 checks without the switch; 429 in the entry
     state (Re-Volt's 3 rows); 1,759 with marks and store.
   - Cache, entry root: 159,970 checks.
   - `make test-shared-game-launch`: rc 0, 27 PASS lines
     (`outputs/check3-test-shared-game-launch.txt`).
4. **The launch check over the 426: pass.** Step 0's "both" row; the three
   records are the spec's digests; every other row is equal.
5. **The stage: pass.** As above.
6. **Other modules keep their bytes: pass** [count: `outputs/check6.txt`].
   Built from `187cea66` and from commit 2:
   - the CD music recipe `2169b7ca8619` (= its packaged `a53928f7…`);
   - the installed dual f8807cb16561, the Test 84 dual and the physical
     root are equal at both;
   - the 24 Windows CE recipes: 0 differ;
   - CART `be05b52800ec` rebuilt = its packaged `7806f089…97f5`;
   - S5 rebuilt by its recipe = its packaged `74aeedca…f369`.

   The fingerprint moves from `e3d7cf57…f273` to `a2410ae5…23ff`
   (recorded in `2dd9a4d6`; see Deviations).
7. **The disc check, for the record** [count: `outputs/check7-reach.txt`].
   - The route rows for 962 to 964: exit family 7 with an early head.
   - The static disc-check routine (`8C01301C`) is named in their code in
     0 of 3.
   - The function-1 head is named in 3 of 3, with 3 references each.
   - Check failures: 0.
8. **Room: within the stop rule, no crossing** [count: `outputs/check8-room.txt`].
   - Base `.text` is `8C010000`–`8C234E80`. LOAD segments:
     - `8C010000` [.text]
     - `8C236000` [.init .fini .rodata .eh_frame]
     - `8C3E18A8` [.ctors .dtors .data .got .bss]
   - New `.text` is `8C010000`–`8C235100`. LOAD segments:
     - `8C010000`
     - `8C236000`
     - `8C3E1974`

     They have the same sections, in the same order.
   - Code room below `8C236000`: 4,480 → 3,840 bytes.
   - Object growth:
     - `vmu_native_layout.o`: code +628
     - `vmu_native_heap.o`: read-only +168
     - `games_retail.o`: code +24, read-only +37
   - Totals: code +652, read-only +205 (stop rule +1,024 / +512).
   - Payload 4,011,292 → 4,011,496 (of 4 MiB). Memory 8,028,580 →
     8,028,772 (of 8 MiB).
   - The spec's estimate was +572 / +201 [record].
9. **VGA: pass.** `make test-game-vga`: 64 profiles
   (`outputs/check9-test-game-vga.txt`).
10. **K-UI's admission: pass** [count: `outputs/check10-cdda-route.txt`].
    With S5's actual bytes and CART: 140 cases, as in the earlier records
    with explicit modules.

## The new K-UI [count: `outputs/kui-build.txt`, `outputs/kui-verify.txt`]

Built with `kui_build.sh` (the check 1 recipe) in a clean worktree at
`2dd9a4d6`, after `check_gui_lines.py` passed there (all five lines
contained).

| | |
|---|---|
| build ID | `2dd9a4d6d048` |
| `runtime.kui` = `boot.kui` | 4,011,560 bytes, SHA-256 `858a7a47ce78314599f2cc9a9e61655311b432f75e3ea6eb8e8bced2f42f0f69` |
| payload | 4,011,496 bytes, CRC32 `F6EDACC3`, memory 8,028,772 |

- `runtime_package verify` passes for both files and for S5.
- `stage_distribution.py --verify-gui` passes (1,556 checks) against a
  scratch KUI tree with S5 at `KUI/apps/games/retail-native-cdda.kui`.
- The switch reaches exactly the 4 objects
  (`outputs/kui-switch-reach.txt`).

## Not measured

- Any console run.
- Check 1's mismatch cause.
- A K-UI built with `GUI_ENTRY_ROOT=0`; check 2 is preprocessing, as the
  spec says.
- The exit-rules runner's states before marks, on commit 2. Commit 2
  changes only code under `KUI_NATIVE_ENTRY_ROOT` and a test, and check 2
  shows the preprocessing is equal without it [inference].
- No delivery record or ZIP was written at the build. They followed on
  18 December: [the delivery record](../../cdda-group-e-round-1-delivery.md);
  the packager `package.py`, its `package-*` copies and
  `outputs/package*.txt` are in this folder.

## Scripts

| Script | Purpose |
|---|---|
| `step0.sh`, `step0_compare.py` | step 0 and check 4 |
| `d9_probe.c`, `.sh` | the layout proof on the originals |
| `prefix_probe.c`, `.sh` | S2's path |
| `stage.sh`, `stage_compare.py` | check 5 |
| `check2.sh` | the switch off |
| `check6.sh` | other modules |
| `check7.sh` | the disc check |
| `room.sh` | check 8 |
| `kui_build.sh` | checks 1 and 8, and the build |
