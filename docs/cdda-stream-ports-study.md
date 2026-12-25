<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: the eight discs with no two stream ports, and how seven can play

Written 12 December 2026 (CST), for roadmap round 4
([`cdda-finish-roadmap.md`](cdda-finish-roadmap.md), Phase 3, row 4).
**Documentation only: no source change, no delivered build, no console
run.** Nothing here is a console result unless it is tagged [console] or
[record]. The baseline is the accepted CD music reader `99d6c6eb6b93` and
K-UI `70cec325e38a`.

The eight programs and their drivers stay outside the repository. This
record holds addresses, constants, a few instruction words and SHA-256
hashes. The scripts and their outputs are in
[`evidence/cdda-stream-ports-2026-12-12/`](evidence/cdda-stream-ports-2026-12-12/README.md).
The build spec is [`cdda-stream-ports-spec.md`](cdda-stream-ports-spec.md).

Tags: **[program]** read in the game's or the driver's own code (where a
script ran that code on a host model, the sentence says so); **[code]**
read in K-UI or reader source; **[record]** an earlier record of this
repository; **[console]** seen on the owner's console; **[count]**;
**[estimate]**; **[inference]**; **[design]** proposed here, not built.

## Answer

- **Seven of the eight can have their music. The eighth was never a split
  case and should play on the reader that is on the card today.**
  [program, inference] None of this is console-proved.
- **Four lose nothing:** Boku no Tennis Jinsei, Coaster Works (E and US)
  and Jet Coaster Dream 2. Each opens 64 one-shot ports and asks for ports
  0..14, 0..7, 0..7 and 0..55. Ports 62 and 63 are opened and never asked
  for. [program]
- **Bangai-O (J, E, US) uses all 64 ports.** It can have music at the cost
  of one voice pair of 29. At most 28 new sounds start in one frame, not
  29. A sound still playing is cut by the 28th sound after it, not the
  29th. With CD music Off the game is untouched. Whether the difference
  is heard is not known. [program, inference]
- **Jet Coaster Dream (the first one) sets no split.** It runs the older
  driver, MANATEE 1.01.38, opens 8 one-shot ports and can never own the two
  pool entries the reader takes. The roadmap counted it with the others by
  inference. It can be tried today, with no build. [program, record]
- **The design:** a small per-game list in the CD music reader's stage,
  beside the memory-fit and low-keep lists. Before the game starts it
  rewrites the game's own split call from 0 MIDI voices, 64 one-shot ports
  and 0 stream ports to 0, 62 and 2. The driver and the game's library take
  that split as they take any other. The reader's existing rule then finds
  its two stream ports, channels 62 and 63. [design]
- **Cost:** the worker changes by 0 bytes; its 4,612 free bytes stay. The
  stage grows by about 1 KiB. K-UI does not change. [code, estimate]

| Disc | Driver | Split set | Ports opened | Ports asked for | With the design |
|---|---|---|---:|---|---|
| 063 Bakuretsu Muteki Bangaioh (J) T38702M | MANATEE 2.00.09 | 0/64/0 at `8C05055A` | 64 | all 64 | Music; one voice pair of 29 given up |
| 066 Bangai-O (E) T7011D-50 | MANATEE 2.00.09 | 0/64/0 at `8C0515EE` | 64 | all 64 | The same |
| 067 Bangai-O (US) T40217N | MANATEE 2.00.09 | 0/64/0 at `8C05142E` | 64 | all 64 | The same |
| 095 Boku no Tennis Jinsei (J) T41202M | MANATEE 2.00.09 | 0/64/0 at `8C013EA0` | 64 | 0..14 | Music; nothing given up |
| 160 Coaster Works (E) T44903D-50 | MANATEE 2.00.09 | 0/64/0 at `8C020BC4` | 64 | 0..7 | Music; nothing given up |
| 161 Coaster Works (US) T15128N | MANATEE 2.00.09 | 0/64/0 at `8C020668` | 64 | 0..7 | Music; nothing given up |
| 607 Jet Coaster Dream 2 (J) T41201M | MANATEE 2.00.09 | 0/64/0 at `8C026860` | 64 | 0..55 | Music; nothing given up |
| 606 Jet Coaster Dream (J) T40902M | MANATEE 1.01.38 | none | 8 | 0..7 | No change needed: expected to play today |

