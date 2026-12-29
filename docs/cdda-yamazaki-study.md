<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Yamazaki (Japan), study and spec

Written 24 December 2026 (CST). Paper work: nothing was built for
delivery and no source changed. It follows the
[kit D diagnosis](cdda-kit-d-diagnosis.md), which found why the picture
broke and left the fix open.

Tags: [code] read in this repository at `4bb02759`; [program] read in the
owner's program; [host] a host run
([evidence](evidence/cdda-odd-yamazaki/README.md)); [console] the owner's
runs; [record] an earlier document; [inference]; [estimate].

**Built and sent the same day:** [cdda-yamazaki-delivery.md](cdda-yamazaki-delivery.md)
(reader `091554d03891`, K-UI `805766aa1783`).

A second reader repeated every check on 25 December 2026 (UTC) and
corrected this page: the walk of section 3, the load area, and the soft
reset. The recommendation did not change.

## In short

- **Why it fails today:** the game's memory pool cannot hold both the
  reader's lease and the game's four blocks. The game's 4 MiB 3D work
  area gets nothing, and the game draws from address 0.
- **A smaller lease does not fix it.** The CART and Expendable lease
  (0x37000) still leaves the pool 184,480 bytes short.
- **The game asks for twice what it can use.** Its 3D library uses at
  most the first 2 MiB of the 4 MiB block. That is now read out of the
  program for every use of the block, not guessed. So no RAM map is
  needed.
- **The fix is one halfword** in the game's RAM image: ask for 0x3C0000
  bytes instead of 0x400000. The reader then fits with 12,128 bytes to
  spare, and the work area keeps 1.75 MiB more than it can use.
- **The disc needs 206 map slots** on the owner's card. The standard
  reader has 160. The existing 224-slot map builds on today's SCI3 reader
  with runs, for 768 bytes of the worker's unused room.
- **Next step:** one new reader file for this disc, and one K-UI row.
  Two small commits, one launch, no control.
- **Odds:** about 0.7 that it plays with a right picture and music at its
  first run [estimate].

## 1. The game

| | |
|---|---|
| Disc | `HDR-0050` V1.005, area J |
| Program | `1ST_READ.BIN`, 911,140 bytes, CRC-32 `D6A1CBD6`, SHA-256 `54361edb…943c` |
| Tracks | 99: data 1, 3 and 99; audio 2 and 4 to 98 |
| Today | K-UI sends it to kit D, `1926a68fb9b8`: the 224-slot map, the old SD driver, no runs |
| Console | Music played; the picture was a repeated tile; the rings ran dry 16 times in 42 s [console, record] |

## 2. The pool

The pool is `8C93D9A0`-`8D000000`: 7,087,712 bytes, 221,491 units of 32
bytes. The game sets it up once, and the lease is taken at `8C013760`.
The game then makes four requests, each once, and no others [program,
host].

| # | For | Bytes | Size literal |
|---|---|---:|---|
| 1 | Vertex buffer | 2,819,680 | `8C011D1C`, `8C011D18` |
| 2 | Small table | 8,192 | `8C012172` |
| 3 | 3D work area | 4,194,304 | `8C012180` |
| 4 | Small table | 24,576 | `8C012174` |

They leave 40,832 bytes [host: `facts.txt`]. The start-up model gives the
same addresses [host: `model.txt`].

| Lease | Request 3 | Result | Needed for all four |
|---|---|---|---|
| none | 400000 | All four fit | - |
| 0x47000 | 400000 | Request 3 gets 0. The other three fit | 250,016 bytes |
| 0x37000 | 400000 | Request 3 gets 0. The other three fit | 184,480 bytes |
| **0x47000** | **3C0000** | **All four fit, 12,128 bytes left** | - |

- The largest lease beside the unchanged program is 40,800 bytes.
- 0x3C0000 is the largest request with a zero low half that fits. 0x3D0000
  does not.
- With the edit, the model's run ends in the same loop as the run with
  no lease. Without it, the run ends elsewhere [host].
- The 0x37000 lease and the long map cannot be in one reader as the
  source stands: the recipe refuses the pair [code]. This adds to the
  reasons against it.

## 3. How much of the 3D work area the game can use

The library keeps the block's base at `8C2B4E8C` and a count, 0x10000, at
`8C2B4E90`. 150 instructions load the base. The new script follows each
value made from it through every branch, with the range each index can
have [host: `work-area.txt`].

