<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: F-1 later kinds round 1, the zero tail with the top stack (delivery)

Built and packaged 14 December 2026 (CST; packaged 03:28 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the source commits is run separately and is not recorded here yet.

- Spec: [cdda-f1-later-round-1-spec.md](cdda-f1-later-round-1-spec.md).
- Step 0, F-1's review on the model's memory: [evidence](evidence/cdda-f1-later-round-1-step0/README.md).
  The stop rule did not fire: every check passes for all four programs
  (the budget plan, the route at the call over the prefix, F-1's 11
  lease checks through the game's own allocator, the five live
  comparisons).
- Build checks: [evidence/cdda-f1-later-round-1](evidence/cdda-f1-later-round-1/README.md).
- The round it follows: [cdda-early-sdk-pd107-round-4-delivery.md](cdda-early-sdk-pd107-round-4-delivery.md).

## What changed

One behaviour change, in two source commits that act only together,
then a move with no behaviour change.

- `7c70ba7b` the reader: under `TOY_ZERO_TAIL` (switch
  `KUI_NATIVE_ZERO_TAIL`, bit 26, word `0xFC0003FF`): the zero-tail
  check (3.3); the stage selects a checked zero tail's prefix and
  replays the record over it (3.6), shown as "VERIFIED ZERO TAIL"; for
  that launch only, the top window takes a pool that ends at least
  0x100 bytes below the game's stack (3.7). With the switch off the
  recipe rebuilds byte-identical.
- `1465c372` K-UI: four reviewed zero-tail rows (by file size and the
  prefix's SHA-256) and the family-5 start-up row; with a reader that
  publishes bit 26, CD music On, Background loading New and Virtual VMU
  Off, K-UI takes the prefix as the program, logs "Native reader:
  reviewed zero tail; executable N of M bytes" and does not store the
  record (3.4, 3.5). `KUI_NATIVE_ZERO_TAIL_ALLOWED` is set on
  `games_retail.o` only. Otherwise today's answer.
- `44a50bad` the reader-inputs record.
- `005d600b` the zero-tail check moved, unchanged, above `arena_tail()`
  so the witness's program-extent pin reads as at the base (approved
  after the first pass stopped at check 8). No behaviour change.
- `e3690f64` the reader-inputs record after the move.

New files [count]:
- CD music reader: build `005d600b1889`, 369,500 bytes, SHA-256
  `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8`,
  payload 369,436 bytes, CRC32 `C5D54454`; word `0xFC0003FF`, lease
  0x47000. pd 1.07 round 3's recipe with `TOY_ZERO_TAIL=1`
  (`build.sh new`), in a clean worktree at `e3690f64`.
- K-UI: build `e3690f642191`, 3,896,756 bytes, SHA-256
  `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf`,
  payload 3,896,692 bytes, CRC32 `01F791B1`; docs/gui-lines.md's recipe
  in a clean worktree at `e3690f64`. The CART title route is kept.

Room [count]: stage +916 bytes (end `8CED6388` → `8CED6728`), under
1 KiB; worker and low hook unchanged; K-UI `runtime.kui` +444 bytes,
code +1,660 bytes, 3,104 bytes still free below `8C21E000`. Under the
stop rule (3.11).

## Checks

Step 0 and the spec's checks 1 to 9, with `runtime_package verify`,
`--verify-gui`, `check_gui_lines.py` and the ZIP's extract-and-verify.
All pass; details and outputs in the build record. In short:
- 1: the base K-UI and reader rebuild to their recorded bytes.
- 2: switch off, the reader rebuilds `36dda6dc085a`'s bytes at each of
  the five commits; the two files preprocess equal to `fb41effd`'s.
- 3: the host cases, and `run_native_exit_rules.sh` in all nine states
  (the new `zerotail` state included); the four originals pass the
  zero-tail check at their prefixes.
- 4: exactly 1399, 1400, 1232 and 1233 go from UNSUPPORTED to READY,
  `replayed_prefix` equal to the prefix, not stored, the new line first;
  each record equals the prototype's; READY 182 → 186; every other row
  equal apart from the module word; with the accepted word or the
  withdraw value 0, no row changes; the CART title route's admission on
  `be05b52800ec`'s bytes, 140 cases.
- 5: every other reader keeps its bytes, the CART lease reader included.
- 6: the stage takes the four over their prefixes with the reserve; the
  other 182 records give the base stage's answers.
- 7: VGA: the handoff, the catalog and the packaged boot stage.
- 8: the witness pins as at the base. The relay pin is **False at the
  base, still False**: spec 3.6 places the new selection inside its
  span by design; the pin and the test are unchanged.
- 9: room, above.

## Delivered

- `KUI-CD-Music-f1tail1-14DEC2026-0328-CST-e3690f642191-005d600b1889.zip`,
  11,923,395 bytes, SHA-256
  `a470b24aacfd09b1295d79be28a9ab85cda5a033e885ee60f53918968d809599`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `e3690f642191` | 3,896,756 | `7b9b1310…79598edf`[^h] | `01F791B1` |
| `KUI/runtime.kui` | changed, identical | `e3690f642191` | 3,896,756 | as above | `01F791B1` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `005d600b1889` | 369,500 | `d48d8fda…28519d79a8` | `C5D54454` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `1F0D1BA7ACF8BD1B8E82D43C84A66033` | | 154,112 | `14486afc…fc43f517` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, the accepted K-UI | `fb41effd8238` | 3,896,312 | `c7da5740…2b792af717` | `6E9593C4` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, the accepted reader | `36dda6dc085a` | 368,584 | `9aab6ad6…6b6115d1` | `E09EB6B7` |

[^h]: Full: `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf`.

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `e3690f642191`. The README's first
  step: confirm the Diagnostics page's first line names `e3690f642191`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `boot.kui` = `runtime.kui`; `runtime_package
  verify` on the four modules
  (`evidence/cdda-f1-later-round-1/outputs/package-verify.txt`).
- Packager: `evidence/cdda-f1-later-round-1/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`. The owner has both games, so all four
pressings are run; a pressing not at hand is not run, and the record
says so.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | Refused | "VERIFIED ZERO TAIL"; starts, the pad works; music for a few minutes, into a match if it can |
| 2 | Vigilante 8: Second Offense (US, T13002N) | `4553A3B1` | Refused | The same |
| 3 | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | Refused | The same, into a battle. The first family-5 row |
| 4 | Star Wars Demolition (US, T23003N) | `9252350F` | Refused | The same |
| C1 | Sega Extreme Sports (E) | | Plays | As before |
| C2 | POD SpeedZone (US) | | Plays | As before |

- **Why C1:** the installer's stack condition is the changed statement.
  Its new term is reached only on a zero-tail launch, but it runs on
  every launch. Sega Extreme Sports takes today's top-window arm of it
  (stack `8CFFFFE8`, pool end `8CFC0000`) on syMalloc 2.01 with driver
  1, as Star Wars Demolition does. If Star Wars stops while C1 plays,
  the stop is in the zero-tail arm or in that game. Its one stop on 11
  December is shelved; if it comes back, record the page and what was
  done just before, and launch it once more.
- **Why C2:** the reader is a new build, and the relay's new step runs
  on every launch. POD SpeedZone is an ordinary CD music game (heap
  family 1, pool to `8D000000`): it must play as before.
- Not run: Unreal Tournament, the F-1 rows' games, the pd 1.07 games,
  CART and Super Speed Racing. Check 4 shows their routes and records
  unchanged; check 6 shows the new stage's answers unchanged for every
  other record; CART and Super Speed Racing keep their reader's bytes
  (check 5).
- The reading table is the spec's section 7 and the archive's README.

## Not established

- Any console behaviour. The spec's section 10 stands.
- The independent read (run separately).
- The other known base failures (`test_native_stage_discovery_scope.py`,
  `toy-wire-linked-check`, `route-rebind`, `make test-toy-test-switches`)
  were not re-run at each commit; `tests/test_native_top_stack.py
  --build` was not run.
- The stage-end tests and the route re-bind linked test at the new stage
  end `8CED6728`: not run; the spec's checks do not name them.
- Repeat-launch time for the four unstored records (K-UI to the
  bootstrap): not measured.

## Independent read, 14 December 2026

One independent read of the three source commits (`7c70ba7b`, `1465c372`, `005d600b`), in a separate session at high effort, read-only. **No high or medium defect.** The code does what the spec says, and only that. `005d600b` is a pure move. Low notes, not fixed in this round:

1. `src/core/vmu_native_heap.c:1377`: the comment names "kui_vmu_native_program_extent's zero-tail check"; the check is `kui_vmu_native_program_zero_tail()`.
2. `src/core/vmu_native_heap.c:1384`: the prefix SHA-256 hashes 3.4 to 3.7 MB on every launch of the four, since the records are not stored. Time only; K-UI-to-bootstrap time is unmeasured (spec 10).
3. `src/apps/games_native_cache.inc:869`: the `!tail_row` store guard is only in the `NATIVE_REPEAT_EARLY_SDK` branch, not the `#else` at :873. The production K-UI builds with EARLY_SDK, so it is not affected.

Spec 3.8 ("under seeds" read as "every seed that reaches the call"): the reader agrees, and notes it is weaker than F-1's 6 of 6. The reader ran the zero-tail program test, the start-row test and `test_native_top_stack.py` (pass); `run_native_exit_rules.sh` could not run there (no FatFs in that checkout), so it relied on the build's check 3.

## Console result and acceptance, 14 December 2026

Evidence: [console-2026-12-14](evidence/cdda-f1-later-round-1/console-2026-12-14/README.md). Every slot names the reader `005d600b1889`.

- **Star Wars Demolition, PAL and US: play with CD music** (72.2 s, 12 run dry; 93.5 s, 9 run dry). **Accepted as heard, 14 December** (the owner: "Yes to both questions, no need to wait for Fable").
- **Vigilante 8: Second Offense, PAL and US: stop** on the reader's page: fault code 5, at `8C0305F8`, value `AC0305FC`, expected `FFFFFFFF`, result `FFFFFFFD`; heap restarts 0; frame all zero; no report saved. Not accepted. A diagnosis (docs only) was started on the owner's go-ahead.
- Controls: POD SpeedZone (US) played (43.9 s, 0 dry). Sega Extreme Sports (E) stopped once on the shelved 0x100 page with the same values as 11 December (GAME PR `8C16032A`), then played (108.9 s, 1 dry): its second occurrence, on a different reader; not caused by this round's change.
