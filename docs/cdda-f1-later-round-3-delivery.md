<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: F-1 later kinds round 3, the late route bind (delivery)

Built and packaged 14 December 2026 (CST; packaged 15:22 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the source commits was not run (the brief left it out).

- Spec: [cdda-f1-later-round-3-spec.md](cdda-f1-later-round-3-spec.md),
  section 0 (the 14 December amendment) first, approved by the owner as
  written, on round 1b's pair.
- The owner's decision of 14 December, after step 0's first run: "measure
  F1 Racing Championship at its driver set-up's return and continue the
  build if it passes". It passed.
- Step 0 and the build checks:
  [evidence/cdda-f1-later-round-3](evidence/cdda-f1-later-round-3/README.md).
- The round it follows: [cdda-f1-later-round-1b-delivery.md](cdda-f1-later-round-1b-delivery.md)
  (accepted 14 December).

## What changed

One behaviour change, in two source commits that act only together.

- `0bf09d3b` the reader's side, under `KUI_NATIVE_LATE_ROUTE` (recipe
  flag `TOY_LATE_ROUTE`): for the five programs of the late table (425,
  1284, 1285, 206, 207, by size and SHA-256), the stage proves the SCI
  family in the image, leaves the waiting record in the region's first
  eight words and shows "SDK SCI ROUTE WAITS / LEVEL 0" in place of page
  0xA detail 7; the front page binds the serial route at a stream's
  take-over once the live table passes the late rule (roles, the fixed
  vector words, the common word, the mark), and keeps a refusal's first
  cause in the record's state word; the report row `CD RL ST`; bit 25
  and the word `0xFF8003FF`. With the switch off the reader rebuilds
  `ccc4bb8af0f3`'s bytes.
- `40a75f06` K-UI's side: the start rows of Suzuki Alstare (PAL, US) and
  Dave Mirra (PAL, US; zero-tail rows); the launch check: a combined
  record of a listed program is admitted only from a reader that
  publishes bit 25 and with the withdraw value
  `KUI_NATIVE_LATE_ROUTE_ALLOWED` (1 on `games_retail.o` only), logging
  "Native reader: late serial route"; otherwise refused with "Native
  reader: the game sets its interrupt table up after its start; this
  reader binds its serial route at the start only".
- `24e67e82` the reader-inputs record. `check_gui_lines.py` passes; no
  merge was needed.

With CD music On, Background loading New and Virtual VMU Off, K-UI
admits 1284, 1285, 206 and 207 (refused before), and keeps 425 READY
with the new line. Every other program's route and record are
unchanged. READY 191 → 195.

New files [count]:
- CD music reader: build `40a75f064390`, 376,168 bytes, SHA-256
  `9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a`,
  payload 376,104 bytes, CRC32 `DEB0FCA8`; word `0xFF8003FF`, lease
  0x47000; stage end `8CED8148`. Round 1b's recipe with
  `TOY_LATE_ROUTE=1` (`build.sh new`).
- K-UI: build `24e67e824a4c`, 3,897,980 bytes, SHA-256
  `ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c`,
  payload 3,897,916 bytes, CRC32 `AE031F93`; docs/gui-lines.md's recipe
  in a clean worktree at `24e67e82`. The CART title route is kept.

Room [count], within every stop rule:
- stage +4,652 bytes (end `8CED6F08` → `8CED8148`, 163,512 bytes below
  `8CF00000`; stop 5 KiB); worker +96 (stop 128); front page 2,236 of
  4,096 (+320; stop 512); resident-sci and the low hook unchanged;
- K-UI code +96 bytes (stop 2 KiB), read-only and data +564,
  `runtime.kui` +564; `.text` ends 64 bytes below `8C21E000`, so the
  section-0 crossing did not happen. The linker now writes `.text` and
  the read-only sections as one LOAD; every code and read-only section
  keeps its address. Payload 296,388 bytes under 4 MiB, memory 122,940
  under 8 MiB.

## Checks