### What is proved, from the code

1. **All 150 loads are reached,** from 43 routines. Nothing else names
   the base, or reads it through a neighbouring word [program].
2. **An entry is 32 bytes.** Points are numbered with an unsigned
   halfword, so the highest entry starts at 0x1FFFE0.
3. **Basic models: every use lies in the first 2 MiB.** 2,506 uses, all
   between offsets 0 and 0x200000. (The table prints 0x200004, because it
   counts a 4-byte float as 8.) A second pass takes every read the script
   cannot place as a possible base pointer: 2,592 uses, the same bounds,
   and the same 37 writes.
   - Both passes dropped a base value without saying so where two paths
     met and only one held it. A third pass keeps it: 2,619 uses, the
     same bounds, the same 37 writes (`work-area-maybe.txt`).
   - No called routine takes a base value in a register the walk does
     not follow into it. The one such register, r8, never holds one.
4. **The four routines that fill the area** (`8C074818`, `8C0748DA`,
   `8C07498E`, `8C074A9A`) write one entry a point. `8C084176` skips a
   model with more points than the count. That is their only way in
   (`8C084D80`, `8C084176`, `8C08418A`, `8C084D60`, each the one caller of
   the next), and the test and the fill read the same field. So
   they stop at 0x10000 × 32 = 0x200000 bytes.
5. **Chunk models** take their start and their number of points as signed
   halfwords. All 18 routines that fill the area step one entry a point,
   or index with a signed halfword. The highest place they can reach is
   still below 0x200000.
6. **The 34 chunk polygon routines** only read: 1,888 uses, no write, none
   above 0x100004.

So the library cannot go past the first 2 MiB, whatever the disc's
models hold. The count's own 0x10000 entries fit in half of the block:
the game sized it at 64 bytes an entry, and the library uses 32.

### What is not proved

- **Below the block.** A chunk model with a negative start or a negative
  point number would read or write under the base. The code allows it; only the disc's data rules it
  out. The same model would already break the game with no reader, where
  request 4 sits right under the block. The fix does not change that:
  the same request 4 sits there. [inference]
- The bound is for the library's own code. No other code names the
  block: the program's kept copy of the pointer (`8C116C70`) is loaded
  only where the block is asked for and handed over [program].
- The disc's models were not read.

**The count stays as it is.** The diagnosis proposed lowering it to
0xF000 as well. That is not needed, and it would make the game skip a
large model it draws today.

## 4. Track map and room

- Slots are tracks plus pieces on the card. At least 99 + 99 = 198. On the
  owner's card 99 + 107 = 206 [console, record]. No 160-slot reader can
  take this disc.
- The 224-slot map leaves 18 more pieces. A copy on a more fragmented
  card could pass that, and K-UI would refuse with the slot message.
- `TOY_LONG_MAP=1` builds on today's standard recipe with SCI3, runs and
  the three fixes, and passes the VGA check [host: `trial-builds.txt`]:

| | Standard `1897440c59f4` | With the long map | And the fit row |
|---|---:|---:|---:|
| Worker's span | 0x11000 | 0x10D00 | 0x10D00 |
| Worker's stack | 1,984 | 1,984 | 1,984 |
| Free below the stack | 1,856 | 1,088 | 1,088 |
| Lease | 0x47000 | 0x47000 | 0x47000 |
| Stage's live end | `8CED7E48` | `8CED8548` | `8CED8588` |

- The first trial build is the delivered reader byte for byte, so the
  comparison is fair. The fit row changes the start-up stage only: the
  five resident parts are equal with and without it.
- [Room round 2](cdda-room-round-2-spec.md) is not needed for this.
- **On the console:** kit D read the disc's files through slots 197 to
  205 with no error reported [console, record]. That was the old SD
  driver. The long map has not run with SCI3 and runs.

## 5. Anything else that could stop it

