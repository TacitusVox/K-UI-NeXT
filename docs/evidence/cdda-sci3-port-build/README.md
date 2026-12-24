# CD music SCI3 port: build evidence (C1)

The build of `docs/cdda-sci3-port-spec.md` (amended 22 December 2026, the owner's answers D1 to D9 all
as recommended). Everything here is a host check or a count of a link. None of it is a console result.
No program, object or package is stored here: only text, scripts and their outputs.

## Commits on `sci3cd-build`

| Commit | One change |
|---|---|
| `b40b84d9` | Step 0: merge current Main `7df0af48`. No conflicts; the digest stayed at the pin `fced255e`. |
| `66d5cf58` | 1. `sci3.c`: the CD music form of `KUI_SCI3_SLICE`, with its two `#error`s. Moves the digest to `78e66fbf`. |
| `1328fc25` | 2. Tests: the CD music engine pair, its faults, the model's storage, two `make` targets. |
| `0c3dccf3` | 3. `Makefile.vmu-native-toy-suite-sci3-test`. Build (c) carries this commit's label. |
| `81d7e9c0` | 5. The pin: `reader_inputs_sha256` `78e66fbf…4cfe40`. |
| `66582b57` | Tests: the CD music runners resolve relative paths (see "Departures"). |

This folder (commit 4) and the record (commit 6) are not committed.

## Results

| Check | Result | File |
|---|---|---|
| 6: host scenarios 1-30, 256 random seeds | SAME: 828 blocks, 814,174 lines; 83 blocks ended at the old engine's resume (D1-a) | `host/test-sci3-cdda.txt`, `host/compare.txt` |
| 6: SCI3's own checks (13, 27) | 2 passed | `host/test-sci3-cdda.txt` |
| 6.4: two compile checks | both stop with their texts | `host/test-sci3-cdda.txt` |
| 6.4: deliberate faults | 23 of 23 caught (fault 21 three times) | `host/test-sci3-cdda-faults.txt` |
| 6.5: `make test-sci3`, `make test-sci3-faults` | pass; 77 of 77 faults | `host/test-sci3.txt`, `host/test-sci3-faults.txt` |
| 7.1: 15 CD music readers | all equal `reader-builds-c3.txt` | `proofs/7.1/a-h1-readers.txt` |
| 7.1: fix A, diag A | `194f92e6…`, `765c265d…` | `proofs/7.1/bc-modules.sha256` |
| 7.1: six SD readers, SCI4 physical | recorded bytes; `3110e06f…` | `proofs/7.1/c-*.txt`, `bc-modules.sha256` |
| 7.1: `2169b7ca8619`, dual, Test 84, physical, 24 CE recipes | before = after = packaged; 0 of 24 differ | `proofs/7.1/d.txt` |
| 7.1: Toy and MDK2 adapters | 6 of 6 the same | `proofs/7.1/adapters-compare.txt` |
| 7.1: SCI3's other uses (same object) | 26 of 26 the same | `proofs/7.1/same-object.txt` |
| 5.1: recipe dry run | `KUI_SCI3=0` 0 lines; `=1` two commands; both traps stop make | `proofs/recipe/` |
| 7.2 (a) | equals the delivered `3d55f24f…` | `build/programs.txt` |
| 7.2 (a) against (b) | only `resident-sci`, `stage`, `entry` (and the package) differ; every stage word accounted | `build/programs.txt`, `build/stage-account.txt`, `build/entry-account.txt` |
| 7.2 (c) against (b) | every differing word is the label or follows from it | `build/c-vs-b.txt` |
| Room (stop rule 3) | New resident 14,304 bytes (limit 14,420; sketch 14,220), free 1,568 | `build/room.txt` |
| Stack walk (D7, stop rule 6) | deepest 196 (today 212); 196 + 64 = 260 within 304 | `stack/stack-gate.txt` |
| Named depths | as the spec's sketch column, every row | `stack/depth-named.txt` |
| D9: take per block | today 14,366 (DMA) and 9,692 (programmed); SCI3 16,738 for both | `d9/d9-take-count.txt` |
| Recipe gates | the three symbol tools, `record_build`, `runtime_package build` and `verify`, `check_native_test_vga`: pass in (a), (b), (c) | `build/logs/` |
| 7.4: `make test-game-vga` | pass | `build/test-game-vga.txt` |
| 7.4: VGA catalog | 2,816 bytes; (c) = (b); (a) against (b) only its 248 pointers, each moved by 0x20 with the text | `build/vga-catalog.txt` |
| 7.5: admission, K-UI `8132389774cc` | both files admitted on L1484-1488; no answer differs | `proofs/admission-8132389774cc.txt` |
| 7.6: `--installed-has` | `3b9385f0698b`, `618a538c14e8`, `6a3aecb173cf`: PASS | `proofs/gui-lines.txt` |
| After the pin | `tests/test_stage_distribution.py` OK | `proofs/test_stage_distribution.txt` |

The console file is build (c): build `0c3dccf39d6a`, 373,808 bytes, SHA-256
`37159ab1a6d6b845d28e4d87016e270d25cf835afa20a4f772e906409fb3b50d`, payload 373,744 bytes, CRC-32
`C38D0BB1`. The control is the delivered `78b9fec622e6` (payload CRC-32 `CBA66E0A`); build (a) equals it.

