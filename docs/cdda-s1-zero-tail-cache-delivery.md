<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: fix S1, the stage's zero-tail check in a cached scope (delivery)

Built and packaged 14 December 2026 (CST; packaged 19:32 CST,
America/Chicago); records finished 15 December. **Not yet run on the
console.** The independent read of the source commit was not run here
(the coordinator arranges it).

- Spec: [cdda-s1-zero-tail-cache-spec.md](cdda-s1-zero-tail-cache-spec.md),
  approved by the owner with Vigilante 8 PAL added (section 10).
- The diagnosis it follows:
  [evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md)
  (row S1).
- Step 0 and the build checks:
  [evidence/cdda-s1-zero-tail-cache](evidence/cdda-s1-zero-tail-cache/README.md).
- The base: [cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md)
  (K-UI `24e67e824a4c`, reader `75805fbde542`, accepted 15 December for
  Dave Mirra). S1 is built beside round 2b and tested on its own against
  `75805fbde542`; nothing is stacked on round 2b.

## What changed

One behaviour change, in one source commit, the CD music reader's stage
only.

- `84b6a23b` under `KUI_NATIVE_CACHED_ZERO_TAIL` (recipe flag
  `TOY_ZERO_TAIL_CACHED`; it needs `TOY_ZERO_TAIL=1`, the cached extent
  and cached code, and is an error on the physical-disc stage): a new
  entry `kui_vmu_native_cached_zero_tail` in
  `native_proof_cache_scope.inc`, the extent scope's 54 instructions and
  8 literals with its proof literal naming
  `kui_vmu_native_program_zero_tail`. `native_zero_tail_select()` calls
  it instead of the proof. The proof, its arguments and its answer do not
  change. With host tests. With the switch off the reader rebuilds
  `75805fbde542`'s bytes.
- `7da1cf88` the reader-inputs record. No source change.
- Before them, `01d86798` merges remote Main `12bda8fa` (no reader
  change: A1's reader rebuilds exactly on the merge).

No report row, no screen line, no capability bit: the word stays
`0xFF8003FF`, so K-UI `24e67e824a4c` gives every one of the 426 programs
the same answer (READY 195). K-UI is not rebuilt or delivered.
`gui-lines.json` does not change.

New file [count]:
- CD music reader: build `84b6a23bde6c`, 376,392 bytes, SHA-256
  `cd62a1706476f4d00b1b4a0eeea7f31491a69ec5c8e991b6bdbb25889219affc`,
  payload 376,328 bytes, CRC32 `CB34BB0A`; word `0xFF8003FF`, lease
  0x47000; stage end `8CED8228`. A1's recipe with
  `TOY_ZERO_TAIL_CACHED=1` (`build.sh new`), at commit 1 and again at
  commit 2 to the same bytes.

Room [count], within the stop rule: stage +160 bytes (spec estimate 140
to 144, stop 192: the 140-byte scope and 20 bytes of section padding),
end `8CED8188` → `8CED8228` (163,288 bytes below `8CF00000`); worker
equal with the label replaced; auxiliary, front page (2,236 of 4,096)
and low hook unchanged; low reader equal with the label replaced.

## Checks

Step 0 and the spec's checks 1 to 10; details and outputs in the build
record. In short:
- Step 0: Main `12bda8fa` merged; `--installed-has 40a75f06` passes;
  A1's reader rebuilt to `b284a4a3…361443dd`; the spec's `recipes.sh`
  output is byte-identical to its record.
- 1: switch off, `b284a4a3…361443dd` at commits 1 and 2.
- 2: 2,172 preprocessing units of the installed recipes and K-UI; 0
  differ without the switch; 22 open a changed file. 27 need generated
  headers in both trees: the 2 that include a changed file were rerun
  with their header and are equal; the other 25 were not compared.
- 3: the zero-tail and extent scopes each pass 6,144 instruction-model
  cases and reject 20 mutations; the select calls the scope, the base's
  calls the proof; the proof's host tests pass in the zero-tail and
  disc-check states; the witness test stops only at its known statement.
- 4: the linked proof is the same 632 bytes as A1's; the select differs
  only in its call literal and 4 relocated words.
- 5: K-UI `24e67e824a4c` with the actual new file: 426 rows, none differ
  from A1's; READY 195. Production admission on the CD music route (and
  the CART route on `be05b52800ec`): PASS.