Every cell is [program]; the last column is [design] and [inference].

## The inputs

The `games` folder of the CD-audio bundle of 20 November 2026
([corpus record](evidence/cd-audio-corpus-2026-11-20/games.json)). Each
program is the recorded one [count: `inputs.txt`, 8 of 8].

| Disc | Version | `1ST_READ.BIN` bytes | SHA-256 | sd library text |
|---|---|---:|---|---|
| 063 | V1.003 | 559,616 | `22463e951e824e90cadc9462cdf9e3c7b2ecbc557882ee8bee588116465fa140` | `sd Ver 2.00.03 Build:Jun 29 1999 06:01:53` |
| 066 | V1.001 | 564,160 | `299282200c2558beb95a03a6ebf0834cc9f9229881f8568d2affe2ff3402a715` | the same |
| 067 | V1.001 | 564,160 | `8e0dbca43f5e68c28f77572b4c0ba9abe8717e15e1952174bb7e68bb83701459` | the same |
| 095 | V1.005 | 1,492,928 | `a029c1281c55d11cd176c3a93e64037f0769bcb43d46bc946d3151b50127ba08` | `sd for DC Ver 2.02.12 Build:Nov 02 2000 20:44:33` |
| 160 | V1.002 | 1,135,424 | `edfdc360bda334beda6786785fa1f1368b94faf369fd992676cc300ed38761ec` | `sd for DC Ver 2.02.08 Build:Jul 05 2000 06:50:22` |
| 161 | V1.002 | 1,028,672 | `3f88677f5add4044174ec05b83a348ada24fe4ceeec196bf84fb978584f42c09` | the same |
| 606 | V1.001 | 1,035,136 | `704d62778b385e71170d7698157bf7426dde8767b2088c9470a15272e54b9f65` | `sd Ver 1.00.24 Build:Jun 30 1999 03:55:27` |
| 607 | V1.003 | 2,162,400 | `461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad` | `sd for DC Ver 2.02.08 Build:Jul 05 2000 06:50:22` |

The drivers each game names and loads from its root:

| Driver | Bytes | SHA-256 | Discs |
|---|---:|---|---|
| MANATEE 2.00.09 of 1999.06.16 | 36,160 | `11c89eaa2b207c178495a2789363bcbbc15cf0d67c00557b9a2bdf4c2cf8de06` | 063, 066, 067, 095, 160, 161, 607 |
| MANATEE 1.01.38 of 1998.11.06 | 33,328 | `49e26ddf0d7e71b80de42ddcd2afc99e33477fe9a58dfe1b081de27ccc7d4fb8` | 606 |

- Each program names `MANATEE.DRV` in its own text, with its sound bank
  (`bgo.mlt` or `SOUND.MLT`). [program: `inputs.txt`]
- Seven of the discs also carry a `DPETC/MANATEE.DRV`, the browser's
  driver: another version in five of them, the same file in the two
  Coaster Works. [program: `inputs.txt`] The reports of Bangai-O (US),
  Jet Coaster Dream 2 and Coaster Works (US) name 2.00.09, the root file.
  [console] For the others the root file is taken as the one loaded.
  [inference]
- The 2.00.09 file is on 66 discs of the corpus and the 1.01.38 file on 7.
  [count: the corpus record]

## What the records say

- Bangai-O (US) was silent in Tests 84 and 88, with reason 4, detail 1:
  "the split leaves no two stream ports". The reader saw every play (7
  PLAY, 6 PAUSE in Test 88). [console: `cdda-background-test-84.md` row 6,
  `cdda-background-test-88.md` row 4]
- Jet Coaster Dream 2 was silent the same way in Test 89 (3 PLAY, 5
  PAUSE). [console: `cdda-background-test-89.md` row 10]
- Coaster Works (US) was silent the same way in Test 102 (8 PLAY, 5
  PAUSE). [console: `cdda-background-test-102.md` row 9]
- Boku no Tennis Jinsei "runs with no music: the game leaves no two stream
  ports free". [console: `cdda-b2-round-1.md`]
- Bakuretsu Muteki Bangaioh (J), Bangai-O (E), Coaster Works (E) and Jet
  Coaster Dream have not run with CD music. Test 102 counted them "by
  inference for the four not run". [record: `cdda-background-test-102.md`]