| Risk | What is known |
|---|---|
| Dry rings | 16 in 42 s on kit D. One cause may be the game reading the boot ROM for its points every frame, which the fix ends. Another may be the longer map's place in the cache [inference]. The run settles it |
| The game's own memory moves | Request 3 sits 0x40000 higher and request 4 with it. The game could read memory it never wrote. Speed Devils' menu pictures were garbled after such a change, cause not established [record]<br>*Corrected 25 December 2026:* that change did not cause them. A 128 KB picture block no longer fitted beside the reader ([study](cdda-speed-devils-music-study.md)). |
| Movies and music together | `OPENING.SFD` and `ENDING.SFD` are large reads. Not read here |
| Soft reset | It does not repeat the pool's set-up [program]. A+B+X+Y+Start (`8C0100D6`), like the program's five other shut-downs, closes the SDK (`8C0137F0`) and leaves to the console's menu (`8C06FA78`). `8C012118` and `8C013724` are each called from one place at start-up. The exit beside the reader was not run |
| Virtual VMU | Not part of this |
| K-UI's checks | The route, sound driver and exits passed with kit D [console]. The new reader publishes every rule bit kit D did (`FFA407FF` against `FFA003FF`) [record]. The host checks repeat it |

## 6. Options

| Option | What it takes | Verdict |
|---|---|---|
| **A. Ask for less work area** | One halfword in a new reader file for this disc; one K-UI row; one launch | **Recommended.** The bound is read from the code |
| B. The 0x37000 lease | A new layout with the long map | No. Still 184,480 bytes short |
| C. A smaller vertex buffer (request 1) | A cut of 250,016 of 2,819,680 bytes | No. What a scene uses is not in the program; it needs a console measurement |
| D. A fixed home outside the pool (the B1 form) | A free place in the load area `8C2F9740`-`8C93D9A0`, below the pool. That needs a RAM-map run, then a B1 row and the long map in the B1 reader | Possible, dearer. The program uses both ends: it loads files from the bottom up [inference], and puts the movie player's work buffer at the top, ending 4 KiB below the pool (`8C010684`) [program]. How much lies free between them was not read, so it must be mapped first. The fallback if A fails |
| E. The pool grows down into the load area | Four literals (`8C013830`, `8C013840`, `8C010B00`, `8C0106DC`) | As D: the same map first |
| F. Put the row and the long map in the standard reader | It would change an accepted reader for every game | No |

## 7. Spec: reader Y and its K-UI row

### 7.1 Base

- Reader: the standard CD music reader `1897440c59f4` (SCI3, runs, the
  three fixes), `docs/evidence/cdda-run-fix/recipes/standard`, built with
  that folder's `build.sh`.
- K-UI: the build the owner runs when this starts. Today that is
  `9697e21d4a05`. Round B1 ([spec](cdda-b1-build-spec.md)) changes the same
  two files (`Makefile.vmu-native-toy-suite`,
  `src/apps/games_cdda_trials.inc`). **Start after B1 is merged,** and
  put both in one K-UI if the timing allows.

### 7.2 Commit 1, reader: the row

[`fit-row.patch`](evidence/cdda-odd-yamazaki/fit-row.patch) is the
prototype. It applies at `4bb02759` and builds [host].

- Switch `TOY_YAMAZAKI_FIT ?= 0`, 0 or 1. With 1 it needs
  `TOY_MEMORY_FIT=1` and `TOY_LONG_MAP=1`. It sets
  `KUI_NATIVE_YAMAZAKI_FIT=1` on `$(STAGE_OBJ)` only and is written to the
  build's record of switches, as `TOY_SPACE_RACE_FIT` is.
- One row in `include/kui/game_memory_fit_catalog.inc`, under that macro:

| Product, version, area | Size, CRC-32 | File offset | Before | After |
|---|---|---|---|---|
| `HDR-0050` V1.005 J | 911,140 `D6A1CBD6` | 0x002182 | `0040` | `003C` |

- It is the high half of the literal at `8C012180`. One instruction loads
  it (`8C01212C`). The literal at `8C01218C` (the count) is not touched.
- The stage checks the whole program's identity and the old halfword
  first, and writes before the game's first instruction. That code is
  accepted and does not change [code]. The edit is 5,598 bytes from the
  nearest address in the launch record, the lease at `8C013760`.
- Tests: the row in `tests/test_game_memory_fit.c` and `.py`
  (`--yamazaki`) and in `tests/test_stage_memory_fit.py`.
- Recipe `y` = the standard recipe with `TOY_LONG_MAP=1
  TOY_YAMAZAKI_FIT=1`. It is added in its own commit, which gives the
  reader its label. Then build it in a new empty folder.

### 7.3 Commit 2, K-UI: the route

In `src/apps/games_cdda_trials.inc`:

- `trial_y`: `0:/KUI/apps/games/retail-native-cdda-y.kui`, with the built
  reader's label, size and CRC.