- 6: the stage check at both ends (`8CED8188`, `8CED8228`): 195 records,
  the same answers; the six zero-tail records as the spec's.
- 7: every other module keeps its bytes (the installed CD music reader,
  the installed and Test 84 duals, the physical root, 24 Windows CE
  recipes); the CART lease reader rebuilt equals its packaged bytes.
- 8: VGA: handoff, catalog and packaged boot stage; `make test-game-vga`.
- 9: room, above.
- 10: gui-lines, before the build and before packaging.

## Delivered

- `KUI-CD-Music-s1cache-14DEC2026-1932-CST-24e67e824a4c-84b6a23bde6c.zip`,
  457,005 bytes, SHA-256
  `b0bbaaae9e59a400320abe83646dffbf87256c34b29d07f25831e025a698534d`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | changed (Part B) | `84b6a23bde6c` | 376,392 | `cd62a170…9219affc` | `CB34BB0A` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `20B82C5A03932718BD466B629CAC2BE2` | | 154,112 | `2572aceb…50a8b824` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control and Part A, A1's reader | `75805fbde542` | 376,232 | `b284a4a3…361443dd` | `F3DC12C1` |

- Retained, not in the archive: K-UI `24e67e824a4c` (`KUI/boot.kui`,
  `KUI/runtime.kui`), the CART lease reader `be05b52800ec`, every other
  reader, adapter and helper under `KUI/apps`, the Windows CE and Smash
  Pack modules, banks and selection records, settings, virtual VMU
  cards, saves and games.
- No K-UI, no KUP, no updater catalog entry, no bank, no activation
  record, no user data.
- The README's first step: confirm the Diagnostics page's first line
  names `24e67e824a4c` (no photo).
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `runtime_package verify` on both modules; no
  model names in the text files
  (`evidence/cdda-s1-zero-tail-cache/outputs/package-verify.txt`).
- Packager: `evidence/cdda-s1-zero-tail-cache/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; the same
images, card and settings for every run; a cold CD boot from the copied
root before each launch (not Restart K-UI). A phone video of each launch.
Part A on the CONTROL reader first, then Part B on the new reader, then
C1. `STREAM.TXT` is copied once, before Part A. Bring back the videos (or
the times), `KUI/SURVEY/STREAM.TXT` and one line per run.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Launch |
|---|---|---|---|---|
| A1, A2 | `75805fbde542` (CONTROL) | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | first, repeat |
| A3, A4 | `75805fbde542` (CONTROL) | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | first, repeat |
| A5, A6 | `75805fbde542` (CONTROL) | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | first, repeat |
| B1, B2 | `84b6a23bde6c` | Dave Mirra Freestyle BMX (PAL) | `94735121` | first, repeat |
| B3, B4 | `84b6a23bde6c` | Star Wars Demolition (PAL) | `ED2B99ED` | first, repeat |
| B5, B6 | `84b6a23bde6c` | Vigilante 8: Second Offense (PAL) | `8B124A00` | first, repeat |
| C1 | `84b6a23bde6c` | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | once |

Marks on the video:
- M0: the owner starts the game in K-UI;
- M1: the reader's first screen, "LOADING OWNER IP AND EXECUTABLE";
- M2: "COLD 05 NATIVE RESOLUTION BEGIN";
- M3: "VERIFIED ZERO TAIL";
- M4: the game's first picture.

Per run: K-UI to the reader (M1 − M0), the reader to the game (M4 − M1)
and the zero-tail check (M3 − M2). C1 takes no zero-tail check: M0, M1
and M4 only.

- **Why the A runs:** no console timing of this phase exists; the
  measurement checkpoint asks for a baseline with the same settings in
  the same session.
- **Why first and repeat:** no zero-tail record is stored, so both
  launches should take the same time; together they give the spread.
- **Why C1 (the one control):** every stage address after the new entry
  moves (160 bytes) and every launch runs the moved stage. F1 Racing
  Championship does not reach the scope and played on `75805fbde542`.
  Host checks 5 to 7 cover every other program's route, record and the
  other readers' bytes.
- Not run: the US discs of the three games (the same code path; check 6
  shows their answers unchanged), and every other CD music game.

**Expected** [estimate]: M3 − M2 about 3 to 5 s on the A runs and about
1 s on the B runs; M4 − M1 shorter by about the same; M1 − M0 the same
within the spread (K-UI is unchanged). All four games play.

The reading table is the spec's section 9 and the archive's README:
- M3 − M2 shorter by 1 s or more in Part B and all play: S1 works.
- M3 − M2 the same within about 0.5 s: check the report's BUILD line
  (`75805fbde542` in Part B means the old reader ran); otherwise read
  the linked scope against the console's CCR.
- No VERIFIED ZERO TAIL in Part B, and NO MATCHING NATIVE CACHE -
  SCANNING: the entry answered false; a build defect.
- A page, fault or hang after VERIFIED ZERO TAIL on B runs only: run the
  same disc on CONTROL.
- C1 differs: stop; run it on CONTROL.
- Star Wars Demolition stops in Part A: not S1 (its first run on
  `75805fbde542`); stop and note the page.
- M1 − M0 differs between the parts: not S1; the spread or the card.

## Not established

- Any console behaviour. **Every time is an estimate**; no console timing
  of this phase exists yet.
- The linked proof was not executed on the originals; its answers are
  carried by identical code (check 4) and the host stage check (check 6).
- The scope's guard does not test SR or MMUCR; S1 relies on the relay's
  state, as the accepted extent scope does. The scope model checks CCR
  and the purge, not SR or MMUCR.
- Check 2: 25 header-less preprocessing units were not compared (none
  includes a changed file).
- `make test-shared-game-launch` was not run as a whole, and the base's
  other known failures were not rerun: the step named the spec's checks
  only. `test_toy_test_switches` fails the same way at the merged base
  and with S1.
- How much of the owner's "slow to leave the reader" this is: K-UI's
  phase before the reader (S2, S3) and COLD 40 to 41 (S4) are unchanged.

## Deviations from the spec

- Main `12bda8fa` was merged first (`01d86798`), as the coordinator asked.
- The spec says the build waits for round 2b and takes its reader as
  CONTROL; the coordinator's brief overrides that: S1 is built now
  against `75805fbde542` and tested on its own.
- The `#error` for the switch without `KUI_NATIVE_ZERO_TAIL` sits just
  before the `#if KUI_NATIVE_ZERO_TAIL` block, not inside it, where it
  could never fire.