- ChuChu Rocket and Zusar Vasar carry the same 2.00.09 driver file and
  play. [console: Test 102; count: the corpus record] Under MANATEE 2 the
  music is on channels 62 and 63. [code]
- Nasubi no Heya carries the same 1.01.38 driver file. Test 88 keyed its
  music on channels 61 and 62: 1 key-on, 1.5 s of music, "nothing dropped,
  taken or lost". Its slowness is not the music: it is as slow with CD
  music Off. [console: `cdda-background-test-88.md` row 5,
  `accepted-progress.md`]

## What the reader asks of the driver

- K-UI selects the CD music reader only for CD music On, Background
  loading New and Virtual VMU Off. With CD music Off another module runs.
  [code: `src/apps/games_retail.c`]
- For MANATEE 2 the reader's output reads the driver's split word at
  sound address `0x12060` and its base word at `0x12068`. The three split
  bytes must add up to 64, with 16 stream ports at most. With fewer than
  two stream ports the answer is "proved, and no pair": reason 4, detail 1.
  [code: `src/loader/toy_cdda_output.c`, `records()`;
  `include/kui/toy_cdda_output.h`]
- With two or more, the base word must be `0x00800000 + 0x80 x (64 -
  streams)`. The pair is the top two stream ports, channels 62 and 63.
  Each is free while bit 0 of its record at `0x13800 + 0x40 x port` is
  clear. [code: the same]
- For MANATEE 1 from 1.01.37 on, the pair is channels 61 and 62: entries
  13 and 14 of the driver's pool of 16 at `0x12080`. An entry is the
  game's while its owner word is not 0. [code: the same, and the comment
  at the channel choice]
- The music's ring lies in the driver's own spare memory, `0x16000` to
  `0x17FFF` under MANATEE 2. The driver tells the game that free sound
  memory begins at `0x18000`. [code: the same]
- The output looks at the records again at every heartbeat. So a split
  that changes is seen. [code: `work()`]

## The driver: MANATEE 2.00.09 and its split

Read from the driver file and run on a host ARM7 model
([`driver-split.txt`](evidence/cdda-stream-ports-2026-12-12/driver-split.txt)).
The model ran the driver with no sound data. No port played.

- After its start-up the driver holds 48 MIDI voices, 8 one-shot ports and
  8 stream ports. [program, model run]
- The host command `0x8D` sets the split. The library puts the three counts
  in bytes 2, 3 and 4 of its command record. The driver takes the command
  within 8 timer interrupts. [program: `packing.txt`, model run]
- Given (0, 64, 0) the driver holds 0/64/0 with bases `00800000` and
  `00802000`. The reader's rule then answers reason 4, detail 1. That is
  the console's result. [program, model run; console]
- **Given (0, 62, 2) the driver holds 0/62/2 with bases `00800000` and
  `00801F00`. The reader's rule proves the pair: records `13800` and
  `13840`, channels 62 and 63, both free.** [program, model run; code]
- The script holds the reader's rule written again. The reader's own host
  test holds the same two cases on the real code. Split bytes 0, 64, 0:
  silent, reason 4, detail 1. Split bytes 0, 62, 2 with base `00801F00`:
  sounding on channels 62 and 63. It has held them since 28 November and
  passes today in its nine ways. [code: `tests/test_toy_cdda_output.c`;
  [`reader-host-test.txt`](evidence/cdda-stream-ports-2026-12-12/reader-host-test.txt)]
- The library's own (48, 8, 8) followed by (0, 62, 2), in one run, ends
  the same way. [program, model run]
- While any split command runs, the driver writes the first register of
  channel 63 once. It writes no channel register in the 882 timer
  interrupts after. It does not touch `0x16000` to `0x17FFF`. [program,
  model run]
- The driver keeps one record of `0x40` bytes a one-shot port from
  `0x12800`, and a stream port from `0x13800`: 64 records apart, whatever
  the split. [program: `driver-places.txt`]