Step 0 and the spec's checks 1 to 10, with `runtime_package verify`,
`--verify-gui`, `check_gui_lines.py` and the ZIP's extract-and-verify.
Details in the build record. In short:
- Step 0 at the real stage end `8CED8148`: the launch check, census and
  guard (780 only), the late points (STUB at the heap call, 0 at the
  first drive call, marks equal), the lease guard (no write) and the
  stage replay pass for the five. The standing lock check passes for
  all seven (the five, Monaco Grand Prix (US), POD SpeedZone (US)):
  lock cell and manager as the records say, proof STATE (−4), the two
  refused terms set by the submission. 425 measured at its driver
  initializer's return `8c1bb35c` (the owner's decision).
- 1: the base pair rebuilds to its delivered bytes.
- 2: switch off, the reader rebuilds `ccc4bb8af0f3`'s bytes at commits 1
  and 2; `vmu_native_heap.c` and `games_retail.c` preprocess equal to
  `8eec1e9b`'s, 4 of 4.
- 3: `run_native_exit_rules.sh` in all twelve states (the new `late`
  state included) with the originals, at commits 1 and 2; the front
  page's late scenarios; `make test-shared-game-launch` passes but for
  the witness test's known statement (as at the base).
- 4: with the actual reader files over the 426: exactly the four go
  UNSUPPORTED → READY and 425 gains the new line; READY 191 → 195. Round
  1b's K-UI with the new reader changes no row. The new K-UI with round
  1b's reader, or the withdraw value 0: 190, the four refused with the
  new line and 425 UNSUPPORTED. The production admission of the packaged
  reader on the CD music route and of `be05b52800ec` on the CART title
  route (140 cases).
- 5: every other reader keeps its bytes (the installed CD music reader,
  the installed and Test 84 duals, the physical root, the 24 Windows CE
  recipes); the CART lease reader rebuilt equals its packaged bytes.
- 6: the stage over the 195 records gives the same answers at `8CED6F08`
  and `8CED8148`; the five pass with the model's stacks.
- 7: VGA: the handoff, the catalog and the packaged boot stage;
  `make test-game-vga`.
- 8: the front page, linked: in its 4,096 bytes, one relocation entry,
  the two call sites, no `ldc`, one `stc vbr`.
- 9: room, above.
- 10: one writer of the record: the stage's wait and the front page's
  state word.

## Delivered

- `KUI-CD-Music-f1late3-14DEC2026-1522-CST-24e67e824a4c-40a75f064390.zip`,
  11,946,810 bytes, SHA-256
  `6165110ef19d36c1da68ee046768f7bd415d1a9123d0d17a510eac3f957f0673`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `24e67e824a4c` | 3,897,980 | `ffe0156e…3f19b18c` | `AE031F93` |
| `KUI/runtime.kui` | changed, identical | `24e67e824a4c` | 3,897,980 | as above | `AE031F93` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `40a75f064390` | 376,168 | `9d66064f…5ea0316a` | `DEB0FCA8` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `D996AEE71E35157B28DC8C78B9AE883D` | | 154,112 | `01d6f0d9…8d165357` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, round 1b's K-UI | `8eec1e9b3db7` | 3,897,416 | `52ca41c5…1c79038d` | `D04F8233` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, round 1b's reader | `ccc4bb8af0f3` | 371,516 | `815e1f0d…68ac5267` | `2FDD2C84` |

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `24e67e824a4c`, with
  `8eec1e9b3db7` as previous. The README's first step: confirm the
  Diagnostics page's first line names `24e67e824a4c`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `boot.kui` = `runtime.kui`; `runtime_package
  verify` on the modules; no model names in the text files
  (`evidence/cdda-f1-later-round-3/outputs/package-verify.txt`).
- Packager: `evidence/cdda-f1-later-round-3/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | Stopped at page 0xA, detail 7 (9 December) | "SDK SCI ROUTE WAITS / LEVEL 0"; the game starts and the pad works; music in a race |
| 2 | Suzuki Alstare Extreme Racing, the pressing at hand | `5EF8662C` (PAL), `3F0D3574` (US) | K-UI refused it | The same, into a race |
| 3 | The other Suzuki pressing, if at hand | | Refused | The same |
| 4 | Dave Mirra Freestyle BMX, the pressing at hand | `94735121` (PAL), `77D187B2` (US) | Refused | "VERIFIED ZERO TAIL", then the same, into a session; a slow start (the record is not stored) |
| 5 | The other Dave Mirra pressing, if at hand | | Refused | The same |
| C1 | Monaco Grand Prix (US, 17701N) | `01CEF63A` | Plays with music; the route bound again 3 times (11 December) | As before; no `CD RL ST` row |
| C2 | POD SpeedZone (US) | `E41C2053` | Plays | As before; no `CD RL ST` row |

