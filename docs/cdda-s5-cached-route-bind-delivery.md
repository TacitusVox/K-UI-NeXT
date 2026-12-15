<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: fix S5, the heap call's route searches in a guarded cached scope (delivery)

Built and packaged 14 December 2026 (CST; packaged 22:23 CST,
America/Chicago); records finished 15 December. **Not yet run on the
console.** The independent read of the source commit was not run here
(the coordinator arranges it).

- Spec: [cdda-s5-cached-route-bind-spec.md](cdda-s5-cached-route-bind-spec.md),
  approved by the owner with Suzuki Alstare added ("Accept S2 and build
  S5 with Suzuki").
- The diagnosis it follows:
  [evidence/cdda-cold40-dave-mirra-diagnosis](evidence/cdda-cold40-dave-mirra-diagnosis/README.md).
- Step 0 and the build checks:
  [evidence/cdda-s5-cached-route-bind](evidence/cdda-s5-cached-route-bind/README.md).
- The base: S1's accepted reader `84b6a23bde6c`
  ([record](cdda-s1-zero-tail-cache-delivery.md)) with S2's accepted K-UI
  `5e555cf70a86` ([record](cdda-s2-prefix-sha-delivery.md)). The baseline
  is S2's console run of 14 December
  ([result](evidence/cdda-s2-prefix-sha/console-2026-12-14/README.md));
  S1's Part B is the older reference. Nothing is stacked on round 2b.

## What changed

One behaviour change, in one source commit, the CD music reader's stage
only.

- `713ffc33` under `KUI_NATIVE_CACHED_ROUTE_BIND` (recipe flag
  `TOY_ROUTE_BIND_CACHED`; it needs `TOY_LATE_ROUTE=1` and
  `TOY_ZERO_TAIL_CACHED=1`, and is an error on the physical-disc stage):
  two new entries in `native_proof_cache_scope.inc`,
  `kui_native_heap_cached_route_discover` (the route discovery, through a
  4-argument leaf and a 44-byte result) and
  `kui_native_heap_cached_sdk_family` (the SDK family finder, 16-byte
  result). Each is the standalone SDK scope's code, admitted only when
  CCR is exactly 0; it turns both caches on (`0x909`), runs the search,
  purges the whole RAM from the cache and restores `0x808` (both off,
  as found). The bind and the wait call them instead of the searches.
  The searches, their arguments and their answers do not change. One
  screen line after COLD 40: `COLD 40 CCR xxxxxxxx`. With host tests.
  With the switch off the reader rebuilds `84b6a23bde6c`'s bytes.
- `f45cecf8` the reader-inputs record. No source change.

No report row, no capability bit: the word stays `0xFF8003FF`, so K-UI
gives every one of the 426 programs the same answer (READY 195). K-UI is
not rebuilt. `gui-lines.json` does not change (`installed` stays
`5e555cf70a86`, which this archive restores).

New file [count]:
- CD music reader: build `713ffc33dbcf`, 377,044 bytes, SHA-256
  `74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369`,
  payload 376,980 bytes, CRC32 `E9CBD75C`; word `0xFF8003FF`, lease
  0x47000; stage end `8CED84A8`. S1's recipe with
  `TOY_ROUTE_BIND_CACHED=1` (`build.sh new`), at commit 1 and again at
  commit 2 to the same bytes.

Room [count], within the stop rule: stage +652 bytes (stop 768), end
`8CED8228` → `8CED84A8` (162,648 bytes below `8CF00000`); worker,
resident-sci and resident-legacy equal with the label replaced;
auxiliary, front page (2,236 of 4,096) and low hook unchanged.

## Checks

Step 0 and the spec's checks 1 to 10; details and outputs in the build
record. In short:
- Step 0: Main `12bda8fa` already contained, no merge; `--installed-has
  40a75f06` passes (an ancestor of `5e555cf7`); S1's reader rebuilt to
  `cd62a170…9219affc`; the spec's `recipes.sh` output is byte-identical
  to its record; the prototype's bytes rebuild.
- 1: switch off, `cd62a170…9219affc` at commits 1 and 2.
- 2: 2,172 preprocessing units of the installed recipes and K-UI; 0
  differ without the switch; 18 open a changed file, all equal. 27 need
  generated headers in both trees: the 2 that include a changed file
  were rerun with their header and are equal; the other 25 were not
  compared.
- 3: each new entry passes 720 instruction-model cases (108 with the
  caches engaged) and rejects 21 of 21 mutations; it is the standalone
  scope's code but for the CCR test, the restore, the leaf and the
  output size; only the bind names the discovery scope and only the wait
  the finder scope; the bind's closed stack depth is 1,156 bytes (limit
  1,172). The recipe dry run carries the define only with the flag, and
  refuses it without its two prerequisites. The existing zero-tail,
  extent, standalone SDK and discovery scope models, the late route test
  on the five originals (605 checks) and the route's reader tests (33,366
  checks) pass as at the base.