- Three areas are named above the records, and none is indexed by a
  port: a table at `0x14000`, a ring from `0x14800` to `0x14FFF` and a
  ring from `0x15000` to `0x15FFF`, the highest. No aligned word of the
  image holds a value from `0x16000` to `0x17FFF`, and no `mov` makes
  one. So 62 one-shot ports reach no nearer to the music's ring than 8
  do. [program: `driver-places.txt`, a static reading]
- The driver's own port check is one too wide. Each of its eleven
  one-shot command routines refuses a port above the count. A port equal
  to the count passes, and its channel registers are the first stream
  port's. Under (0, 62, 2) that is port 62 and the music's first channel.
  [program: `driver-places.txt`]
- These games' commands go through their library, and the library sends
  none for port 62 or 63. It opens ports 0 to 61 only. Each library
  routine called without a handle answers `0x07000103` and stores two
  words, its error report: no command leaves for the driver. [program,
  model run: `library-run.txt`, 7 of 7]

The one channel write of a split command comes at the game's start,
before any music. If a game ran its sound start again in mid-play, the
reader's existing rule for a channel keyed off behind its back would begin
the music again. [code, inference]

## The seven programs: where the split is set

### The call

Each of the seven sets the split once, in its own sound initializer.
[program: `site-words.txt`, `start-order.txt`]

| Address | Word | Instruction |
|---|---|---|
| site | `D2xx` | `mov.l split,r2`: the library's split routine |
| site + 2 | `E540` | `mov #64,r5`: one-shot ports |
| site + 4 | `E600` | `mov #0,r6`: stream ports |
| site + 6 | `420B` | `jsr @r2` |
| site + 8 | `6463` | `mov r6,r4`, in the delay slot: MIDI voices, 0 |

- The seven sites are the "Split set" column above. The words are the
  same in all seven. [program: `site-words.txt`, 7 of 7]
- The split routine is, by its checks, the SDK's `sdSysSetSlotMax`.
  [inference for the name]
- The routine is referenced three times in each program: the game's call,
  the library's own call with (48, 8, 8), and its own name for its error
  report. The library's call lies in a routine that only the library's
  initializer calls. The game calls that initializer once, in its sound
  initializer, before its own split call. So the game's call is the last
  word on the split. [program: `site-words.txt`, 7 of 7]
- The sound initializer has one call in each program, and the split call
  lies in it. [program: `start-order.txt`, 8 of 8]
- The game does not read the split routine's answer. [program: read at
  each site; `library-run.txt`]

### The 64 opens

- After the split, each game opens 64 one-shot ports in a loop and keeps
  the 64 handles in a table of its own. It does not read the answers.
  [program: `port-bounds.txt`, `site-words.txt`]
- The open routine is the library's one-shot open, kind `SHOT`. It is
  called only in the sound initializer. No stream port and no MIDI port is
  ever opened. [program: `port-kinds.txt`, 8 of 8]
- The library refuses an open when as many one-shot ports are open as the
  split allows. It answers `0x05000001` and does not write the handle's
  cell. [program: `library-run.txt`, run on a host SH-4 model]
- The handle table lies in the data each program clears at its start. A
  refused port's handle stays 0. [program: `zero-data.txt`, 7 of 7]
- Every library routine the games' sound routines call answers
  `0x07000103` for a handle of 0. Nothing faults. [program:
  `library-run.txt`, model run]
- An error answer runs nothing of the game's. The Bangai-O library's
  error report is two stores and a return. The sd 2.02 libraries' report
  also jumps through a word of the library's state when it is not 0. The
  library clears that word at its start, and nothing else sets it. The two
  cells the report stores are read nowhere. [program: `error-report.txt`,
  7 of 7]

### The four that lose nothing

Boku no Tennis Jinsei, Coaster Works (E, US) and Jet Coaster Dream 2
share one sound wrapper: play, status, stop, stop-all, volume and pitch,
each taking a port number. [program: `port-sweep.txt`]

| Disc | Highest port as a constant | Ports that are not constants | Ports asked for |
|---|---:|---|---|
| 095 Boku no Tennis | 10 | a queue's slot, 0..14; 1 + a player's side byte, 1..2 | 0..14 |
| 160, 161 Coaster Works | 7 | a loop, 3..7; a byte clamped to 0..7 | 0..7 |
| 607 Jet Coaster Dream 2 | 7 | a loop, 10..19; a loop, 50..55; a byte clamped to 0..7 | 0..55 |