- **Why C1:** the front page's re-bind changed, and it runs on every
  re-bind of every CD music launch. Monaco re-binds on every run, with
  no waiting record. It must play as before.
- **Why C2:** the reader is a new build (the stage +4.6 KB, the worker
  +96 bytes), and every CD music launch runs them. POD SpeedZone binds
  at the call; it must play as before.
- Not run: the other CD music games, CART and Super Speed Racing. Check
  4 shows their routes and records unchanged; check 6 the stage's
  answers; check 5 the other modules' bytes.
- The reading table is the spec's section 7 and the archive's README.

## Not established

- Any console behaviour, and whether the five play their music through
  the drive (their sound code was not read).
- The independent read (not run).
- 425's lock check at the Maple initializer's return: the model loops on
  hardware registers before it (`a05f810c`, `a05f6920`); measured at the
  driver initializer's return instead.
- `test-toy-wire-report` fails at `tests/test_toy_wire_report.c:423` at
  the base and here alike; it is not on the spec's known list.
- The base's other known failures (`toy-wire-linked-check`,
  `route-rebind` at its default sizes, `make test-toy-test-switches`,
  `test_native_stage_discovery_scope.py`) were not rerun, as in rounds
  1, 2 and 1b.
- Check 5's MDK2 and Toy Commander exact adapters: not rebuilt; retained
  files, staged by pinned SHA-256.

## Independent read, 14 December 2026

One independent read of the two source commits (`0bf09d3b`, `40a75f06`), in a separate session at high effort, read-only. **No high or medium defect.** The code does what spec 3.2 to 3.7 and 3.11 say, with section 0's base. The late table's five sizes and SHA-256 values and the four start rows match the spec. The wait writes nothing to game memory and publishes the cookie last. A route bound at the call takes today's path. K-UI's check applies to fresh and stored records alike, and a refusal stores nothing. Check 10's narrowed claim holds: the legacy low reader loads only on a launch where the wait and the front page never run. The late host test was rebuilt there (535 checks pass without the originals). Low notes, not fixed in this round:

1. `tests/test_games_native_cache.c:2294`: the "not the combined reader" case passes `false` as the `native` argument, not `dual`, so both launches stop before the late check; the `dual`-off path is untested (the code guards it with `dual &&`). The `late_lookups` counter is never checked.
2. `src/apps/games_native_cache.inc:790`: the check is gated on `dual`, which includes Legacy (Y), where the stage never binds the route. No reader that publishes the word runs on Y today, so no launch changes; a latent over-refusal only.
3. The stage's wiring (`vmu_native_sdk_sci_route_stage.inc:142-163`) and the worker's `CD RL ST` row have no host test; the header functions they call do. Check 6's stage model covers the wiring.
4. The front page writes the record's state word through the cached view with no purge (`toy_wire_stream.c:949,959`); correct under these games' write-through CCR, as the accepted route record does. Diagnostic only.
5. K-UI's `.text` and read-only sections now link as one LOAD segment, without a crossing; section 0's segment rules cover only a crossing. `runtime_package verify` passed and the image is flat. A record point.
6. Check 10's text search finds stores by field name only; it would miss a whole-region copy such as the stage's zeroing copy of the boot region, which runs before the wait.

Not checked there: any SH build, step 0, checks 4 and 6 on the originals, the console.

## Console result and acceptance, 14 December 2026

Evidence: [console-2026-12-14](evidence/cdda-f1-later-round-3/console-2026-12-14/README.md). Every slot names the reader `40a75f064390`. Suzuki Alstare PAL 50.1 s, US 73.1 s and F1 Racing Championship PAL 73.6 s, none dry, the serial route bound late with no refusal. Controls POD SpeedZone (US) and Monaco Grand Prix Racing Simulation 2 On-line (PAL) played. Dave Mirra ×2 stopped at the 0x100 page: the disc check hooked as an exit ([diagnosis](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md), fix [A1](cdda-disc-check-a1-spec.md)). **Accepted, 14 December, for Suzuki ×2 and F1 Racing Championship** (the owner: "Accept and build A1"); Dave Mirra ×2 wait for A1.