- 4: the discovery, the finder, the native read, SHA-256 and the
  admission are the same code as S1's; the wait differs only in its call
  literal (and 3 relocated words).
- 5: K-UI `5e555cf70a86`'s source with the actual new file: 426 rows,
  none differ from S1's; READY 195; the same with `24e67e824a4c`'s.
  Production admission on the CD music route (and the CART route on
  `be05b52800ec`): PASS in both.
- 6: the stage check at both ends (`8CED8228`, `8CED84A8`): 195 records,
  the same answers.
- 7: every other module keeps its bytes (the installed CD music reader,
  the installed and Test 84 duals, the physical root, 24 Windows CE
  recipes); the CART lease reader rebuilt equals its packaged bytes.
- 8: VGA: handoff, catalog and packaged boot stage; `make test-game-vga`.
- 9: room, above.
- 10: gui-lines, before the build and before packaging.

## Delivered

- `KUI-CD-Music-s5bind-14DEC2026-2223-CST-5e555cf70a86-713ffc33dbcf.zip`,
  6,206,041 bytes, SHA-256
  `5d3a9b480a8958303bfab5eeff408f338c97538eacc53d1c19c12471eead0155`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | changed | `713ffc33dbcf` | 377,044 | `74aeedca…4a15f369` | `E9CBD75C` |
| `KUI/boot.kui` | retained, exact copy of S2's delivered file | `5e555cf70a86` | 3,906,204 | `f1b41de7…ad9717ad` | `3A558CA4` |
| `KUI/runtime.kui` | retained, exact copy of S2's delivered file (= `boot.kui`) | `5e555cf70a86` | 3,906,204 | `f1b41de7…ad9717ad` | `3A558CA4` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `E27F152539CFE5E7B77A34906A973E0D` | | 154,112 | `57337e4c…fe661536` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, S1's reader | `84b6a23bde6c` | 376,392 | `cd62a170…9219affc` | `CB34BB0A` |

- The K-UI files: the owner's card had just taken round 2b's archive
  (K-UI `fdec3387be2a`, reader `9d30e9155a1e`). On the coordinator's
  instruction this archive carries S2's K-UI back, copied byte for byte
  from `KUI-S2-prefixsha-14DEC2026-2022-CST-5e555cf70a86.zip`, not
  rebuilt; the README says it restores S2's K-UI over round 2b's.
  Round 2b's reader and K-UI are not used.