- Every port that is not a constant is bounded by instructions named in
  [`port-bounds.txt`](evidence/cdda-stream-ports-2026-12-12/port-bounds.txt):
  a compare and a branch, or a clamp. [program, 8 of 8 programs]
- Boku no Tennis: the side byte is stored as 0 or 1, by four stores, one a
  player. [program: `field-stores.txt`] Only stores through the constant
  59 were searched. If the byte were ever 61 or more, one hit sound would
  be refused; nothing would fault. [inference]
- The stop-all routine walks all 64 handles. With the design, two of them
  are 0 and are answered `0x07000103`. [program: `library-run.txt`]
- **So ports 62 and 63 are opened and never asked for. Giving them to the
  music takes nothing from the game.** [program, inference]

Run on the host model with the row's edits, each of the four: the call
asks for (0, 62, 2); ports 0..61 open; ports 62 and 63 are refused. The
wrapper's routines pass their handles on ports 0 and 61. On ports 62 and
63 every answer is `0x07000103`. [program: `library-run.txt`, 7 of 7]

### Bangai-O

The three Bangai-O programs share one sound engine of the game's own.
[program: read in the US program; `port-bounds.txt`, `port-sweep.txt`,
`library-run.txt`]

- **A rotation of 29 port pairs, ports 0..57.** A new sound goes on the
  next pair. The pair's playing port is stopped, the pair's toggle turns,
  and the sound plays on the other port. The index then steps, modulo 29.
- **A queue.** The game asks for a sound through the queue (195 calls in
  the US program). The queue drops a sound already asked for this frame or
  the last, and takes 29 new sounds a frame at most. A flush plays what
  was queued. It has one call in the program.
- **Three direct pairs, ports 58..63.** A direct call names channel 0, 1
  or 2 and plays on pair 29 + channel. Channel 2 is used at 30 call sites
  of 35; the other five pass a byte, and the routine refuses 3 and up.
- **A fade** walks all 64 handles.
- So the game uses all 64 ports. No port is idle. [program]

To free ports 62 and 63, the engine must end one pair earlier. Three
constants do that, each one instruction: [program: `site-words.txt`,
`library-run.txt`]

| Instruction, US address | As shipped | Written | Meaning |
|---|---|---|---|
| `8C051526` | `mov #29,r3` | `mov #28,r3` | new sounds a frame |
| `8C0515A8` | `add #29,r2` | `add #28,r2` | the first direct pair |
| `8C0516F0` | `mov #29,r0` | `mov #28,r0` | the rotation's length |

- Run on the host model with the six edits: the split is (0, 62, 2); 31
  sounds asked in a frame queue 28; the rotation passes ports 0..55; the
  direct channels play on 56..57, 58..59 and 60..61; the fade's two empty
  handles are answered `0x07000103`. [program: `library-run.txt`]
- With the call's three edits alone, direct channel 2 would lose every
  sound. That is why the three constants go with them. [program: the same]
- The limit goes down with the rotation. So a sound started in a frame is
  still never stopped in the same frame. [program, inference]
- The handle table is loaded in four routines only: the initializer, the
  direct routine, the flush and the fade. Those are the routines the six
  edits and the walk cover. [program: `site-words.txt`, 6 loads]
- **What the game gives up:** a sound still playing is cut by the 28th
  sound after it, not the 29th, and at most 28 new sounds start in one
  frame, not 29. Bangai-O is loud and busy. Whether a player hears the
  difference is not known. [inference]

### What else was checked

- **The reader's own patches.** The stage's discovery code, run on each
  program, lists the 25 or 26 places the reader patches or records. The
  nearest to any edit is 21,580 bytes away. [code and program:
  `sites.txt`, 7 of 7]
- **The VGA list.** Bangai-O (US) is the only one of the eight in any
  stage list: seven video edits at `0x55598` and above. The port edits
  are at `0x041430` to `0x0416F0`. They do not meet. [code:
  `include/kui/game_vga_catalog.inc`; program]
- **Identity.** Each program is named by its product, version and area in
  `IP.BIN`, its size, and the CRC-32 of the whole file. [program:
  `site-words.txt`] For Bangai-O (US) the size and CRC-32 are the ones
  the console's own report gave in Test 84. [record: the VGA list's
  comment] The other six are the bundle's files; that the card holds the
  same bytes is taken from the corpus record. [inference]