- Yamazaki's row names `trial_y` in place of `trial_d`.
- Rogue Spear (EU) keeps `trial_d` and kit D's file. It fails for another
  reason, its launcher's hand-over, and nothing here helps it.

**Not changed:** every other row, the lease, the worker, the map format,
K-UI's 224-slot support (on by default), menus, startup, the updater.

### 7.4 Host checks

1. `check-run-fix-readers.sh`: all twelve accepted readers rebuild to
   their bytes, and B1's if it is accepted by then. Record the new
   reader-inputs hash. No Windows CE recipe reads a changed file; say so
   from `make -n`, or compare the 24.
2. Reader Y against a build with the long map alone, same label: only the
   stage differs. The five resident parts are equal.
3. The row on the owner's program: `fit_row.c` and the two tests above.
   Each other row refuses this program, and this row refuses theirs.
4. `model.sh`: four blocks, none 0, at the addresses in `model.txt`.
5. `real_route_prod.sh` over the 426 programs, before and after: no
   route, record or key changes. Yamazaki keeps its route and record too,
   and takes another file.
6. `trial_route.py` with the packaged file: Yamazaki takes Y; a missing or
   different file gives the refusal and no other reader; Rogue Spear still
   takes D.
7. A 224-slot map from the owner's card layout (107 pieces) encodes and
   reads back in Y, as the track map spec's checks did for kit D.
8. VGA: `make test-game-vga` and `tools/check_native_test_vga.py` on Y.
   Stage stack and size checks as for every reader.
9. K-UI: `python3 tools/check_gui_lines.py` first; `make verify-gui`;
   `make test-shared-game-launch`; `boot.kui` equals `runtime.kui`.

One independent read of the two commits, then one round of fixes if it
finds any.

**Stop and ask first** if an accepted reader's bytes move, if any other
program's route or record moves, or if a resident part of Y differs from
the long-map build's.

### 7.5 The console run

One ZIP by manual copy: `boot.kui`, `runtime.kui` and
`retail-native-cdda-y.kui`. It can share B1's ZIP or a later one.

- **One launch:** Yamazaki (J). CD music On, Background loading New (X),
  RAM patches Off, Virtual VMU Off.
- **No control.** The change reaches one named disc. Checks 1 and 5 show
  every other program's route, record and reader bytes unchanged. That is
  the owner's rule of 13 December.
- **Do:** let the opening movie run, then play a few minutes with music,
  into the first 3D scenes and through at least two pieces of music. Save
  the report. Do not press A+B+X+Y+Start: it leaves the game.
- **Bring back:** the video, `STREAM.TXT` and `launch-timing.txt`.

| What the owner sees | What it means | Next |
|---|---|---|
| A right picture, music, no dry rings | The fix holds | Accept the disc |
| A right picture, music with many dry rings | The boot ROM reads were not the cause | A study of the longer map's place in the cache |
| The same repeated tile | The row did not take, or the diagnosis is wrong. The stage's `MEMORY FIT: HDR-0050` line says which | If the line is there, a new diagnosis at high effort |
| Some wrong shapes in one place | A model outside the bound, or memory the game never wrote | Note the scene; compare it with CD music Off |
| K-UI refuses with a slot message | The copy is in more than 125 pieces | Copy the disc to the card again |
| A freeze with no page | Read [the lease note](lease-starves-pool.md) first | A pool-watch build |
| The reader's page | The page names the check | One diagnosis |

If A fails for a reason of memory, D is the next step. It starts with a
RAM-map run.

## 8. What stays unmeasured

- The game past its start-up: the model has no interrupts and no drive.
- The long map with SCI3 and runs on the console.
- Whether kit D's dry rings came from the boot ROM reads.
- The game's exit to the console's menu beside this reader.
- Whether the disc holds a chunk model with a negative start or point
  number.
- How much of the load area below the pool is free.
- How a movie and the music share the card.
- Rogue Spear (EU).

## 9. Model and effort

| Step | Effort | Ultracode |
|---|---|---|
| Build, both commits and the host checks | high | off |
| The independent read | high | off |
| Package, README, records | medium | off |
| Reading the console result | medium; high for a stop page or a wrong picture | off |

Opus throughout. The mechanism is one the console has accepted, so no
step needs max effort.

**Work:** about 35 lines of reader source and tests' rows, about 5 lines
of K-UI, one reader build, one K-UI build [estimate].
