<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: F-1 later kinds round 2b, the DIRECT32 heap restart (delivery)

Built and packaged 14 December 2026 (CST; packaged 20:35 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the source commits was not run here (the brief leaves it to a
separate session).

- Spec: [cdda-f1-later-round-2b-spec.md](cdda-f1-later-round-2b-spec.md),
  section 0 as amended for fix A1's base
  ([amendment](evidence/cdda-f1-later-round-2b-amend/README.md)).
- Step 0 and the build checks:
  [evidence/cdda-f1-later-round-2b](evidence/cdda-f1-later-round-2b/README.md).
- The pair it follows: K-UI `24e67e824a4c`
  ([round 3](cdda-f1-later-round-3-delivery.md)) with fix A1's reader
  `75805fbde542` ([A1](cdda-disc-check-a1-delivery.md), accepted 15
  December).
- Built from A1's base on its own, as the brief says: **fix S1 is not in
  this build** (below).

## What changed

One behaviour change, in two source commits that act only together, on
the merge `92923eef` of remote Main `12bda8fa` into A1's source.

- `18320d3c` the reader's side, under `KUI_NATIVE_HEAP_RESTART_DIRECT`
  (recipe flag `TOY_HEAP_DIRECT`): the heap restart handler replays a
  DIRECT32 initializer behind the block's `bytes_cell` word (the block
  now 48 bytes, with `pr3`); the stage binds DIRECT32 records, proves
  Roadsters' direct row (0x5D) and takes 169 as the fourth call row
  (0x5C); step 2 checks the family word (AT 0x15); the report row
  `CD HR N`; bit 22 and the entry's `0xFFC003FF`. With the switch off
  the reader rebuilds A1's bytes.
- `9d30e915` K-UI's side: 169's reviewed row, the restart rows of
  Roadsters (PAL 1018, US 1019) and Cool Boarders Burrrn (J 169),
  Roadsters' routine proof; the launch check: those records are admitted
  only from a reader that publishes bit 22 and with the withdraw value
  `KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED` (1 on `games_retail.o`
  only), logging "Native reader: second heap start, DIRECT32"; otherwise
  refused with "Native reader: the game starts its DIRECT32 heap again;
  this reader does not follow it".
- `fdec3387` the reader-inputs record.

With CD music On, Background loading New and Virtual VMU Off, K-UI
admits 1018, 1019 and 169 (refused before). Every other program's route
and record are unchanged. READY 195 → 198. 170 (Cool Boarders Burrrn,
T36901M) stays refused, as the spec says.

The K-UI also carries remote Main's browser and theme fixes
(`12bda8fa`), and is the first K-UI with the crossed layout (`.init` at
`8C220000`) to run on a console.

New files [count]:
- CD music reader: build `9d30e9155a1e`, 377,272 bytes, SHA-256
  `ed8915b1954d012e26e1003fe5c951d4ffa85807d25a37059283088e8e30d03c`,
  payload 377,208 bytes, CRC32 `AA7728D9`; word `0xFFC003FF`, lease
  0x47000; stage end `8CED8588`. A1's recipe with `TOY_HEAP_DIRECT=1`
  (`build.sh new`).
- K-UI: build `fdec3387be2a`, 3,906,576 bytes, SHA-256
  `ed78eb952c79a7cdd67d7a49748c835731e8aeb1c32a31812da79a4b6fdd1a00`,
  payload 3,906,512 bytes, CRC32 `61CF2061`; docs/gui-lines.md's recipe
  in a clean worktree at `fdec3387`. The CART title route is kept.

Room [count], within every stop rule:
- stage `stage.bin` +1,040 bytes (369,016; stop 370,024), end
  `8CED8188` → `8CED8588`, 162,424 bytes below `8CF00000`; worker +64
  (53,056; stop 53,184); auxiliary, front page (2,236 of 4,096),
  resident-sci and the low hook unchanged;
- K-UI code +1,472 bytes over the merge's own K-UI (stop 2 KiB; +2,016
  over `24e67e824a4c`); `.text` ends `8C21E7A0`, 6,240 bytes below
  `8C220000`; `.init` at `8C220000`, the three LOAD segments as the
  merge's; no second step. Read-only and data +372. Payload 287,792
  bytes under 4 MiB, memory 114,332 under 8 MiB.

## Checks

Step 0 and the spec's checks 1 to 10, with `runtime_package verify`,
`--verify-gui`, `check_gui_lines.py` and the ZIP's extract-and-verify.
Details in the build record. In short:
- Step 0 at the real stage end `8CED8588`: K-UI's proofs, the stage (3
  of 3) and the lock check (3 PASS) equal the study's.
- 1: A1's reader rebuilds its bytes at the merge; the merge's own K-UI
  (`92923eefe2c9`) is the K-UI comparison, since Main changes K-UI's
  code.
- 2: switch off, the reader rebuilds A1's bytes at commits 1 and 2; six
  preprocessed compile lines equal to the merge's.
- 3: `run_native_exit_rules.sh` in all 14 states (the new `direct` state
  included); the heap tests with the originals at hand; the witness test
  fails only at its known statement.