- **Other programs.** The 2.00.09 driver file is on 66 discs. A row acts
  on its own program only. A program with no row is not written to.
  [count; design]

## Jet Coaster Dream: not a split case

Read from the program and from the driver file
([`pool-order.txt`](evidence/cdda-stream-ports-2026-12-12/pool-order.txt)).
The driver was read, not run.

- The program calls no split routine. Its sound initializer opens 8
  one-shot ports, and its sounds ask for ports 0..7. [program:
  `port-bounds.txt`, `port-kinds.txt`]
- Its play routine sends the driver command 17. [program]
- In MANATEE 1.01.38, command 17 is the one-shot play. It uses one record
  of `0x58` bytes a port, eight ports. A record that is not playing takes
  the lowest free entry of the pool of 16; entry i is channel 48 + i. A
  record that plays keeps its entry. [program]
- An entry is given back when the sound is stopped, and by the driver's
  timer service when the sound has played out. [program]
- The driver's stream play uses two halves a port and can own two
  entries. The game opens no stream port. [program: `port-kinds.txt`]
- **So the game owns entries 0..7 at most. The reader takes entries 13
  and 14.** [program, inference]
- The same driver file keyed and played for Nasubi no Heya in Test 88.
  [console]

So Jet Coaster Dream is expected to play on the reader that is on the
card now. It has not been run with CD music. [inference]

## Options weighed

| Option | For | Against |
|---|---|---|
| **A. A stage list that rewrites the game's own split call** [design] | The driver's and the library's own supported setting. Worker: 0 bytes. The stage has four such lists already, with their tests. Exact identity: any other pressing runs as today | One row a pressing. A pressing not in the bundle stays silent |
| B. The reader's start-up code makes the same edits when the game's heap starts | No new list | New stop codes and proof code. It depends on the order of the game's start, which is not the same on every path in three of the programs [program: `start-order.txt`] |
| C. The worker changes the split while the game runs, as Toy Commander's two flag bytes | No stage change | Too late. The split is sent and 64 ports are opened at the start. The library would go on asking for ports the driver no longer has. Worker room |
| D. Leave the split; the reader takes one-shot ports 62 and 63 where the game never keys them | No game edit; any pressing | A new worker rule and worker room. The games' stop-all walks all 64 handles, so the driver would be told to stop the music's ports. Bangai-O has no idle port. What the driver writes for a stopped idle port was not read |
| E. Mix the music into a port the game streams | — | No game of the eight opens a stream port [program]. The reader has no mixer |
| F. Rewrite the library's split routine | One edit a library version | It would also change the library's own (48, 8, 8) call. Still one row a program |
| G. A K-UI-side patch | — | Outside the owner's scope for K-UI. The stage's lists do this already |
| H. Out of reach | — | Not needed for any of the eight |

## The choice

**Option A.** [design]

- A fifth per-game list in the CD music reader's stage, built on the
  memory-fit list's pattern: `include/kui/game_port_split.h` and its
  catalog, identified after the low-keep list, applied at the same
  handoff, behind a new switch `TOY_PORT_SPLIT` (off by default).
- Seven rows. Four have the call's three edits. The three Bangai-O rows
  have six.
- A row applies only where the product, version, area, size and CRC-32
  all match and every expected word is in place. Else nothing is written
  and the game runs as today, silent.
- The stage shows one line when a row applies: `CD MUSIC PORTS: T40217N`.
- The edits are in place before the game's first instruction. The stage
  applies its lists after the reader has put its hooks in. [code:
  `src/loader/retail_stage.S`, `native_game_vga_stage.inc`]
- Only the CD music reader's recipe turns the switch on. With CD music
  Off the game runs on another module, unedited. [code]
- The worker, the auxiliary image, both low readers and K-UI do not
  change. The delivery is the reader module alone. [design]
- Jet Coaster Dream gets no row and no change.

Two behaviour changes, in two source commits: the four that lose nothing,
then Bangai-O's voice trade. The spec proposes one reader holding both and
one console round, because each row acts on its own program only. That
departs from "one change, one comparison"; it is the owner's choice. The
spec gives the two-round order as well.

