<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Virtual-On Oratorio Tangram, US and Japan

Written 24 December 2026 (CST). A paper study with a build spec. No
reader, K-UI or ZIP was built and nothing ran on a console. It follows
[the lease-home study](cdda-b1-lease-home-study.md),
[the RAM-map round](cdda-b1-map-round.md) and
[round B1's build spec](cdda-b1-build-spec.md).

**26 December 2026: both discs are [built](cdda-b2-build.md)** as option A,
after [the Japanese disc's map](cdda-b2-map-round.md), not run yet. Two
differences: they share their reader file with two other games
(`retail-native-cdda-b2.kui`), and the US disc's exit proof has no switch
of its own.

Tags: [code] read in this repository at `4bb02759`, or on the branch
`b1-build` where it says so; [program] read in the owner's two program
files; [host] a host run
([evidence](evidence/cdda-odd-virtual-on/README.md)); [console] the
owner's runs; [record] an earlier document; [inference]; [estimate].

## In short

- **Both discs can join round B1's form.** The reader's 284 KiB go to a
  fixed place, taken at the game's one hardware-init call at start-up.
- **Japan needs only a row.** With today's source and B1's rule pass it
  already makes a complete launch record [host].
- **The US disc needs a row and one new exit proof in K-UI.** A word of
  data looks like a branch into K-UI's hook. The pool that holds it is
  refused because of a second such word, in an earlier pool. That earlier
  pool proves by itself. With this one step added, the US disc also makes
  a complete record. Over all 426 programs no other answer moves [host].
- **Two different homes.** US: `8C1D9000`-`8C220000`, the gap between the
  program and its overlays. Japan fills that gap itself. Japan:
  `8CF77000`-`8CFBE000`, the unused end of the game's vertex buffer.
- **The weak points:** each mode's code is an overlay file that is not in
  the corpus, so I could not read it. The RAM map is one US session, and
  what was played is not recorded. Japan has no map.
- **Next step:** wait for B1's first console result. Before that, one RAM
  map of the Japanese disc, in the same sitting as the maps of
  the seven games of round B2 (branch `agent/b2-seven`), with a real match played.
- **Odds that a disc plays with CD music:** about 0.7 each if B1's form
  works, about 0.5 each today [estimate].

## 1. The programs

| | US T13004N V1.000 | Japan HDR-0040 V1.012 |
|---|---|---|
| Size, CRC-32 | 1,633,612 `C1D17DBD` | 2,346,028 `BB79F8CE` |
| File end | `8C19ED4C` | `8C24CC2C` |
| Tracks | 58, of them 54 CD audio | the same |
| K-UI today | refused | refused |
| Its SDK pool | 64 KiB at `8CCE0000`, too small for the lease | the same |

## 2. The hardware-init call

[program], the same in both unless two addresses are given (US / Japan).

| | Load / call | Literal | Target |
|---|---|---|---|
| US, start-up | `8C1701AC` / `8C1701AE` | `8C170224` | `8C04C1E8` |
| Japan, start-up | `8C21E0CC` / `8C21E0CE` | `8C21E144` | `8C06B628` |
| US, second site | `8C01931C` | `8C01939C` | the same target |
| Japan, second site | `8C022788` | `8C022808` | the same target |

- **The start-up site runs first, and once per launch.** The path is the
  entry, the start-up code (`8C01D0A0` / `8C03C4E0`), `8C16F812` /
  `8C21D732`, `8C16F540` / `8C21D460`, then the routine with the call.
- Its literal has one consumer. No word holds the literal's address. No
  BRA or BSR reaches the target.
- **The second site belongs to the SDK library that leaves the game for
  another program.** Nothing in either main program calls it: its two
  callers have no reference that code loads. An overlay could call it
  [inference]. K-UI does not hook it.
- **Soft reset (A+B+X+Y+Start) does not repeat the call.** The main
  program sets reset mode 0. That mode shuts down and returns to the
  console menu, through the exits K-UI hooks. Mode 1 would jump back and
  run the whole start-up again, and the reader would stop on its error 11
  page. The main program never sets mode 1. An overlay could, through an
  exported table at `8C0125DC` (US) [inference].
- **A mode change loads another overlay.** It does not repeat the
  hardware init.
- Before the call, the program compares 32 bytes at `0CE7D000` with a mark
  of its own. If they match, it copies 0x2400 bytes from `0CE7D020` to
  `8C010100`. On a normal start they do not match. Then it clears those
  0x2400 bytes and copies 0x200 bytes from `0CE7F420` to `8C010300`
  [program: `8C16F3A0`-`8C16F430`]. These sources are inside the reader's
  start-up window. It only reads there before the hook. It writes there
  only when it leaves: the shut-down puts 0x200 bytes back at `0CE7F420`.
- Before the call it also clears `8CCF0000`-`8CCF9F5C` (US, `8C0D2748`).
  Neither home is there.

## 3. Memory

The main program stays in memory. Each mode is one overlay file, loaded
at `8C270000` and called every frame [program]. The map is the US disc's,
19 December [console].

| Unwritten run | What it is | Use it? |
|---|---|---|
| `8C1A0000`-`8C260000`, 6 pages | US: the gap between the file end and the overlays. No address in it is named by the US program. Japan: its own program, to `8C24CC2C` | **US: yes.** Japan: no, only 141 KiB are left |
| `8C720000`-`8C8E0000`, 14 pages | Above the overlay's base. Only the overlay files decide it | No. Unread files |
| `8CC40000`-`8CCC0000`, 4 pages | The same. The graphics library's built-in default for its vertex buffer, `8CC00000`, is just below it; the game's start-up replaces that default | No |
| `8CF20000`-`8CFC0000`, 5 pages | The unused part of the graphics library's vertex buffer, `8CF00000`-`8CFBE000` | **Japan: yes.** US: a second choice |

**The US home, `8C1D9000`-`8C220000`.** It leaves 232 KiB below and 320
KiB above. Almost all of the gap lies under the end of the Japanese
program. If the overlays are the same code for both discs, they cannot
use that part at a fixed address [inference].

**The Japanese home, `8CF77000`-`8CFBE000`.** The buffer is filled from
its low end each frame. The game asks for one buffer, not two halves, and
gives one list all of it [program: `8C012EB6`, `8C02D67E`]. The mapped US
session wrote only the first page, at most 131,072 bytes. The home leaves
the list 487,424 bytes, about 3.7 times as much. A setter can move the
buffer's start lower and another can split it. The main program calls
neither [program]. If a frame ever used more, it would write over the
reader, and the game may hang with no page.

**Does the US map carry over to Japan?** Above `8C270000`, yes
[inference]. Both programs name the same fixed addresses there: overlay
`8C270000`, `8CCD8000`, pool `8CCE0000`, `8CCF0000`, `8CCFB000`,
`8CD00000`, `8CE00000`, `8CE01000`, `8CE34480`, `8CFC0000`, and the
vertex buffer's two ends. Both also name `8CC00000`, the default that
start-up replaces. The routines compared, vertex buffer included,
have the same instructions [host]. The low gap does not carry over.

**A place above the start-up window is new.** No B1 row uses one. K-UI's
own placement check passes it [host]. That check takes the window as
`8CE00000`-`8CF00000`. The linker script lets the stage's memory reach
`8CFE0000`, so the check alone does not prove the Japanese home. The
linked file does: in B1's reader the stage's memory ends at `8CED7F68`
[read in the linker map of B1's first build], and its stack starts at
`8CFF0000` and goes down, held above `8CFE0000` [code]. The home lies
between the two.
The new reader's own map must show the same (check 6). The B1 reader ends
its window for a moved stack at the start-up stage in that case [code,
`b1-build`].

## 4. Controller, stack, serial port, sound

| | US | Japan |
|---|---|---|
| Layout | yes, rule D1 [host] | yes, rule D1 [host] |
| Driver family, submit | 1, `8C04C83C` | 1, `8C06BC7C` |
| Buffers, transmit / receive | `AC190E00` / `AC1717E0` | `AC23ECE0` / `AC21F6C0` |
| Deferred controller start-up | no | no |
| Serial-port code family, vector table | 1, `8C0556B8` [host] | 1, `8C074AF8` [host] |
| Sound driver | MANATEE [record]; version not known | MANATEE, 4 June 1999 |

- **Stack:** both keep the boot program's stack at the hook. The entry and
  the start-up path do not load R15 [program]. The other code that does
  belongs to the interrupt handler, to a register dump routine, to a jump
  back, and to the leave-the-game library. So today's stack check is
  enough and TrickStyle's fix is not needed.
- **Sound:** Japan's driver file is byte for byte the one of ChuChu
  Rocket, which has played with CD music [console]. The US driver is not
  in the corpus as a file.
- **No sign of the split that made Bangai-O silent.** Bangai-O has the
  same driver file, but its own start-up set 0 MIDI voices, 64 one-shot
  and 0 stream ports ([study](cdda-stream-ports-study.md)). Virtual-On's
  sound start-up (`8C0D99DC` / `8C1807E4`) makes no such call, and no
  sound routine in either main program loads the number of the driver's
  split command, 0x8D [program].
  So the driver's default should stand [inference]. If the report still
  says "no two stream ports", the existing port-split list is the fix.
- The US driver comes out of `sound.mrg`, as the first piece loaded to
  `8CD00000` [program].

## 5. The exits

With only the submit window guarded [host]:

| | Today's pass | Rule pass | With the new proof |
|---|---|---|---|
| Japan | refused | **family 18**, `8C040A7C` `8C040AAC` `8C040ADC` | the same |
| US | refused | refused | **family 18**, `8C02163C` `8C02166C` `8C02169C` |

**What stops the US disc** [host: `islands-us.txt`]:

1. The halfword at `8C0215EC` reads as a branch into the hook window at
   `8C02169C`. It is really half of an address in the pool
   `8C0215D2`-`8C021610`.
2. K-UI proves such a pool is data if nothing outside refers into the
   middle of its words. One halfword does seem to: `8C021500` reads as a
   MOV.W of `8C0215E4`.
3. `8C021500` is itself half of an address, in the earlier pool
   `8C021500`-`8C02150C`. Nothing outside refers into that pool. **It
   proves as data with today's plain proof, on its own.**

So the "second island" is this earlier 12-byte pool. There is no circle:
the earlier pool needs nothing from the later one.

**The smallest sound rule** is a second form of the two-pool proof that
K-UI already has for MagForce Racing (US):

- At most one such MOV.W may be put aside. It must lie before the pool,
  and read half of a whole word.
- Both pools open after an RTS. The apparent instruction in each is the
  low half of an aligned word that a MOV.L loads, and the word is an even
  address inside the program.
- The earlier pool must pass the plain proof with the same windows, with
  nothing put aside, and end before the later pool's opener.

MagForce's form does not fit as it is: it puts aside a BRA, wants both
pools to open with a BRA, and allows no halfword constants.

**Count** [host: `exits-426-*.tsv`]. I ran the new pass, with no pin, on
all 426 programs, wherever every present pass refuses. I did it three
ways: the submit window alone, the pool's three windows, the exits alone.
One program changes: the US disc. The build pins it to that program's
SHA-256 anyway, as MagForce is.

## 6. Can they simply be added to B1's table?

**Japan: yes**, a table row and a route row. **US: yes, plus the new exit
proof in K-UI.** With such rows, the model makes for both: a record that
encodes and replays equal, a lease, a place clear of the reader's stage,
and no controller buffer or serial table inside it [host].

A build also needs:

- **Its own reader file.** A new row changes the reader. If the two rows
  went into B1's file, the six B1 games would get new bytes and need a
  control. A second file leaves theirs alone.
- **B1's console result first.** No fixed place has run on the CD music
  reader yet.
- Room for the tracks: 58 tracks, more with split files. The CD music
  reader has 160 slots [record]. The combined reader's 64 refused one of
  the owner's copies in the map round [record].

### Options

| Option | What it gives | Cost |
|---|---|---|
| **A. Both discs, after B1 works (recommended)** | Two discs, 54 tracks each | One reader, three commits, two launches |
| B. Japan alone | No new exit proof | Saves one commit; the US disc still waits |
| C. Put both in the build of the seven games | One K-UI and one ZIP fewer | Waits for seven maps; more to separate if it fails |
| D. The vertex buffer for both discs | One home to think about, mapped on the US disc | Gives up the safer US gap |
| E. Do it now, before B1's result | Sooner | If the form fails, both launches are lost |

If the seven games' build is ready at the same time, C is as good as A.
The commits are the same.

## 7. Before the build: one RAM map of the Japanese disc

It uses the existing map build `51494846b661`. No build is needed.

- Run HDR-0040 in the same sitting as the seven games' maps. Play a whole
  match against the computer, then open one other mode. Photo the page.
- What it answers: whether `8CF77000`-`8CFBE000` stays unwritten on the
  Japanese disc, in play.
- If that run is written: use the 5-page run's free part, or stop the
  Japanese row.
- The copy must not be split into many pieces, or K-UI refuses the map
  build (64 slots).

The US map can stand. If the owner wants to play a match on it too, that
closes the gap "what was played is not recorded".

## 8. The build spec (option A)

### Base

- Source: the round B1 build as accepted after its console result. If B1
  needed a fix, that fix is in the base.
- Reader: the B1 recipe, label its own. K-UI: the B1 K-UI's recipe.

### Commit 1, reader: two rows

`TOY_B1_ARENA=2` sets `KUI_NATIVE_B1_ARENA=2`. With 2, `b1_arena_plans[]`
in `src/core/vmu_native_heap.c` also holds these two rows. With 1 it is
B1's six, so B1's reader rebuilds to its bytes.

| Disc | Load / call | Literal | Target | Arena (0x47000) |
|---|---|---|---|---|
| T13004N | `8C1701AC` / `8C1701AE` | `8C170224` | `8C04C1E8` | `8C1D9000`-`8C220000` |
| HDR-0040 | `8C21E0CC` / `8C21E0CE` | `8C21E144` | `8C06B628` | `8CF77000`-`8CFBE000` |

Sizes are in section 1. The SHA-256 come from
[`rows.py`](evidence/cdda-odd-virtual-on/rows.py), which reads the
programs. Nothing else in the reader changes. Then build the reader and
fix its identity.

### Commit 2, K-UI: the second form of the two-pool proof

From
[`island-half.patch`](evidence/cdda-odd-virtual-on/island-half.patch),
which is a prototype, under `KUI_NATIVE_ISLAND_HALF` (GUI only, default 1,
0 withdraws it):

- `src/core/vmu_native_patch.c`: the deferral and the proof of section 5.
  The present modes keep their code.
- `src/core/vmu_native_exit.c`: a pass pinned to the US SHA-256 and size,
  family 18 only. The prototype has no pin; the build must add it.
- `src/core/vmu_native_resolution_cache.c`: on B1's arena path, after the
  rule pass refuses. Not on the pool path. Never for the deferred
  controller start-up.

The switch must be on every object that includes the two headers. The
stage does not run the exit check again for this record [code:
`replay_sdk_roles`], so the reader needs no change here.

### Commit 3, K-UI: the route

In B1's trial table: the two discs' rows (product, version, region), and
the new file `0:/KUI/apps/games/retail-native-cdda-vo.kui` with its
label, size and CRC. K-UI's build of the table has all eight rows. The
repeat key text gets a new number.

### Host checks

1. All accepted readers, and B1's, rebuild to their bytes. Record the
   reader-inputs hash.
2. The new reader against B1's, same label: only the start-up stage
   differs, and there only the table and what the table's size moves.
3. The table test and the arena-route test with both programs by path.
   Each row refuses the other seven programs.
4. The evidence's `run.sh`, with the real table and the real pass.
5. The two-pool proof: fixtures in the form of MagForce's. The good
   image passes. Each of these alone refuses: two put-aside reads; one
   that lies after the pool; one that reads across two words; an earlier
   pool that something reaches; an earlier pool that opens with a BRA; an
   odd address; another SHA-256. MagForce's own fixtures stay unchanged.
6. An arena above the start-up window: the stage's clear, the moved-stack
   window and the game's memory clear do not reach it or cross the stage.
   The stage's memory (`__retail_stage_bss_end`) ends below `8CF00000`.
   Read this in the linked reader, since no reader has used one yet.
7. All 426 programs through the production route, before and after: only
   these two move.
8. The launcher path with the packaged file; a missing or wrong file
   gives the refusal and no other reader.
9. `make test-game-vga` and the linked VGA check on the new file.
   `tools/check_gui_lines.py`, `make verify-gui`,
   `make test-shared-game-launch`; boot.kui = runtime.kui.

One independent read of the three commits follows, then one fix round if
it finds any.

### The console run

One manual-copy ZIP: `boot.kui`, `runtime.kui` and the new reader file.
Two launches, one per disc: US first. CD music On, New (X), RAM patches
Off, Virtual VMU Off. **No control:** checks 1 and 7 show every other
program's route, record and reader unchanged.

In each: the menus, one whole match with music, one other mode, then the
report (both triggers with A+B+X+Y).

| What the owner sees | What it means | Next |
|---|---|---|
| Music and play, report saved | The home holds | Accept the disc |
| K-UI refuses it | The route, or the US exit proof | The text and `launch-timing.txt` say which |
| Plays, but silent | The report names the reason, most likely the sound driver | A sound study, no memory change |
| Error 11 page | The start-up ran again: an overlay used reset mode 1 | Note what was pressed |
| Hang with no page, US | Most likely an overlay uses the gap | Try the vertex buffer home |
| Hang with no page, Japan, in a busy scene | Most likely the vertex list reached the reader | A smaller lease, which needs a design of its own |

### Stop rules

Stop and ask first if:

- B1's console round fails on the arena form;
- the Japanese map shows a write in `8CF77000`-`8CFBE000`;
- an accepted reader's bytes move, or a third program's route moves;
- either program cannot replay its record.

### What stays unmeasured

- The overlay files. They may use the US gap, call the leave-the-game
  library, or set reset mode 1.
- Modes the map sessions did not reach.
- The largest vertex list in play.
- The US sound driver's version, and the split of sound ports in play.
- Whether a write over the reader shows a page or hangs.

### Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The build and its host checks | Opus, high | off |
| The independent read | Opus, high | off |
| Package, README, records | Opus, medium | off |
| Reading the console result | Opus, medium; high for a stop page | off |

No step needs max. The proof extends one that already runs in K-UI, and
the count shows its reach.
