<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: F-1 later kinds round 1b, Vigilante 8 as driver family 3 (delivery)

Built and packaged 14 December 2026 (CST; packaged 12:45 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the source commits is run separately and is not recorded here yet.

- Spec: [cdda-f1-later-round-1b-spec.md](cdda-f1-later-round-1b-spec.md)
  (option C), approved by the owner as written, on round 2's pair.
- Step 0 on the build's tree, with the standing first-submission check:
  [evidence](evidence/cdda-f1-later-round-1b-step0/README.md). Every
  check passes; no refusal; the lock check answers STATE (-4) for 1399,
  1400 and the controls 681 and 1232, never POINTER or CONFLICT.
- Build checks: [evidence/cdda-f1-later-round-1b](evidence/cdda-f1-later-round-1b/README.md).
- The round it follows: [cdda-f1-later-round-2-delivery.md](cdda-f1-later-round-2-delivery.md)
  (accepted 14 December).

## What changed

One behaviour change, in two source commits that act only together.

- `b08fa3dc` the shared code and the reader, under
  `KUI_NATIVE_EARLY_P2_FORM2` (recipe flag `TOY_EARLY_P2_FORM2`):
  `startup_p2()` also knows Vigilante 8: Second Offense's start-up head
  (53 fixed words, its loads from one table, no entry into its 0x96
  bytes); `kui_vmu_native_early_p2_form2_call()` proves its heap call in
  closed form; the record schema, the cache's start rows and the replay
  take that shape (load 2 bytes before the call). Bit 23
  (`KUI_NATIVE_EARLY_P2_FORM2_BIT`); the reader's word `0xFD8003FF`.
  With the switch off the reader rebuilds `76ed0379abc9`'s bytes.
- `ccc4bb8a` K-UI's side: the switches on `vmu_native_discovery.o`,
  `vmu_native_resolution_cache.o` and `games_retail.o`; the withdraw
  value `KUI_NATIVE_EARLY_P2_FORM2_ALLOWED` (1 on `games_retail.o`
  only); the admission (bit 23, the combined reader, the withdraw value;
  fresh and stored), otherwise READER_TOO_OLD; the log line "Native
  reader: controller start-up, second form".
- `7a8cebfa` the reader-inputs record; `8eec1e9b` the merge of the
  regular-games line (round 2's acceptance `0d93e51c` and AGENTS.md
  `07cb20b0`; no source change), which `check_gui_lines.py` asked for.

With CD music On, Background loading New and Virtual VMU Off, K-UI gives
1399 and 1400 a family 3 record (`c8e5c30a…`, `2010d005…`) in place of
round 1's family 2 record. 1398 (Second Battle, J) stays refused.
Every other program's route and record are unchanged.

New files [count]:
- CD music reader: build `ccc4bb8af0f3`, 371,516 bytes, SHA-256
  `815e1f0dd32e8cf3cf03a38c2682c1455c7bc9f2cdb19f4ad927011768ac5267`,
  payload 371,452 bytes, CRC32 `2FDD2C84`; word `0xFD8003FF`, lease
  0x47000. Round 2's recipe with `TOY_EARLY_P2_FORM2=1` (`build.sh new`).
- K-UI: build `8eec1e9b3db7`, 3,897,416 bytes, SHA-256
  `52ca41c5724d2ac09ba7fe2143361cd1b00cccafab85b3183350460c1c79038d`,
  payload 3,897,352 bytes, CRC32 `D04F8233`; docs/gui-lines.md's recipe
  in a clean worktree at `8eec1e9b`. The CART title route is kept.

Room [count], within the stop rule but over the 1.5 KiB target:
- stage +1,572 bytes (end `8CED68E8` → `8CED6F08`); worker, aux,
  resident-sci and low hook unchanged;
- K-UI `runtime.kui` +364 bytes, code +2,540 bytes (the stop is 2.5 KiB);
  the first segment grew 2,176 bytes and has **160 bytes** left below
  `8C21E000` (2,336 before). Round 3's K-UI part (about 1 KB) does not
  fit beside this round without room found elsewhere (the spec's 3.13
  owner decision).

## Checks

Step 0 and the spec's checks 1 to 12, with `runtime_package verify`,
`--verify-gui`, `check_gui_lines.py` and the ZIP's extract-and-verify.
Details and outputs in the build record. In short:
- 1: the base pair rebuilds to its delivered bytes.
- 2: switch off, the reader rebuilds `76ed0379abc9`'s bytes at commits 1
  and 2; the two shared sources and `games_retail.c` preprocess equal to
  `31305dc9`'s, 5 of 5.
- 3: `run_native_exit_rules.sh` in all eleven states (the new `form2`
  state included) with the five originals, at commits 1 and 2; the new
  form's authored and original-backed cases; `make
  test-shared-game-launch` passes but for the witness test's known
  statement (as at the base).
- 4: with the actual reader files over the 426: exactly 1399 and 1400
  change, family 2 → 3 with the new line; READY 191 = 191; the base
  K-UI with the new reader changes no row; the new K-UI with round 2's
  reader refuses the two (READER_TOO_OLD, standalone candidate). The
  production admission of the packaged reader on the CD music route and
  of `be05b52800ec` on the CART title route.
- 5: the other readers publish no word; with it the three programs keep
  their outcome under both K-UIs.
- 6: the census: exactly 1398, 1399 and 1400 differ (step 0).
- 7: every other reader keeps its bytes (the installed CD music reader, the installed and Test 84 duals, the physical root, the 24 Windows CE recipes), and the CART lease reader rebuilt equals its packaged bytes.
- 8: the stage over the 191 records gives the same answers at both stage
  ends; the two replay and pass with the model's stacks.
- 9: VGA: the handoff, the catalog and the packaged boot stage;
  `make test-game-vga`.
- 10: MDK2's deferred start-up test passes with the switch off and on.
- 11: room, above.
- 12: the gateway pin's tests read as at the base.

## Delivered

- `KUI-CD-Music-f1form1b-14DEC2026-1245-CST-8eec1e9b3db7-ccc4bb8af0f3.zip`,
  11,936,820 bytes, SHA-256
  `fedda562b3af22ce04b9f662b652d4c98ba2abf40660b181c04a75ce00716987`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `8eec1e9b3db7` | 3,897,416 | `52ca41c5…1c79038d` | `D04F8233` |
| `KUI/runtime.kui` | changed, identical | `8eec1e9b3db7` | 3,897,416 | as above | `D04F8233` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `ccc4bb8af0f3` | 371,516 | `815e1f0d…68ac5267` | `2FDD2C84` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `1ABF1EB74EA4971879917266F0C5D507` | | 154,112 | `add35b8f…e8389772` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, round 2's K-UI | `31305dc93085` | 3,897,052 | `6949c3a1…1f4adad4` | `56A15702` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, round 2's reader | `76ed0379abc9` | 369,944 | `931b2753…8d1f8b8d` | `AFCF90E8` |

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `8eec1e9b3db7`, with
  `31305dc93085` as previous. The README's first step: confirm the
  Diagnostics page's first line names `8eec1e9b3db7`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `boot.kui` = `runtime.kui`; `runtime_package
  verify` on the four modules
  (`evidence/cdda-f1-later-round-1b/outputs/package-verify.txt`).
- Packager: `evidence/cdda-f1-later-round-1b/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` | Stopped at its first submission: fault code 5 at `8C0305F8`, `AC0305FC`, `FFFFFFFD` (14 December) | "VERIFIED ZERO TAIL"; no page; the title screen and the pad work; a match with music for a few minutes |
| 2 | Vigilante 8: Second Offense (US, T13002N) | `4553A3B1` | The same | The same |
| C1 | MDK2 (PAL, T12501D-50) | `E1852F48` | Ran well with CD music (9 December) | Plays with music, as then; no page |
| C2 | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` | Played with CD music (14 December, round 1) | As then |

- **Why C1:** the round changes the family 3 code MDK2 (PAL) runs in
  K-UI and in the stage; it is the one other family 3 program on this
  route and runs the same gate. If Vigilante 8 fails at the gate while
  C1 plays, the cause is in the second form or in Vigilante 8's cache
  set-up.
- **Why C2:** the reader is a new build, and every CD music launch runs
  its changed discovery and replay. Star Wars Demolition has the same
  kind of start-up as Vigilante 8 and runs the same gate.
- Not run: the other CD music games, CART and Super Speed Racing. Check
  4 shows their routes and records unchanged; check 8 the stage's
  answers; check 7 the other modules' bytes.
- The reading table is the spec's section 7 and the archive's README.

## Not established

- Any console behaviour, and whether Vigilante 8's music plays (its
  sound code was not read).
