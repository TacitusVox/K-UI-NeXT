<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1 later kinds round 2, the second heap call (the build)

The build checks of
[cdda-f1-later-round-2-spec.md](../../cdda-f1-later-round-2-spec.md),
14 December 2026 (CST). Delivery record:
[cdda-f1-later-round-2-delivery.md](../../cdda-f1-later-round-2-delivery.md).
Step 0 (F-1's review on the model's memory, with the controller-lock
check): [../cdda-f1-later-round-2-step0/](../cdda-f1-later-round-2-step0/README.md).
Nothing here was run on a console.

No game bytes are kept here. The owner's programs were read in place
(the 20 November bundle) or as scratch copies made with `python3 -I`,
deleted at the end. The outputs hold ids, results, record digests, log
lines and module hashes only. Scratch paths in the logs read
`<scratch>`.

## The base and the conditions (spec section 1)

- The remote Main head `2a1679b4` is contained in the branch.
- `tools/check_gui_lines.py`: PASS at the base and at the K-UI's commit
  (`outputs/gui/check-gui-lines.log`).
- The base rebuilt: round 1's pair, K-UI `e3690f642191` (`7b9b1310…`)
  and reader `005d600b1889` (`d48d8fda…`), both byte-identical to the
  delivered files (`outputs/check1-builds.txt`; its first reader line,
  rc 127, is a mistyped script path, rerun at once).
- Step 0: all pass; no refusal; the lock check answers STATE for all
  three, never POINTER.

## The commits

| Commit | What | Kind |
|---|---|---|
| `88a2f516` | K-UI's side (spec 3.4, 3.5): three call rows for the second slot (data 0), `kui_vmu_native_heap_restart_call_image()`, bit 24, the withdraw value `KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED` (1 on `games_retail.o` only), the launch check after `admit:` with its two log lines; host tests, and the runner's `call` state | source |
| `76ed0379` | the reader's side (3.3, 3.6, 3.7): `native_call_ok()` (page 9, detail 0x5C) after the routine-row lookup, the second slot pointed at UT's handler, entry word `0xFD0003FF`, the recipe flag `TOY_HEAP_CALL` (needs `TOY_HEAP_START` and `TOY_ZERO_TAIL`); host tests | source |
| `31305dc9` | the reader-inputs record (`config/distribution.json`, `58ca8291…`) | record |

Commits 1 and 2 are the round's one behaviour change and act only
together: K-UI refuses the three unless the reader publishes bit 24,
and the reader's new path runs only for a record K-UI gives. The reader
takes its label from its last source commit, so the delivered reader is
`76ed0379abc9`, built at `76ed0379` and rebuilt to the same bytes at
`31305dc9` (`outputs/gui/reader-build.log`).

### Departures from the prototype and the spec

- **The inline `kui_native_heap_restart_call_allowed()`** is under
  `#if KUI_NATIVE_HEAP_RESTART_CALL` (the prototype has it unguarded),
  so that `games_retail.c` preprocesses equal to the base's when the
  switch is off (check 2).
- **The runner's `call` state** is in commit 1, not commit 2, because
  commit 1's cache cases need it.
- **Commit 1 was amended once.** The first version's cache-test seam
  answered no for every original, so the launch check never ran in the
  426 harness and check 4 showed the three READY even with round 1's
  word. The seam now delegates to production for originals. Commit 2
  was re-applied on the amended commit, and checks 2 to 4 were redone.
- **The witness test's known failing statement** moved from line 218
  (base) to 237 (head) because the new statements are placed before it;
  those statements pass.

## Modules

- **K-UI** `31305dc93085`: 3,897,052 bytes, SHA-256
  `6949c3a186520843b8bcb189690fc00de294a3b837dc07d9b04f972b1f4adad4`,
  payload 3,896,988 bytes, CRC32 `56A15702`. docs/gui-lines.md's recipe
  in a clean worktree at `31305dc9` (`gui.sh`).
  `kui-runtime-31305dc93085.kui` and `kui-boot-31305dc93085.kui` here,
  identical.