## What the accounts say

- **(a) against (b).** The `.bin` programs other than the New resident are identical. The other linked ELFs
  are identical once their debug sections are removed; with them they differ (DWARF string offsets of two
  worktrees, not traced further). In the stage, 3,178 words are addresses that name the same symbol and
  offset in each build, 5 are lengths that end at a moved symbol, and one is zero fill. Two functions,
  `native_game_stack_unset` and `native_game_stack_set`, are compiled from `game_stack_symbols.h`: the header's
  pair moved from `0x8c0074e4` to `0x8c007280`, which shares one cache line with the next word, so the
  compiler writes back one line instead of two (12 bytes shorter). Their compile command is the same in
  both builds. Each of the five resident blobs equals its build's resident. The entry differs only in the two
  words that give the stage's length.
- **(c) against (b).** The label's 12 characters wherever a program prints it (one place in each resident
  and in the save worker, two in the native worker), the worker's relocation digest
  (CRC-32 and SHA-256 of the worker, recomputed), its copies in the stage and entry, and the package's two
  CRC-32 fields (recomputed). No size changes, so no address moves.
- **Build warnings.** The New resident's link prints "symbol in unexpected section" in the delivered build (a)
  too. The offsets and the count differ: 54 lines in (a), 36 in (c) (independent read, F7).

- **Independent read.** `independent-read/independent-read-build.md` (22 December 2026): go for packaging C1,
  findings F1 to F9, all notes. This README and `d9/d9-take-count.txt` carry its F6 and F7 corrections.

## Departures from the spec, and why

1. **Commit 1 was amended once** (8feb0551 became 66d5cf58). The first host run differed in scenario 14
   (`port.fault` set from outside): after the fault, the old engine's token wait counts its bytes and spends
   its budget with nothing clocked, so the next call resumes a stop wait (`PENDING`); SCI3's form broke out at
   the first byte and returned `RESET`. Spec 5.2 says each item copies the old engine and the host comparison
   holds the build to it, and SCI3 spec §10 item 10 is allowed only because a caller cannot see it. Here a
   caller could. The fix copies mode 66: the toy token no longer stops early on a fault. It is a slip in
   commit 1 against 5.2 item 3, which the comparison caught; it was not read as a spec problem, so stop rule 4
   was not applied. The owner may read that differently.
2. **Scenario 27's later calls are shown, not compared.** 6.2 says "results only from there", but the later
   fetch must differ by design (§10 item 5): the old engine clocks on and returns `OK`, SCI3 refuses with
   `RESET`. 6.3 allows items 2 and 5 "which show only after a fault". SCI3's own check 27 asserts the latch and
   that nothing more is clocked.
3. **7.1 ran twice.** At the first commit 1 and again at commit 3, which holds the amended commit 1. Both
   runs gave the same bytes. The adapters and the same-object row were rerun against the amended commit too.
4. **A sixth commit** (`66582b57`) after the pin. `make test-sci3-cdda-faults` passes relative paths and the
   runner changes folder, so under `make` every fault first ended unbuilt. Run by hand with absolute paths
   all 23 had been caught. Rewriting commit 2 would have changed commit 3's hash, which is build (c)'s label,
   so the fix is its own commit. Tests only; the digest does not move.
5. **The rebuild scripts** (`scripts/h1.sh`, `scripts/readers.sh`) are diag A's and the merge's, with the
   worktree path set to this branch's after checking that its `reader-builds-c3.txt` equals `dfdiag`'s
   (7.1, "Fixed paths").
6. **`build3.sh`** ran from the folder's top; it now calls `scripts/build.sh`. The commands are the same.
7. **Host same-object (earlier session).** The host rows compare objects built without sanitizers and `-g`,
   which change the code on their own.

## What stays unmeasured

- Everything on the console, including SCI3's lending code at the report gesture (pass rule 7).
- SCI3's time per block. D9 is a count of instructions, not a time.
- The ELFs' debug-section differences between two worktrees (the programs are identical without them).
- The other 14 CD music readers on SCI3, the Legacy resident on SCI3 (D2), the adapters' room.
- Any `make test` target beyond those the spec names.

## Files

- `scripts/`: `build.sh` (one reader, recipe as a variable, refuses a folder that is not empty),
  `build3.sh` (7.2's three builds), `wordcmp.py` ((c) against (b)), `stage_account.py` ((a) against (b)),
  `count_take.py` (D9), `admission.py` (7.5), `run_abcd.sh`, `h1.sh`, `readers.sh`, `adapters.sh`,
  `run_same.sh`, `run_same_host.sh` (7.1).
- `build/`: the programs table, both accounts, room, VGA, the recipe gate lines of each build.
- `stack/`, `d9/`: the walk, the named depths, the count and the disassembly it reads.
- `host/`: the host runs; the transcripts themselves (80 MB) are not kept, only their SHA-256.
- `proofs/`: 7.1, the recipe dry run, 7.5, 7.6 and the distribution test.
- `SHA256SUMS` covers every other file.