- 4: with the actual reader files over the 426: exactly the three go
  UNSUPPORTED → READY, stored, with the prototype's records; READY 195 →
  198. The base K-UI with the new reader changes no row. The new K-UI
  with A1's reader, or the withdraw value 0: 195, the three with the new
  refusal. The production admission of the packaged reader on the CD
  music route and of `be05b52800ec` on the CART title route (140
  cases).
- 5: every other reader keeps its bytes (the installed CD music reader,
  the installed and Test 84 duals, the physical root, the 24 Windows CE
  recipes); the CART lease reader rebuilt equals its packaged bytes.
- 6: the three at `8CED8588` with their stacks; the 198 READY records
  give the same answers at `8CED8188` and `8CED8588`.
- 7: VGA: the handoff, the catalog and the packaged boot stage;
  `make test-game-vga`.
- 8: the handler, linked: the base's instructions with the test and the
  DIRECT32 path inserted; its `jsr` returns at
  `kui_native_heap_restart_direct_return`; the block 48 bytes in `.bss`.
- 9: room, above.
- 10: one writer of the block: the stage's bind, once, before arm; the
  worker's `count` and `armed`.

### `check_gui_lines.py`

It passed on the merge `92923eef` before commit 1. At `fdec3387` it
fails: while this round was built, the thread's line took fix S1's code
(`84b6a23b`, the reader's zero-tail check in the extent scope's cached
scope; `7da1cf88`, its reader-inputs record; with the merges `01d86798`
and `78a4d0ba` and the `AGENTS.md` commit `98cae0f3`). The brief builds
this round from A1's base on its own, without S1, so S1 was not merged.
None of S1's commits changes K-UI's sources; its code is the reader's
stage, its tests and a tool. **This archive's reader does not carry
S1.** If S1's reader is on the card, this archive replaces it; the
owner's choice of which reader to keep is open.

## Delivered

- `KUI-CD-Music-f1later2b-14DEC2026-2035-CST-fdec3387be2a-9d30e9155a1e.zip`,
  11,954,939 bytes, SHA-256
  `0422b0541fd8dc2a09cc0acbe9ce8f02d494161547708563e288ac2e8c9233bb`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `fdec3387be2a` | 3,906,576 | `ed78eb95…6fdd1a00` | `61CF2061` |
| `KUI/runtime.kui` | changed, identical | `fdec3387be2a` | 3,906,576 | as above | `61CF2061` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `9d30e9155a1e` | 377,272 | `ed8915b1…8e30d03c` | `AA7728D9` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `46A24DD3656BD177DAA6A76E140EA9E6` | | 154,112 | `0d613441…1eed2f68` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, round 3's K-UI | `24e67e824a4c` | 3,897,980 | `ffe0156e…3f19b18c` | `AE031F93` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, fix A1's reader | `75805fbde542` | 376,232 | `b284a4a3…361443dd` | `F3DC12C1` |

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `fdec3387be2a`, with
  `24e67e824a4c` as previous. The README's first step: confirm the
  Diagnostics page's first line names `fdec3387be2a`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `boot.kui` = `runtime.kui`; `runtime_package
  verify` on the modules; no model names in the text files
  (`evidence/cdda-f1-later-round-2b/outputs/package-verify.txt`).
- Packager: `evidence/cdda-f1-later-round-2b/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). These games
save no report when they exit (exit family 7), so the README asks for
the held-button report gesture in the game before leaving it; for
Roadsters, after its second race. Bring back `KUI/SURVEY/STREAM.TXT`.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| 1 | Roadsters (PAL, T22901D 50) | `702D56A6` | K-UI refused it | The game starts and the pad works; a race to its end, back to the menus, a second race; music in the races; `CD HR N` at least 1 |
| 2 | Roadsters (US, T22901N), if at hand | `F918AAE8` | Refused | The same |
| 3 | Cool Boarders Burrrn (J, 6107174) | `85E4B587` | Refused | Past its boot to the title; into a run; `CD HR N` 1 |
| C1 | Rippin' Riders (US, MK-51010) | `21E782DA` | Played, past its second heap start (round 2) | As before; `CD HR N` 1 |
| C2 | Suzuki Alstare Extreme Racing (PAL, T17703D 50) | `5EF8662C` | Played (round 3); A1's first control | As on A1's round; no `CD HR N` row |

- **Why C1:** every heap restart of every restart row now runs the
  handler's new test, step 2's new checks, the 48-byte block and the
  report row. Rippin' Riders is a TAIL32 call row whose second start
  comes at boot. It must play as before.
- **Why C2:** the reader is a new build (stage +1,040 bytes, worker +64),
  and every launch runs it. Suzuki Alstare (PAL) is DIRECT32, driver
  family 2 and exit family 7, like the three, with no restart row. It
  must play as before.
- Not run: the other CD music games, CART and Super Speed Racing. Check
  4 shows their routes and records unchanged; check 6 the stage's
  answers; check 5 the other modules' bytes.
- The reading table is the spec's section 7 and the archive's README.

## Not established

- Any console behaviour, and whether the three play their music through
  the drive (their sound code was not read). A crossed K-UI on the
  console.
- The independent read (not run here).
- Fix S1 with this round: not built together (above).
- `make -k test-shared-game-launch` as a whole; the exit rules without
  the `KUI_TEST_V8_*` and `KUI_TEST_LATE_*` originals; the heap tests'
  UT US cases (the corpus file is not the row's image) and the V201
  control build.
- 170: not in this round (spec section 12).