- **The CD music reader** `76ed0379abc9`: 369,944 bytes, SHA-256
  `931b27538297998d769f945ad4f717a0d1b2157cbdb8651555de729e8f1d8b8d`,
  payload 369,880 bytes, CRC32 `AFCF90E8`; word `0xFD0003FF` (bit 24
  beside round 1's `0xFC0003FF`), lease 0x47000. `build.sh new`: round
  1's recipe with `TOY_HEAP_CALL=1`.
  `retail-native-cdda-76ed0379abc9.kui` here.
- The CART lease reader `be05b52800ec` (`7806f089…`) is retained on the
  card; rebuilt at `31305dc9` it equals its packaged bytes (check 5).

## Checks (spec section 5), all pass

| # | Kind | Result | Output |
|---|---|---|---|
| 0 | original-backed host model | **PASS** for all three, with the lock check (STATE, not POINTER) | step 0's folder |
| 1 | linked | **PASS.** The base pair rebuilt byte-identical | `outputs/check1-builds.txt` |
| 2 | linked (the deciding check) | **PASS** at commits 1 and 2. The reader without `TOY_HEAP_CALL`, label `005d600b1889`, is byte-identical to `d48d8fda…`. `vmu_native_heap.c` (reader stage and native, K-UI) and `games_retail.c`, preprocessed without the switch by the build's own compile lines, equal `e3690f64`'s, 4 of 4 | `check2.sh`; `outputs/check2-commit1.txt`, `check2-commit2.txt` |
| 3 | authored models; original-backed | **PASS.** `tests/run_native_exit_rules.sh` in all ten states, the new `call` state included (exit 0), at commit 1 and at the head; the cache test's call-row cases ("PASS the call rows in the launch check"). With the delivered build: `test_native_heap_call.py` 5 OK (the rows, the proof on the three originals and on edited copies, the stage, the calls, another return → 0x31), `test_native_heap_start.py` 4 OK, `test_native_heap_routine.py` 10 OK, `test_native_heap_restart.py` 12 run, 10 skipped (below) | `outputs/check3-*.txt` |
| 4 | original-backed, production code | **PASS.** The 426 against the spec's base rows. Commit 1 with round 1's word: the three stay UNSUPPORTED with the new refusal line, 3 changed, equal byte for byte to the spec's `route426-proto-fc.jsonl`; withdrawn with bit 24: the same, equal to `route426-proto-withdrawn-fd.jsonl`. The head with the new reader: exactly 1017, 1173 and 1216 go to READY with "reviewed second heap start" then "second heap call", records `fc81c21a…`, `77f05a19…`, `81a0cdf2…`, READY 186 → 189, equal to `route426-proto-fd.jsonl`. The base K-UI with the new reader: 0 changed. The CART title route's production admission on `be05b52800ec`'s bytes: 140 cases | `outputs/check4-compare.txt`, `outputs/check4-route-*.jsonl`, `outputs/gui/route-packaged.log` |
| 5 | linked | **PASS.** `e3690f64` → `31305dc9`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt equals its packaged bytes | `check5.sh`; `outputs/check5-readers.txt` |
| 6 | original-backed | **PASS.** READY 189; the highest pool begins at `8CCDE420`, none at or above `8CE00000`. The stage on the new module (end `8CED68E8`): the three replay, place, and pass the stack and coherence checks; equal to the spec's `stage-r2.txt` | `outputs/check6-stage.txt` |
| 7 | linked | **PASS.** The reader's VGA handoff, catalog and packaged boot stage; `make test-game-vga` | `outputs/check7-vga-module.txt`, `outputs/gui/game-vga.log` |
| 8 | linked | **PASS (as at the base).** The pins read the same at the base and the head: Maple discovery, extent and stage check hold; the layout step and the relay read False at both, as at the base. The witness test fails at its known statement at both | `outputs/check8-pins.txt`, `outputs/check8-witness.txt` |
| 9 | linked | **PASS.** The stage grew 444 bytes (under 1 KiB), end `8CED68E8`, 169,752 bytes below `8CF00000`; the worker, aux, aux relocations, resident-sci and resident-legacy equal with labels replaced; the low hook identical. K-UI's file grew 296 bytes, its code 1,064 bytes (under 1.5 KiB); its first segment has 0x920 (2,336) bytes left below `8C21E000` | `room.sh`; `outputs/check9-room.txt` |

The K-UI's linked steps (`gui.sh`): every step `ok`, rc 0
(`outputs/gui/gui.txt`): the build, package and verify, the reader and
CART verify, the receipt, the switch reach, the title strings, the new
log line, the stage output, `--verify-gui`, the synthetic and packaged
routes, `test-game-vga`, and the reader rebuilt at the K-UI's commit
equal to the delivered reader.

## Not measured

- `test_native_heap_restart.py`'s ten UT tests: the UT US original
  (`KUI_UT_US_STARTUP`) is not in the owner's corpus here, and the V201
  control build was not supplied. The rows and V201 hook tests ran.
- The base's known failures were not rerun, as in round 1:
  `test_native_stage_discovery_scope.py` (needs `--elf`),
  `toy-wire-linked-check`, `route-rebind`, `make test-toy-test-switches`.
- No console run. Whether the three games' music plays is open: their
  sound code was not read.

## Files

`build.sh` (the reader recipe), `check2.sh`, `check5.sh`, `gui.sh`,
`room.sh`, `package.py`, `README.template.txt`; the modules above;
`package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt`
(the archive's text files); `outputs/`.
