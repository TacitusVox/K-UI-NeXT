<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1 later kinds round 3, the late route bind (the build)

The build checks of
[cdda-f1-later-round-3-spec.md](../../cdda-f1-later-round-3-spec.md)
(section 0, the 14 December amendment, first), 14 December 2026 (CST).
Delivery record:
[cdda-f1-later-round-3-delivery.md](../../cdda-f1-later-round-3-delivery.md).
Nothing here was run on a console. The independent read was not run
here (the brief left it out).

No game bytes are kept here. The owner's programs were read in place by
compiled tools and `python3 -I` scripts kept outside their folder. The
model's dumps and K-UI's record files stayed in scratch folders and were
deleted. The outputs hold ids, results, record digests, addresses, log
lines and module hashes only.

## The base and the conditions (spec section 0)

- The base is round 1b's pair, accepted on 14 December: K-UI
  `8eec1e9b3db7` with the reader `ccc4bb8af0f3`. The new word is
  `0xFF8003FF` (round 1b's `0xFD8003FF` and bit 25).
- The branch was cut at `b45cb8cf` (contains remote Main `2a1679b4`).
  `tools/check_gui_lines.py` passes there and at the K-UI's commit
  `24e67e82`; no merge was needed.
- Check 1: the base pair rebuilt byte-identical
  (`outputs/check1-builds.txt`).

## Step 0 (`step0/`)

`step0/run.sh` on the build's tree at the real stage end `8CED8148`
(the final sources), before commit 1. Outputs in `step0/outputs/`. Every
check passes; no stop rule fired.

- K-UI's launch check over the 426 (round 1b's `route_run.sh`, SDP=1,
  host copies of the accepted reader carrying each word): the build's
  K-UI with `0xFF8003FF` takes exactly 1284, 1285, 206 and 207 from
  UNSUPPORTED to READY (191 → 195); 425 stays READY with "Native
  reader: late serial route" before "layout rule D4". With round 1b's
  word, or the withdraw value 0: 190, the four refused with the new
  line and 425 UNSUPPORTED. Round 1b's K-UI with the new word, and the
  build's tree with the switch off: no row differs.
- The driver census equals round 1b's; the census guard: 780 only,
  before and after.
- The spec's `step0_late.sh`, `late_points.py` and `lease_guard.py` for
  the five: each record places, keeps a valid lease and replays in the
  stage; the late rule answers STUB (2) at the heap call and 0 at the
  first drive call; each mark matches; no guard write.
- The standing lock check (the first submission on the model), all
  seven PASS, never POINTER (−3) or CONFLICT (−5):

| Program | Family | Lock cell / expected | Manager / initial | Proof | Terms held / refused |
|---|---|---|---|---|---|
| 1284 Suzuki Alstare (PAL) | 2 | `8c103064` / `8c103064` | `8c218b04` / `8c218b04` | −4 (STATE) | 24 / 2 |
| 1285 Suzuki Alstare (US) | 2 | `8c102f2c` / `8c102f2c` | `8c2189f8` / `8c2189f8` | −4 | 24 / 2 |
| 206 Dave Mirra (PAL) | 2 | `8c04f8cc` / `8c04f8cc` | `8c382ebc` / `8c382ebc` | −4 | 24 / 2 |
| 207 Dave Mirra (US) | 2 | `8c04f8cc` / `8c04f8cc` | `8c38d5bc` / `8c38d5bc` | −4 | 24 / 2 |
| 425 F1 Racing Championship (PAL), at `8c1bb35c` | 1 | `ac1dc690` / `ac1dc690` | `8c4cb684` / `8c4cb684` | −4 | 24 / 2 |
| 752 Monaco Grand Prix (US), control | 2 | `8c13cb70` / `8c13cb70` | `8c42e2ec` / `8c42e2ec` | −4 | 24 / 2 |
| 859 POD SpeedZone (US), control | 1 | `ac175b84` / `ac175b84` | `8c47e1bc` / `8c47e1bc` | −4 | 24 / 2 |

  Every program's two refused terms are the same two, both set by the
  submission: "manager+0x10b0 = source (P2)" and "lock byte = 0x80 (held
  by the server)".