- The independent read (run separately).
- The base's other known failures (`toy-wire-linked-check`,
  `route-rebind`, `make test-toy-test-switches`) were not rerun, as in
  rounds 1 and 2; `test_native_stage_discovery_scope.py` fails as at the
  base (check 12).
- Check 5 with Virtual VMU On: the route harness models Virtual VMU Off;
  the other readers' word (0) was run on that route only.
- Check 7's MDK2 and Toy Commander exact adapters: not rebuilt (the
  method the spec names does not rebuild them); retained files, staged
  by pinned SHA-256.
- The 1.5 KiB room target: missed on both sides (above); not reduced
  further, as no further reduction was named.

## Independent read, 14 December 2026

One independent read of the two source commits (`b08fa3dc`, `ccc4bb8a`), in a separate session at high effort, read-only. **No high or medium defect.** The code does what spec 3.2 to 3.5 says: the second form's 53 words and 22 loads cover all 75 halfwords of the 0x96-byte head; its triggers do not overlap the first form's; the schema and replay take the new path only for family 3 with load = call − 2, so other programs' stored records (MDK2's included) do not change; admission needs ALLOWED=1, the combined reader and bit 23; the three size reductions match the prototype in behaviour; refusing 1398 is right (as family 2 it would carry the same wrong cached-lock claim). Low notes, not fixed in this round:

1. `tests/test_games_native_witness.py:35`: the whole-file pin of `vmu_native_discovery.c` no longer matches (`0e59d65f` → `493179e6`); the known earlier failure at line 263 hides it.
2. The K-UI discovery switch applies to every K-UI route, so 1398's refusal also reaches the physical-disc VMU preflight (`disc_vmu_launcher.c:135`) and Virtual VMU On; neither was measured. Most likely only the disc preflight's log text changes.
3. The disc preflight has no check like `kui_native_reader_admits_sdk_proof`. No program reaches it today; a future second-form program whose call the generic proof finds would stop after the bootstrap, not before launch.

## Console result and acceptance, 14 December 2026

Evidence: [console-2026-12-14](evidence/cdda-f1-later-round-1b/console-2026-12-14/README.md). Every slot names the reader `ccc4bb8af0f3`. Vigilante 8: Second Offense PAL 38.5 s and US 36.9 s, none dry; control MDK2 (PAL) 27.0 s; Star Wars Demolition (PAL) 46.8 s, 8.97 dry a minute as in round 1. Input lag reported in both zero-tail games; the same with CD music Off (the owner), so not the reader's. **Accepted, 14 December** (the owner: "Accept Vigilante 8").