- Retained, not in the archive: the CART lease reader `be05b52800ec`,
  every other reader, adapter and helper under `KUI/apps`, the Windows
  CE and Smash Pack modules, banks and selection records, settings,
  virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- The README's first step: confirm the Diagnostics page's first line
  names `5e555cf70a86` (no photo); if it names another build (round
  2b's `fdec3387be2a`), say so before running.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `runtime_package verify` on the three modules;
  `boot.kui` = `runtime.kui` = S2's archive members; no model names in
  the text files (`evidence/cdda-s5-cached-route-bind/outputs/package-verify.txt`).
- Packager: `evidence/cdda-s5-cached-route-bind/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; the same
images, card and settings as the S2 run of 14 December; a cold CD boot
from the copied root before each launch (not Restart K-UI). One launch
per game, a phone video of each. Bring back the videos (or the times),
`KUI/SURVEY/STREAM.TXT` and one line per run with the `COLD 40 CCR`
value.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Role |
|---|---|---|---|---|
| B1 | `713ffc33dbcf` | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | target |
| B2 | `713ffc33dbcf` | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | target |
| B3 | `713ffc33dbcf` | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | the control |
| B4 | `713ffc33dbcf` | Suzuki Alstare Extreme Racing (PAL, T17703D-50) | `5EF8662C` | target |

Marks: M0 (A pressed in K-UI), M1 (LOADING OWNER IP AND EXECUTABLE),
C40 (COLD 40 SDK ROUTE BIND BEGIN), the CCR line's value, C41 (SDK SCI
ROUTE WAITS / LEVEL 0, or COLD 41), BL (black), M4 (the game's first
picture). Per run: C41 − C40, M1 to BL, M4 − M1 and the CCR value.

- **Why B3 (the one control):** it goes through the new code but has a
  cache on (`00000121`), so the scope must refuse it and it must start
  as before. Every stage address after the new entries moves and every
  launch runs the moved stage. Host checks 5 to 7 cover every other
  program's route, record and the other readers' bytes.
- **Why B4:** the owner asked for Suzuki; it takes the same path. Its
  wait on this line has never been timed.
- No CONTROL runs: the baseline is the S2 run of 14 December (the same
  K-UI, the same reader as CONTROL, the same settings).
- Not run: the US discs of Dave Mirra and Suzuki (the same code), Star
  Wars Demolition (refused as Vigilante 8 is), every other CD music game.

**Expected** [estimate], against the S2 run (seconds, from the video):

| Run | CCR | C41 − C40 | M1 to BL |
|---|---|---|---|
| B1 Dave Mirra | `00000000` | 18 → about 2 (1 to 3 on video) | 28 → about 11 to 13 |
| B2 F1 RC | `00000000` | 5 → under 1 (0 to 2) | 12.5 → about 8 to 9 |
| B3 Vigilante 8 | `00000121` | under 1, unchanged | 13 → 13 |
| B4 Suzuki | `00000000` | never timed (estimate 4 to 8) → under 1 (0 to 2) | not timed before |

M1 − M0 is K-UI's phase, unchanged. All four games start and play.

The reading table is the archive's README:
- B1, B2, B4 at `00000000` with C41 − C40 about 1 to 3 s (B2, B4 0 to
  2), B3 at `00000121` and as before, all play: S5 works.
- B1 at `00000000` but still about 18 s: the scope did not engage; check
  the report's BUILD line (`84b6a23bde6c` means the old reader ran),
  otherwise trace.
- B1 at another CCR (for example `00000105`) and about 18 s: the
  diagnosis's premise is wrong; stop and read the value.
- B1 at `00000000` and 4 to 12 s: a partial saving; record and ask
  before more runs.
- No COLD 41 and a page naming its check, or a page, fault or hang
  after COLD 41: run the same disc on CONTROL.
- B3 at another CCR or starting differently: stop; run it on CONTROL.
- M1 − M0 differs from 14 December: not S5.

## Not established

- Any console behaviour. **Every time is an estimate**; Suzuki's wait on
  COLD 40 was never timed.
- The console's CCR at the heap call is inferred from the diagnosis for
  Dave Mirra, F1 Racing Championship and Vigilante 8, and assumed for
  Suzuki; the run's CCR line reads it. The CCR at this call of the other
  programs that take the late route bind is not established; the scope
  refuses any value but 0.
- That nothing (DMA, another bus master) writes the searched image while
  the caches are on: the scope purges the whole RAM before the restore,
  as the accepted scopes do, but a stale-line effect is
  modelled, not measured.
- The linked searches were not executed on the originals; their answers
  are carried by identical code (check 4) and the host stage check
  (check 6).
- Check 5 compiles K-UI's sources at `5e555cf7` and `24e67e82` in the
  route harness; the K-UI binary itself does not run on the host. The
  delivered K-UI bytes are checked as exact copies of S2's.
- Check 2: 25 header-less preprocessing units were not compared (none
  includes a changed file).
- `make test-shared-game-launch` was not run as a whole, and the base's
  other known failures were not rerun: the step named the spec's checks
  only. The fresh-discovery scope test stops at its source pin of
  `vmu_native_heap.c` at the base and with S5 alike; its model part
  passes in both.
- The independent read.

## Deviations from the spec

- The K-UI of the run is S2's accepted `5e555cf70a86`, not the spec's
  `24e67e824a4c` (the coordinator's brief); check 5 ran with both.
- The archive carries S2's K-UI as exact copies (`KUI/boot.kui`,
  `KUI/runtime.kui`), because the owner's card had moved to round 2b's
  K-UI; the spec delivered the reader only.
- Suzuki Alstare (PAL) added as B4, a target, with an estimated
  prediction. Vigilante 8 (PAL) is the only control; one launch per game;
  no CONTROL runs (the S2 run is the baseline).
- The archive name follows the brief, `KUI-CD-Music-s5bind-…`.
- Check 7 used a copy of the spec's `readers.sh` rooted at the worktree;
  its Windows CE step was rerun after a `set -u` fault in the script
  (the result is recorded with the rerun).
- The unchanged standalone SDK scope test ran on a standalone stage built
  at commit 2 with a check label (no standalone reader is delivered).

## Console result and acceptance (15 December 2026)

One launch per game on reader `713ffc33dbcf` with K-UI `5e555cf70a86`.
COLD 40: Dave Mirra PAL about 18 s to about 2 s (its game 16 s sooner),
F1 Racing Championship PAL about 5 s to about 1 s, Suzuki Alstare PAL about
1 s; the control Vigilante 8 PAL read `00000121` and timed as before.
[Console evidence](evidence/cdda-s5-cached-route-bind/console-2026-12-14/README.md).
The owner: "Accept S5 and spec". **Accepted 15 December.**