## Room and build

- Worker: 0 bytes. 4,612 bytes stay free below its stack. [code]
- Stage: about 0.75 KiB for the list with four rows, about 1.1 KiB with
  seven. The low-keep list, one row, added about 470 bytes. [estimate;
  record: `freestyle-low-keep-spec.md`] The list was not compiled.
- The stage's memory ends at `8CED5228` today. [record:
  `cdda-room-round-2-delivery.md`] The linked tests hold it below
  `8CF00000`: 175,576 bytes above. [code: `tests/test_stage_low_keep.py`;
  count] So room is not the question for the stage. Where the programs
  are placed is: the spec asks for the placement of the 426 programs at
  the old and new end.
- Build: two small source commits, one tests commit and the records. One
  Opus session at high effort. [estimate]

## The console round

In the spec, with what each result would mean. In short:

- Jet Coaster Dream first, on the reader already on the card: no build.
- The seven on the new reader. Coaster Works (US), Jet Coaster Dream 2,
  Boku no Tennis and Bangai-O (US) were silent before; that is the
  comparison. The other three are first runs.
- Three controls: ChuChu Rocket (the same driver file), POD SpeedZone and
  the PAL Toy Commander.

## Not established

- **Nothing was built and nothing ran on a console.** The stage's growth
  and its new end are estimates.
- Bakuretsu Muteki Bangaioh (J), Bangai-O (E), Coaster Works (E) and Jet
  Coaster Dream have never run with CD music.
- Jet Coaster Dream's play is an inference. The driver was read, not run.
  That the game loads its root driver, not the browser's 2.00.08, is
  taken from the file name it holds.
- Whether 28 voice pairs for 29 can be heard in Bangai-O.
- Whether the reader's key-on holds under these games' command traffic,
  Bangai-O's above all. Under ChuChu Rocket the same driver's stop of all
  sounds keys the pair off, and the reader begins the ring again; more
  than 8 such restarts in a play end that play's music. [record:
  `cdda-background-test-88.md`; code] Which driver commands these games
  send beyond play and stop was not read.
- Whether Bangai-O's music survives its loads. Test 84 saw 3 data reads
  during a play. By the reader's pickup rule a data read ends the play
  until the game's next PLAY.
- The Boku no Tennis side byte is bounded through its constant-59 stores
  only.
- The port bounds were read and pinned by instruction words. They were
  not run on every caller. The walk over all paths has the two limits its
  README names.
- The SH-4 model is not the console. It ran the library with no driver on
  the other side.
- The ARM7 model ran the driver with no bank and no sound. One-shot ports
  0..61 playing beside two stream ports the reader holds was not run.
- The reader's rule with exactly two stream ports has run on the host
  only: in the script's copy and in the reader's own host test. The same
  driver file plays for ChuChu Rocket and Zusar Vasar; which splits they
  hold was not looked up.
- The driver's port check is one too wide (above). It was read in the
  eleven one-shot commands. The driver's other commands were not read for
  the same fault. The games' library is what keeps port 62 from the
  driver, and that was run on the host model only.
- The CD volume these games set. The reader's volume rule will show it in
  the round.
- No program was checked for a test of its own code. None was seen.
- Only each disc's boot program was read. Code a game may load later
  from its disc was not in the bundle. Such code asking for port 62 or 63
  would get no sound for it; nothing would fault. [inference]
- A game that loads its boot program again, after a reset of its own,
  would run it unedited: silent again, with reason 4, detail 1. Whether
  any of the seven does was not read. The stage's other lists share
  this. [inference]
- Whether the card's copies of six of the seven programs are byte for
  byte the bundle's. A copy that differs gets no row and stays silent.
- On an RGB cable, Boku no Tennis, Coaster Works (US) and Jet Coaster
  Dream 2 reach their sound start on a path with no system start. That
  was not followed. It is the same with or without this change.
- Jet Coaster Dream's start order was not followed.
- Other discs of the corpus whose games set a split with fewer than two
  stream ports were not searched for. That is outside this step.
- `sites.c` lists the reader's driver, layout, allocator and exit places.
  It does not list the per-program rows of later rounds. None of those
  names one of these programs.
- The list's name, its switch and its line are working names.