- **425's dump point (the owner's decision, 14 December).** On the first
  run the model never reached 425's Maple initializer return `8c0ccfb0`:
  it loops at `8c0fea0e` reading `a05f810c` and `a05f6920` up to the
  1.5-billion-step limit. That was reported and the owner decided:
  "measure F1 Racing Championship at its driver set-up's return and
  continue the build if it passes". So 425's dump is taken at the driver
  initializer's return `8c1bb35c` (reached at step about 39.1 million),
  `step0/run.sh` line for `k=425`. It passes as above.
- `step0/outputs-run1/` is the first run (stage end `8CED8128`, before
  the final sources), kept for 425's first attempt and its return
  measurement (`lock-425-return.json`, `terms-425.txt`); the final run
  at `8CED8148` supersedes it. `lock_rest.sh` and `lock_425.sh` are that
  run's continuation scripts.

## The commits

| Commit | What | Kind |
|---|---|---|
| `0bf09d3b` | the reader's side (spec 3.2, 3.4 to 3.7), under `KUI_NATIVE_LATE_ROUTE` (recipe flag `TOY_LATE_ROUTE`): `include/kui/native_sdk_sci_late.h` (the late table, the record, the mark, the late rule, the stage's condition and waiting route); the stage's wait in place of page 0xA detail 7, "SDK SCI ROUTE WAITS / LEVEL 0", the `#error` beside the standalone reader; the front page's late rule in the re-bind; the report row `CD RL ST`; bit 25 and the entry's `0xFF8003FF`; host tests and the runner's `late` state | source |
| `40a75f06` | K-UI's side (3.2, 3.3): the four start rows (Dave Mirra's as zero-tail rows), the launch check with the withdraw value `KUI_NATIVE_LATE_ROUTE_ALLOWED` (1 on `games_retail.o` only), the two log lines, `kui_native_late_route_allowed()`; host tests | source |
| `24e67e82` | the reader-inputs record (`config/distribution.json`, `8a0f4153…`) | record |

The two source commits are the round's one behaviour change and act only
together. The reader takes its label from its last source commit, so the
delivered reader is `40a75f064390`, built in a clean worktree at
`40a75f06` and rebuilt to the same bytes at `24e67e82`
(`outputs/gui/gui.txt`).

### Departures from the spec

- **The wait's body is in the late header** (`kui_native_sdk_sci_late_wait`),
  the option section 4 allows, so that the host runs it.
