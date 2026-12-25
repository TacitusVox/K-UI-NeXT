<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: F-1 later kinds round 2, the second heap call (delivery)

Built and packaged 14 December 2026 (CST; packaged 10:36 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the source commits is run separately and is not recorded here yet.

- Spec: [cdda-f1-later-round-2-spec.md](cdda-f1-later-round-2-spec.md).
- Step 0, F-1's review on the model's memory, with the first-submission
  controller-lock check: [evidence](evidence/cdda-f1-later-round-2-step0/README.md).
  Every check passes for all three programs; no refusal; the lock check
  answers STATE (-4) for all three, never POINTER (the lock word and the
  manager cell match the record).
- Build checks: [evidence/cdda-f1-later-round-2](evidence/cdda-f1-later-round-2/README.md).
- The round it follows: [cdda-f1-later-round-1-delivery.md](cdda-f1-later-round-1-delivery.md).

## What changed

One behaviour change, in two source commits that act only together.

- `88a2f516` K-UI: three call rows (Rippin' Riders US, Snow Surfers PAL,
  Spec Ops II PAL) for the second literal slot of their TAIL32 heap
  initializer, and `kui_vmu_native_heap_restart_call_image()`. With a
  reader that publishes bit 24 (`KUI_NATIVE_HEAP_RESTART_CALL_BIT`),
  CD music On, Background loading New and Virtual VMU Off, the launch
  check admits the three and logs "Native reader: second heap call";
  otherwise it refuses them with "Native reader: the game starts its
  heap again through a second call; this reader does not follow it".
  `KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED` is 1 on `games_retail.o` only.
  Every other program gets today's answer.
- `76ed0379` the reader: under `TOY_HEAP_CALL` (word `0xFD0003FF`):
  where the routine-row lookup finds nothing, the stage checks the
  listed second call (`native_call_ok()`, page 9 detail 0x5C) and
  points the second slot at UT's restart handler. With the switch off
  the recipe rebuilds byte-identical.
- `31305dc9` the reader-inputs record.

New files [count]:
- CD music reader: build `76ed0379abc9`, 369,944 bytes, SHA-256
  `931b27538297998d769f945ad4f717a0d1b2157cbdb8651555de729e8f1d8b8d`,
  payload 369,880 bytes, CRC32 `AFCF90E8`; word `0xFD0003FF`, lease
  0x47000. Round 1's recipe with `TOY_HEAP_CALL=1` (`build.sh new`).
- K-UI: build `31305dc93085`, 3,897,052 bytes, SHA-256
  `6949c3a186520843b8bcb189690fc00de294a3b837dc07d9b04f972b1f4adad4`,
  payload 3,896,988 bytes, CRC32 `56A15702`; docs/gui-lines.md's recipe
  in a clean worktree at `31305dc9`. The CART title route is kept.

Room [count]: stage +444 bytes (end `8CED6728` → `8CED68E8`), under
1 KiB; worker, aux, resident-sci and low hook unchanged; K-UI
`runtime.kui` +296 bytes, code +1,064 bytes, 2,336 bytes still free
below `8C21E000`. Under the stop rule.

## Checks

Step 0 and the spec's checks 1 to 9, with `runtime_package verify`,
`--verify-gui`, `check_gui_lines.py` and the ZIP's extract-and-verify.
All pass; details and outputs in the build record. In short:
- 1: the base K-UI and reader rebuild to their delivered bytes.
- 2: switch off, the reader rebuilds `005d600b1889`'s bytes at commits
  1 and 2; `vmu_native_heap.c` and `games_retail.c` preprocess equal to
  `e3690f64`'s, 4 of 4.
- 3: the host cases, and `run_native_exit_rules.sh` in all ten states
  (the new `call` state included) at commit 1 and at the head; the
  heap call, start and routine tests pass with the delivered build.
- 4: with the new reader, exactly 1017, 1173 and 1216 go from
  UNSUPPORTED to READY with the two lines and records `fc81c21a…`,
  `77f05a19…`, `81a0cdf2…`; READY 186 → 189; with round 1's word or
  withdrawn, the three stay refused with the new line; every result
  equals the spec's prototype rows; the base K-UI with the new reader
  changes no row; the CART title route's admission, 140 cases.
- 5: every other reader keeps its bytes, the CART lease reader included.
- 6: no pool at or above `8CE00000`; the stage replays and places the
  three on the new module.
- 7: VGA: the handoff, the catalog and the packaged boot stage;
  `make test-game-vga`.
- 8: the witness pins read as at the base (the layout step and the
  relay False at both; the witness's known failing statement at both).
- 9: room, above.

Departures (the build record has them in full): the call switch also
guards the inline allow function, so `games_retail.c` preprocesses as
before; the runner's `call` state is in commit 1; commit 1 was amended
once to let the cache test's seam answer from production for originals.

## Delivered

- `KUI-CD-Music-f1call2-14DEC2026-1036-CST-31305dc93085-76ed0379abc9.zip`,
  11,929,062 bytes, SHA-256
  `78bdbef19fba096ad99558fb52bd0205df2f007c43601fd4e605ba0a8043cfb7`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `31305dc93085` | 3,897,052 | `6949c3a1…1f4adad4` | `56A15702` |
| `KUI/runtime.kui` | changed, identical | `31305dc93085` | 3,897,052 | as above | `56A15702` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `76ed0379abc9` | 369,944 | `931b2753…8d1f8b8d`[^r] | `AFCF90E8` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `4489218C0229692FDB9C5CD55C4D034D` | | 154,112 | `62f9f59b…3433e4cb` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, round 1's K-UI | `e3690f642191` | 3,896,756 | `7b9b1310…79598edf` | `01F791B1` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, round 1's reader | `005d600b1889` | 369,500 | `d48d8fda…28519d79a8` | `C5D54454` |

[^r]: Full: `931b27538297998d769f945ad4f717a0d1b2157cbdb8651555de729e8f1d8b8d`.

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `31305dc93085`. The README's first
  step: confirm the Diagnostics page's first line names `31305dc93085`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `boot.kui` = `runtime.kui`; `runtime_package
  verify` on the four modules
  (`evidence/cdda-f1-later-round-2/outputs/package-verify.txt`).
- Packager: `evidence/cdda-f1-later-round-2/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`. Whether the owner has the three discs is not
known; a disc not at hand is not run, and the record says so.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Rippin' Riders (US, MK-51010) | `21E782DA` | K-UI refused it | Past its boot (its second start comes there) to the title; the pad works; music in a run for a few minutes |
| 2 | Snow Surfers (PAL, MK-5101050) | `D3654606` | Refused | The same |
| 3 | Spec Ops II: Omega Squad (PAL, T45004D 50) | `FAE050B6` | Refused | The intro (its second start comes there), the menu, a mission, and a second if it can; music where it plays, after raising Music Volume |
| C1 | Spec Ops: Omega Squad (US, T41704N) | `EF3E33EA` | Played into missions, 8 December | As before: a mission and a second; no page |
| C2 | POD SpeedZone (US) | `E41C2053` | Played, 14 December | As before |

- **Why C1:** the stage's restart bind changed. Its new lookup runs only
  after the routine-row lookup finds nothing; Spec Ops (US) has a
  routine row and starts its heap again at its intro and missions
  through the same handler, now on the new stage. It must play as
  before. If Spec Ops II stops where C1 plays, the stop is in the call
  row's path or in that game.
- **Why C2:** the reader is a new build (the stage grew 444 bytes), and
  every CD music launch runs the bind's new search. POD SpeedZone is an
  ordinary CD music game with no restart row: it must play as before.
- Not run: the other CD music games, CART and Super Speed Racing. Check
  4 shows their routes and records unchanged; check 5 the other
  modules' bytes. The worker and the auxiliary are round 1's bytes.
- The reading table is the spec's section 7 and the archive's README.

## Not established

- Any console behaviour, and whether the three games' music plays
  (their sound code was not read).
- The independent read (run separately).
- `test_native_heap_restart.py`'s ten UT tests: the UT US original is
  not in the corpus here, and the V201 control build was not supplied.
- The other known base failures (`test_native_stage_discovery_scope.py`,
  `toy-wire-linked-check`, `route-rebind`, `make test-toy-test-switches`)
  were not re-run, as in round 1.
- The stage-end tests and the route re-bind linked test at the new stage
  end `8CED68E8`: not run; the spec's checks do not name them.

## Independent read, 14 December 2026

One independent read of the two source commits (`88a2f516`, `76ed0379`), in a separate session at high effort, read-only. **No high or medium defect.** The code does what the spec says and nothing more. Low notes, not fixed in this round:

1. `src/loader/retail_entry.S:237` publishes bit 24 whenever `KUI_NATIVE_HEAP_RESTART_CALL` is set with PD107, RAM_END and ZERO_TAIL, while the stage's call lookup (`native_heap_restart_stage.inc:171`) is compiled only under ROUTINE and START. Only the Makefile's `$(error)` (`Makefile.vmu-native-toy-suite:1258`) ties them; the delivered recipe cannot hit it. An `#error` in the stage would close it for builds outside the recipe.
2. Test gap: spec section 4's authored-image pass and refusal cases were written on edited copies of Rippin' Riders (`tests/test_native_heap_call.py:210-279`), which skip without the originals; without the games nothing exercises the call-row branch of `reviewed_slot()` (`vmu_native_heap.c:1215`). The evidence README's departures list does not mention it.
3. Wording: this record and the README say "after the routine-row lookup"; the code also requires that no start row matched, as the spec says.

The reader's `run_native_exit_rules.sh` 'call' state passed there with the FatFs path adjusted (that checkout's layout, not this round's).

## Console result and acceptance, 14 December 2026

Evidence: [console-2026-12-14](evidence/cdda-f1-later-round-2/console-2026-12-14/README.md). Every slot names the reader `76ed0379abc9`. Rippin' Riders (US) 80.5 s, Snow Surfers (PAL) 18.2 s (the owner: it worked), Spec Ops II (PAL) 214.8 s, all with no ring dry and past the second heap start; Spec Ops II's music quiet by the game's own level (mixers 6 of 15). Controls Spec Ops (US) and POD SpeedZone (US) played. **Accepted, 14 December** (the owner: "Snow Surfers worked and I accept Round 2's results").
