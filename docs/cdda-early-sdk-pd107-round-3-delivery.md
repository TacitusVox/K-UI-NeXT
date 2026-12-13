<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: early SDK pd 1.07 round 3, the RAM-end tolerance (delivery)

Built and packaged 13 December 2026 (CST; packaged 15:45 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the two source commits found no defect (below).

- Spec: [cdda-early-sdk-pd107-round-3-spec.md](cdda-early-sdk-pd107-round-3-spec.md).
- Step 0, the deeper memory check: [evidence](evidence/cdda-early-sdk-pd107-round-3-step0/README.md).
  The stop rule did not fire: in all five programs every allocator
  entry is the same with and without the 0x47000 lease, and no request
  fails. Incoming has the least room: 306,656 bytes free at its lowest,
  about one more lease. Incoming reads its top unit (`0D000000` to
  `0D00001F`) 32 times from `8C04F42C`, a line-feed walk over text the
  model does not load; recorded as the spec directs.
- Build checks: [evidence/cdda-early-sdk-pd107-round-3](evidence/cdda-early-sdk-pd107-round-3/README.md).
- The round it follows: [cdda-early-sdk-pd107-round-2-delivery.md](cdda-early-sdk-pd107-round-2-delivery.md).

## What changed

One behaviour change, in two source commits that act only together.

- `36dda6dc` the reader: under `TOY_PD107_RAM_END` (switch
  `KUI_NATIVE_PD107_RAM_END`, bit 27): a syMalloc 1.01 pool (family 7)
  that ends exactly at `0D000020` is checked to the end of main RAM at
  the stage's three span sites (3.5); the worker's and entry's release
  check refuses a payload past `0D000000` and a free node at or past it
  (3.6). With the switch off the recipe rebuilds byte-identical.
- `fa18c7ba` K-UI: `KUI_NATIVE_PD107_RAM_END_ALLOWED`, set on
  `games_retail.o` only. Such a pool from a reader with bits 28 and 27
  is admitted with "Native reader: SDK pool %08X+%u ends 32 bytes past
  main RAM (1.01's last unit)"; its span is checked to the end of RAM in
  the overlap check (3.4). Otherwise today's refusal.
- `98e7183e` the reader-inputs record.

New files [count]:
- CD music reader: build `36dda6dc085a`, 368,584 bytes, SHA-256
  `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1`,
  payload 368,520 bytes, CRC32 `E09EB6B7`; word `0xF80003FF`, lease
  0x47000. Round 2's recipe with `TOY_PD107_RAM_END=1` (`build.sh new`),
  in a clean worktree at `98e7183e`.
- K-UI: build `98e7183e1f40`, 3,896,288 bytes, SHA-256
  `b4fb080b24685837ded06f5a7c6516e7caa8cdfb84d1b7b904130b6bca41f3bd`,
  payload 3,896,224 bytes, CRC32 `1A03FAF3`; docs/gui-lines.md's recipe
  in a clean worktree at `98e7183e`. The CART title route is kept.

Room [count]: stage +256 bytes (end `8CED6288` → `8CED6388`); worker
+96 bytes, 3,588 bytes free to its stack. Under the stop rule (1 KiB,
512 bytes).

## Checks

Step 0 and the spec's checks 1 to 8, with `runtime_package verify`,
`--verify-gui` and the ZIP's extract-and-verify. All pass; details and
outputs in the build record. In short:
- 1: the base reader and K-UI rebuild to their recorded bytes.
- 2: switch off, the new source rebuilds `372697beaff9`'s bytes; the two
  files preprocess equal to `3ec361b0`'s.
- 3: the host cases pass with the switch on and off, and
  `run_native_exit_rules.sh` in all eight states.
- 4: exactly 583, 940, 941, 1107 and 1315 go from UNSUPPORTED to READY
  with the new line; every other row equal apart from the module word;
  READY 175 → 180; the CART title route's admission on `be05b52800ec`'s
  bytes, 140 cases.
- 5: every other reader keeps its bytes, the CART lease reader included.
- 6, 7, 8: VGA, the witness pins as at the base, room.

## Where the spec was read

- The K-UI helper also requires the pool to begin at or above
  `0C000000`. All five do.
- The lifetime test checks the generic proof (which reads through its
  callback, unchanged by 3.6) through a reader that refuses addresses at
  or above `0D000000`; the prepared body refuses payload `8D000020` with
  no read.
- No departure in behaviour or scope.

## The independent read

Run 13 December 2026 by a separate agent at high effort, read-only, over
`36dda6dc` (reader) and `fa18c7ba` (K-UI) against the spec and the base
`3ec361b0` / `372697be`. **No defect that changes the result for the five
or for any other program.** Low-severity notes, none fixed this round:

1. **The shared core would accept a tail lease past RAM.** With the
   switch on, `identity()` in `src/core/vmu_native_heap.c` still accepts
   the tail geometry; for a pool ending at `0D000020` such a lease's
   bytes would end at `0D000020`. Nothing shipped reaches it: the CD
   music reader always builds the bottom lease, and the stage's tail
   placement check refuses this pool (tested). The comment at
   `tests/test_vmu_native_heap_bottom.c:371` ("its tail geometry stays
   below 0D000000") is wrong: only the lease's header is. For a later
   round: fix the comment, or refuse the tail geometry for this pool.
2. **Test gaps** (none hides a defect found): no worker-level run of a
   lease over this pool through configure, arm and the release check;
   no new-pool case in `test_vmu_native_stage_bottom.c`; the K-UI overlap
   test covers only a pool that begins at the program; the `ramend`
   exit-rules state repeats `pd107` for K-UI's code.
3. **Minor:** a misleading comment at
   `tests/test_vmu_native_stage_placement.c:222`; the overlap's
   `bytes -= 32` in `vmu_native_resolution_cache.h:63` keys on
   KUI_NATIVE_PD107 alone, so it also applies to saved hints, where it
   can only refuse more, and only a family-7 pool.
4. **Incoming's line-feed walk** (step 0's note). At `8C04F436` the walk
   also writes 0 over the line feed it finds. The step-0 model saw reads
   only, because it loads no file data: the game's own behaviour, as on a
   plain boot. Not checked (no data track on hand): if a text has no line
   feed before `8D000000`, the walk would run on into the low-RAM mirror,
   which differs from a plain boot with K-UI in memory [inference,
   speculative].

Sound, by its reading: the bound (family 7 only, bytes ≥ 64, begin below
`0D000000`, end exactly `0D000020`, then the in-RAM span), with no
overflow; K-UI's extra begin check (tightens only); switch-off identity;
bit 27 (published only with pd107, `#error`-guarded, word `0xF80003FF`,
outside the exit-rule mask; K-UI needs bits 27 and 28 and Virtual VMU
Off); the release check's inline body and worker copy, word for word,
with every read inside RAM; the builder's two test departures;
Incoming's syMalloc 1.01 touches only RAM in the stage's three calls
(disassembled).

It ran: the heap tests (switch off, pd107, ramend), the lifetime and
heap-restart host tests with the switch on, the placement tests, and
`sh tests/run_native_exit_rules.sh` in all eight states (exit 0). Not
checked: the console; the other four programs' allocator code; the
linked checks (it did not rebuild the modules).

## Delivered

- `KUI-CD-Music-pd107r3-13DEC2026-1545-CST-98e7183e1f40-36dda6dc085a.zip`,
  11,907,416 bytes, SHA-256
  `9df1bbffdad8d7e8a8c8c5464f15090e7e29c49abf013bb9f9642a61645fd2f0`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `98e7183e1f40` | 3,896,288 | `b4fb080b…a41f3bd`[^h] | `1A03FAF3` |
| `KUI/runtime.kui` | changed, identical | `98e7183e1f40` | 3,896,288 | as above | `1A03FAF3` |
| `KUI/apps/games/retail-native-cdda.kui` | changed | `36dda6dc085a` | 368,584 | `9aab6ad6…6b6115d1` | `E09EB6B7` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `F4A182036041EDDE2260355B31D83848` | | 154,112 | `00828ca9…a9dcf356` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | control, the accepted K-UI | `3ec361b0fabb` | 3,896,192 | `79bbe379…a1a14d24` | `16658C6C` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, the accepted reader | `372697beaff9` | 368,328 | `df4e520a…d65dbba5` | `0FCE9C54` |

[^h]: Full: `b4fb080b24685837ded06f5a7c6516e7caa8cdfb84d1b7b904130b6bca41f3bd`.

- Retained, not in the archive: `KUI/apps/games/retail-native-cdda-cart.kui`
  (the CART lease reader `be05b52800ec`), every other reader, adapter and
  helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks
  and selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `98e7183e1f40`. The README's first
  step: confirm the Diagnostics page's first line names `98e7183e1f40`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; every file's size and SHA-256 equal to
  `INVENTORY.json`; `boot.kui` = `runtime.kui`
  (`evidence/cdda-early-sdk-pd107-round-3/package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-pd107-round-3/package.py`; copies
  of README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Incoming (J) | Refused | Starts, the pad works; music; a few minutes, into a mission if it can |
| 2 | Puyo Puyo 4 (J), the pressing at hand | Refused | The same, into a match |
| 3 | The other Puyo Puyo 4 pressing, if at hand | Refused | The same |
| 4 | Seventh Cross (J) | Refused | The same; where the console goes at the end |
| 5 | Tetris 4D (J) | Refused | The same, into a game |
| C1 | PenPen TriIcelon (J), the pressing at hand | Plays (round 2) | As in round 2 |
| C2 | POD SpeedZone (US) | Plays | As before |

- **Why C1:** the changed span rule and release check sit on PenPen's
  path (family 7, a pool inside RAM). If one of the five stops and
  PenPen plays, the stop is in the tolerance's own arm or in that game.
- **Why C2:** the release check's two new bounds run on every game's
  release on this reader, and the reader is a new build. POD SpeedZone
  is an ordinary CD music game on heap family 1 whose pool ends exactly
  at `8D000000`: the tolerance must leave it as it is.
- Not run: Wetrix+, KOF, Toy Commander, CART and Super Speed Racing.
  Host check 4 shows their routes and records unchanged; C2 stands for
  the new reader build; CART and Super Speed Racing keep their reader's
  bytes (check 5).
- The reading table is the spec's section 7 and the archive's README.

## Not established

- Any console behaviour. The spec's section 10 stands.
- Whether any of Incoming's texts lacks a line feed (independent read, note 4).
- The stage-end tests and the route re-bind linked test at the new stage
  end `8CED6388`: not run; the spec's checks do not name them.
- Requests past where each step-0 run ends (step 0's README).

## Console result, 13 December 2026

The owner's run, seven slots in `KUI/SURVEY/STREAM.TXT`
([file and decode](evidence/cdda-early-sdk-pd107-round-3/console-2026-12-13/),
SHA-256 `3ef735a7…9e6b1474`), all from reader `36dda6dc085a`. Only K-UI
`98e7183e1f40` admits the five, so it is the K-UI that ran [console,
code]. The owner: "Seventh Cross I'm not sure I heard music? Only other
quirk was Tetris 4D and the Puyo Puyo games would not restart after it
hit the blue screen and I pressed start. Otherwise they played fine and I
heard music".

| Slot | Program | CRC-32 | CD music | Game's PLAY / PAUSE | Drive at the save | Dry |
|---|---|---|---:|---|---|---:|
| 0 | Incoming (J) (583) | `FD435943` | 40.6 s | 2 / 1 | playing | 0 |
| 1 | Puyo Puyoon (J), HDR-0014 (941) | `8D92B768` | 24.1 s | 5 / 8 | playing | 0 |
| 2 | Puyo Puyoon Taikenban (J), 6107109 (940) | `A864D045` | 24.5 s | 3 / 3 | playing | 0 |
| 3 | Seventh Cross (J) (1107) | `461136BD` | 5.9 s | 1 / 1 | paused | 0 |
| 4 | Tetris 4D (J) (1315) | `CFF58EE3` | 3.8 s | 2 / 2 | paused | 0 |
| C1 (5) | PenPen TriIcelon (J) (868) | `3684CC07` | 24.0 s | 6 / 2 | playing | 0 |
| C2 (6) | POD SpeedZone (US) | `E41C2053` | 50.6 s | 3 / 0 | playing | 0 |

- [console] All five started under the new K-UI and reader and played;
  the owner heard music in all but Seventh Cross, where they are not
  sure. No stop page. Card blocks rebuilt 6.4% to 7.8%; no read-ahead
  window given up; no play refused or lost.
- [console] Seventh Cross: the game asked for one CD track, and paused it
  itself about 6 s later; the drive was still paused at the save. The
  reader played what was asked. Whether the game plays more CD music
  elsewhere, or uses its own sound for the rest, is not established.
- [console] Tetris 4D: 3.8 s of CD music, paused by the game, at the
  save. The owner heard music; it may be the game's own sound for the
  rest [inference].
- [console] The report pages' restart: after the blue report pages,
  Start did not reboot to K-UI for Tetris 4D and both Puyo Puyoon discs;
  it did for the others. This is the test report's own reboot
  (`toy_report_pause` in `src/loader/vmu_native_passive.c`), not the
  game's exit: it reboots only when `kui_native_return_quiesce()` finds
  the console's DMA engines idle, and otherwise shows "RESTART BUSY / TRY
  START AGAIN". Which engine stayed busy is not established [code,
  inference]. The game's own exit (exit rule 21) was not exercised by
  this run, nor by round 2's.
- The two controls played as before.

The owner on the restart: "the blue screen and report saved came up as
usual, but instead of restarting the console it just didn't do anything.
It's not a big deal - we have the data. We can just put a note about it
and revisit later." Listed in [shelved.md](shelved.md).

## Accepted, 13 December 2026

The owner: "Yes accept it, and start the round 4 study on Opus max". K-UI
`98e7183e1f40` with the CD music reader `36dda6dc085a` is accepted
([accepted-progress.md](accepted-progress.md)). Next: round 4's study,
Godzilla Generations and Monaco Grand Prix 2.