- **The front page's host build** gets `-DKUI_NATIVE_LATE_ROUTE=1` through
  `TOY_WIRE_TICK_FLAG` (the host scenarios), and `toy_wire_stream.c`
  includes `kui/retail_loader_layout.h` in its host test build under the
  flag (the late rule's program bounds).
- **Check 10's script** first failed on its own too-strict rule
  (`outputs/check10-one-writer-first-run.txt`): the reader file also
  carries the legacy low reader, built without the route, whose start
  writes the forwarding words into `vector100`. The dual stage loads it
  only for a reader that does not use the SDK, and for that reader it
  binds no route (`native_dual_reader_bind` returns first), so the wait
  and the front page never run beside it. The script now checks exactly
  that and passes. No source change.
- **Check 4's withdraw run** first ran without a value: the harness's
  fixture (`tests/test_games_native_cache.c`, as for rounds 2's and 1b's
  values) starts it at 1, so that run equalled the admitted one. It was
  rerun with `-DKUI_NATIVE_LATE_ROUTE_ALLOWED=0` (the recorded output).
- **Check 6** first ran without SDP=1 (193 records: MDK2's two extended
  records read READER_TOO_OLD in the harness only); rerun with SDP=1, as
  round 1b, over all 195.
- **Room** (check 9): K-UI's code grew 96 bytes and did not cross
  `8C21E000`, so section 0's crossing rule did not apply. The linker now
  writes `.text` and the read-only sections as one LOAD (the gap below
  `.init` is under the 0x80 segment alignment); every code and read-only
  section keeps its address, and the package is a flat image by address.
- **`test-toy-wire-report`** fails at `tests/test_toy_wire_report.c:423`
  at the base (`8eec1e9b`, the switch off) and here alike. It is not on
  the spec's list of known failures; recorded as a base failure.

## Modules

- **K-UI** `24e67e824a4c`: 3,897,980 bytes, SHA-256
  `ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c`,
  payload 3,897,916 bytes, memory 8,265,668, CRC32 `AE031F93`.
  docs/gui-lines.md's recipe in a clean worktree at `24e67e82`
  (`gui.sh`). `kui-runtime-24e67e824a4c.kui` and
  `kui-boot-24e67e824a4c.kui` here, identical.
- **The CD music reader** `40a75f064390`: 376,168 bytes, SHA-256
  `9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a`,
  payload 376,104 bytes, CRC32 `DEB0FCA8`; word `0xFF8003FF`, lease
  0x47000; stage end `8CED8148`. `build.sh new 40a75f064390`: round 1b's
  recipe with `TOY_LATE_ROUTE=1`. `retail-native-cdda-40a75f064390.kui`
  here.
- The CART lease reader `be05b52800ec` (`7806f089…`) is retained on the
  card (check 5).

## Checks (spec sections 0 and 5)

| # | Kind | Result | Output |
|---|---|---|---|
| step 0 | original-backed host model | **PASS** at `8CED8148` for the five and the two controls (above) | `step0/outputs/` |
| 1 | linked | **PASS.** The base pair rebuilt byte-identical | `outputs/check1-builds.txt` |
| 2 | linked (the deciding check) | **PASS** at commits 1 and 2. The reader without `TOY_LATE_ROUTE`, label `ccc4bb8af0f3`, is byte-identical to `815e1f0d…5267`; `vmu_native_heap.c` (the reader's two objects, K-UI's) and `games_retail.c` (K-UI, with `games_native_cache.inc`), preprocessed without the switch, equal `8eec1e9b`'s, 4 of 4 | `check2.sh`; `outputs/check2-commit1.txt`, `check2-commit2.txt` |
| 3 | authored models; original-backed | **PASS.** `tests/run_native_exit_rules.sh` in all twelve states (the new `late` state included), with the V8, MDK2 and the five late originals, exit 0, at commits 1 and 2: the late test's 605 checks (both families, ROLES, STUB per word, COMMON, MARK_LOST, the wait's order and details, the condition, originals 5 of 5); the start-row test's four rows on their originals; the cache test's late programs (bit 25, the withdraw value, fresh and stored, unlisted). The front page's late scenarios in `toy-wire-host-tests`. `make test-shared-game-launch`: every part passes but the witness test's known statement (line 281, after this round's statements, which pass) | `outputs/check3-*.txt` |
| 4 | original-backed, production code | **PASS.** The 426 with the actual reader files. The new K-UI with `40a75f064390`: exactly 1284, 1285, 206, 207 UNSUPPORTED → READY (family 2, heap 3/2, exit 7; Dave Mirra's not stored), 425 READY with "late serial route" before "layout rule D4"; READY 191 → 195; equal row for row to step 0's run. Round 1b's K-UI with the new reader: no row differs. The new K-UI with `ccc4bb8af0f3`, and with the withdraw value 0: 190, the four refused with the new line, 425 UNSUPPORTED. The CART title route's production admission on `be05b52800ec`'s bytes and the new reader's on the CD music route: 140 cases | `check4.sh`; `outputs/check4-compare.txt`, `outputs/check4-route-*`, `outputs/gui/route-packaged.log` |
| 5 | linked | **PASS.** `8eec1e9b` → `24e67e82`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes, 0 differ; the CART lease reader rebuilt at `24e67e82` equals its packaged bytes (`7806f089…`) | `check5.sh`; `outputs/check5-readers.txt` |
| 6 | original-backed host model | **PASS.** The stage over the new K-UI's 195 records, built from the new reader's sources with its switches, at `8CED6F08` and `8CED8148`: every answer the same at both ends; 195 replay, release head, coherence and placement; the five with the model's stacks pass | `check6.sh`; `outputs/check6-stage.txt`, `check6-stage-records.jsonl` |
| 7 | linked | **PASS.** The reader's VGA handoff, catalog and packaged boot stage (`tools/check_native_test_vga.py` in the recipe); `make test-game-vga` at the K-UI's commit | `outputs/check7-vga-module.txt`, `outputs/gui/game-vga.log` |
| 8 | linked | **PASS.** `tests/test_toy_route_rebind_linked.py` on the built reader with its sizes: the routine `kui_wire_route_hook` at `8c4205ec`, 0x2D0 bytes, in the front page with one relocation entry; called from `toy_cdda_fill` and `toy_ahead_pump`; the table's hook under a running stream in both and one unhook; no `ldc`, one `stc vbr`; image 30,656 bytes, record 2,688 bytes, stage end `8CED8148` | `outputs/check8-front-page-linked.txt` |
| 9 | linked | **Within every stop rule.** Stage +4,652 bytes (`8CED6F08` → `8CED8148`, 163,512 bytes below `8CF00000`; stop 5 KiB); worker +96 (stop 128); front page 1,916 → 2,236 of 4,096 (+320; stop 512); resident-sci equal with the label replaced; low hook identical. K-UI: code +96 bytes (stop 2 KiB), read-only and data +564, `runtime.kui` +564; `.text` ends at `8C21DFC0`, 64 bytes below `8C21E000`, no crossing; payload 3,897,916 of 4 MiB (296,388 left), memory 8,265,668 of 8 MiB (122,940 left) | `room.sh`; `outputs/check9-room.txt` |
| 10 | source | **PASS.** The only stores into the region's first eight words in the flagged reader: the stage's wait (the record, once) and the front page's state word; the legacy low reader's start-up stores never meet them in one launch (above); no other reader recipe sets the flag | `check10.py`; `outputs/check10-one-writer.txt` |

Packaging: `runtime_package.py verify` on the K-UI, the new reader and
the CART reader; `--verify-gui` of the K-UI against the staged software;
`check_gui_lines.py`; the switches' reach in the K-UI's compile receipt
(`KUI_NATIVE_LATE_ROUTE` on `vmu_native_heap.c` and `games_retail.c`,
`_ALLOWED` on `games_retail.c` only); the new log line in `runtime.kui`
(`outputs/gui/`). The ZIP extracted and verified:
`outputs/package-verify.txt`.

## Not measured

- No console run. Whether the five play their music through the drive
  is open: their sound code was not read.
- The independent read of the two source commits: not run (the brief
  left it out).
- The base's other known failures were not rerun, as in rounds 1, 2
  and 1b: `test_native_stage_discovery_scope.py`, `toy-wire-linked-check`,
  `route-rebind` at its default sizes, `make test-toy-test-switches`.
  The witness test's later pins sit after its known failing statement.
- Check 5's MDK2 and Toy Commander exact adapters: not rebuilt (the
  method does not rebuild them); retained files, staged by pinned
  SHA-256.
- 425's lock check at the Maple initializer's return: the model does not
  reach it (above); measured at the driver initializer's return instead,
  by the owner's decision.

## Files

`build.sh` (the reader recipe), `check1.sh`, `check2.sh`, `check4.sh`,
`check5.sh`, `check6.sh`, `check10.py`, `gui.sh`, `room.sh`,
`package.py`, `README.template.txt`, `step0/` (run.sh and its outputs);
the modules above; `package-README.txt`, `package-INVENTORY.json`,
`package-SHA256SUMS.txt` (the archive's text files); `outputs/`.