- The spec's `same_proof.py` and `linked_read.py` needed S1 variants (two
  scope copies; a select that calls the scope).
- The CE compare ran one recipe at a time (the shared disk was nearly
  full). Commits 1 and 2 were built in one worktree, detached at each in
  turn; the admission and `make test-game-vga` ran there at commit 2,
  not in a K-UI worktree at `24e67e82`.
- The stage grew 160 bytes, not the estimated 140 to 144 (section
  padding), within the 192-byte stop.
- The archive name follows the brief, `KUI-CD-Music-s1cache-…`, not the
  spec's form.

## Independent read (15 December 2026)

One read-only read of `84b6a23b` against the spec. Verdict: no high or
medium defects. The new entry is the extent scope's code with only the
proof literal changed (frame, forwarding, CCR test and set, whole-RAM
purge before the restore, bypass and all 8 literals match). The zero-tail
proof is pure: it reads the image, its literals and locals, calls only
`direct()`, writes no global. Nothing else runs inside the scope (IMASK 15,
no BIOS call, store queue or DMA). The `#error` fires where it can. With
the switch off the preprocessed text is the same. Three low notes, all in
the tests, none fixed this round:

1. `tools/check_vmu_native_cache_gateway.py:659-662`: the zero-tail case's
   "no write outside the two frames" check cannot fail as modelled; the
   proof's purity rests on step 0's linked read.
2. `tools/check_vmu_native_cache_gateway.py:779-783`: the stray-literal
   scan covers executable sections only, not a proof pointer in data.
3. `tests/test_native_zero_tail_scope.py` is not wired into a make target
   or the shared audits, which pin only the extent scope.

Guard gap, as the spec (3.5) accepts: like the extent scope, the entry
checks CCR only, not SR or MMU. Not a regression on this route.

## Console result and acceptance (15 December 2026)

One launch per game (the owner's rule from 15 December), Part A on A1's
reader, Part B on `84b6a23bde6c`. The zero-tail check: about 3 s to about
1 s on Dave Mirra, Star Wars Demolition and Vigilante 8 (PAL each); F1
Racing Championship reached its intro. [Baseline](evidence/cdda-s1-zero-tail-cache/console-2026-12-14-baseline/README.md),
[Part B](evidence/cdda-s1-zero-tail-cache/console-2026-12-14-partB/README.md).
The owner: "Accept S1 and spec S5". **Accepted 15 December.**
