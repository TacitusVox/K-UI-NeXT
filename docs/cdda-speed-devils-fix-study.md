<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Speed Devils with CD music On: the fix study

Status: **study, 8 December 2026. Host only: no build and no console run.**

**Correction, the same day: fix 5b as written here would stop the game at
boot** ([5b spec](cdda-speed-devils-5b-spec.md#what-the-reading-settles-program)).
- Channel 0 holds about 390,000 bytes plus 68 for each car skin, all
  taken at boot, not 157,696 to 179,168. This study missed five pools of
  259,280 bytes [program]. At 288,768, the game's own check refuses the
  fourth pool.
- The spec keeps 5b's idea with amounts the reading supports:
  - channel 1 asks for 256 KiB less, in all three programs;
  - channel 0 asks for 2 KiB less, in the US and Japanese programs only.
- The spec also finds:
  - every channel 1 request lies inside what the map saw, so the channel 1
    margins below stand for the cuts they name;
  - the texture buffer cannot be smaller.
- The rest of this study is left as written.

Written on the session model at max effort, not the strongest model: the
strongest model had reached its usage limit, and the owner chose not to
wait.

**What the owner asked**, 8 December 2026: "Perform the study. There has
to be a way to get this to work."
- Find a fix that lets Speed Devils run races with CD music On: US first,
  then PAL and Japanese, with numbers, margins and risks.
- Or show that there is none, and that option 4 is the answer: K-UI refuses
  CD music On for the three programs and says why.
- This is a reading of the programs and the records. Nothing was built and
  nothing was run on a console. No independent review.

Tags:
- [program]: the game's machine code, read statically;
- [code]: this repository;
- [record]: an earlier record;
- [console]: the owner's report or photo;
- [inference]: a conclusion not read or measured directly.

The programs [program]:

| Region | Product | `1ST_READ.BIN` | SHA-256 | SDK pool |
|---|---|---:|---|---|
| US | T17702N | 3,564,486 | `622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd` | `8C3763E0`–`8D000000`, 13,147,168 |
| PAL | T17702D-50 | 3,565,030 | `4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a` | `8C376600`–`8D000000`, 13,146,624 |
| JP | T17702M | 3,564,678 | `ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7` | `8C3764A0`–`8D000000`, 13,146,976 |

Addresses are the US program's unless a region is named.

Names used below:
- **D**: the lowest address the RAM-map session wrote. It is in page
  `8C37E000`–`8C37FFFF` [console].
- **Y**: the blocks held between channel 0 and the race's work area.
- **H**: the blocks held below channel 1 when the race is deepest.
- **U**: the most of channel 1 a race uses.
- **C**: a cut, in bytes, to what the game asks for.

## In short

- **There is a way** [inference]. The game asks for two fixed blocks that
  are larger than the races played needed:
  - channel 1, the race's 9 MiB: its top 256 KiB was never written
    [console];
  - channel 0, 420 KB taken at boot: its boot pieces use 157,696 to 179,168
    bytes [program, console].
  If the game asks for less, the race fits above the delivered lease. The
  lease and K-UI stay as they are.
- **Fixes 5a and 5b** are two forms of option 5 in the
  [RAM-map spec](cdda-speed-devils-ram-map.md): the game asks for less.
- **Recommended: fix 5b.** The CD music reader's stage would edit two words
  in the three exact programs before the game starts [inference: proposed]:
  - channel 0 asks for 128 KiB less (419,840 → 288,768);
  - channel 1 asks for 160 KiB less (9,437,184 → 9,273,344).
- **Its margins (US):**
  - 35,840 bytes at the pool's bottom, from the rows [console, inference];
  - at least 98,304 bytes in channel 1, from the rows [console, inference];
  - about 109,600 bytes in channel 0, from reading. This one is not
    measured [program, inference].
- **Fix 5a, channel 1 alone by 256 KiB,** rests on the two rows and the
  layout reading alone, with nothing assumed about channel 0. Its margins
  are thin: 3,072 bytes at the bottom, and 0 to about 8 KB in channel 1
  [console, inference].
- **The biggest risk.** Every margin rests on one US session of four races.
  Its cars, times of day and directions were not written down [console,
  record]. A track or mode not played that needs more than the margin stops
  at its load, as today [inference].
- **Option 4 stays the fallback.**

## Q1. What wrote `8C37E000`–`8C37FFFF`

**Answer:** the race load, most likely the texture loader's buffer
[inference, from program and console].
- **What it is.**
  - A fixed request of 128 KiB (`0x20000`), a 131,104-byte block.
  - It is cleared when taken, so every page of it is written.
  - It is given back after each texture file (`8C015740`, `8C015BB0`)
    [program].
  - Its failure print names "TEXTURE LOAD" [program].
- **Where it lands.** It is the largest block the race load takes straight
  from the pool. It lands below channel 1 and the race's other small blocks
  (table under Q2) [program, inference].
- **The arithmetic agrees.** The race's fixed blocks put that buffer's start
  at `8C38A380` − Y − H. For D's page, Y + H must be 41,888 to 50,048 bytes.
  - Reading gives Y about 33,500, mostly the boot's sound block (15,392)
    and two 8 KiB buffers (16,512).
  - That leaves H about 8 to 16.5 KB, which fits the race's small blocks
    [program, inference].
- **Not a buffer that sizes itself to what is free** [program].
  - The free-memory query (`8C0E15FE`) has seven callers.
  - Their results go to two globals beside the channel table, to a debug
    display, or to the stack.
  - None of them sets an allocation's size. Every channel size is a fixed
    word.
- **Not the intro or the menus** [program, inference].
  - To write that page, a phase must hold at least 13,107,200 bytes above
    it.
  - The intro and the menus hold about 4.6 MB in the blocks read: channel
    0, the boot blocks, the 800,032-byte mode-5 work area and the menu's
    channels 3 to 8 (3,383,488). Their temporaries read are about 1 MiB
    each.
    *Corrected 25 December 2026:* the menus hold about 12.9 MB of the 13.1
    MB pool. This page did not know the menu engine's own blocks
    ([study](cdda-speed-devils-music-study.md)).
  - The movie library's buffers and the menus' small blocks were not read.
    They would need about 7.4 MB more to reach that page.
- **Only a race holds that much.**
  - Channel 0, the race work area and channel 1 alone are 12,934,240 bytes
    [program].
  - The D-1 run, with the lease, failed as a race began to load [record].
- **One other path is not excluded** [inference].
  - The race's small blocks might be kept after a race. A menu temporary
    could then land in the hole below them.
  - Then the race itself never went as deep as D, and every margin below is
    on the safe side.
  - With the lease, such a temporary only lands elsewhere: the menus use
    under half of the pool.
    *Corrected 25 December 2026:* this is wrong too. The menus fill almost
    all of the pool ([study](cdda-speed-devils-music-study.md)).
- **Not a stack, a DMA target or an overrunning clear** [inference]. The 24
  KiB below D stayed untouched all session, and the game's own blocks
  account for D.

## Q2. The race layout

### The allocator [program]

- K&R style, the family this repository calls `DIRECT32` [code]. The
  sentinel is at `8C3026D4`; the cursor is at
  `8C3026F4`.
- A request of n bytes takes ((n + 31) / 32) + 1 units of 32 bytes. The
  header (next, size) is at the block's start, and the payload at +32.
- The search is next-fit: it starts after the cursor and takes the first
  block that is big enough.
  - An exact fit is unlinked.
  - A larger block gives its **top**.
- A free goes back in address order and merges with both neighbours.
- No caller checks for 0. The error print (`8C050B44`) is an empty routine,
  referenced 110 times.

### The game's channels [program]

The channel table ("DC_MM") is at `8C14EF1C`, 16 bytes per channel: begin,
cursor, size and used.
- **Pieces.** Each piece is handed out at the cursor and cleared.
- **Sizes.** Each is one fixed word, read twice: once for the request and
  once for the stored size.

| Channel | Size | Block | Taken | Given back |
|---|---:|---:|---|---|
| 0 | 419,840 | 419,872 | Boot | Never |
| 1 | 9,437,184 | 9,437,216 | Each race start | Each race end |
| 3 | 1,253,376 | 1,253,408 | Menu start | Menu end |
| 4–7 | 465,920 each | 465,952 each | Menu start | Menu end |
| 8 | 266,240 | 266,272 | Menu start | Menu end |

**Work areas by mode.** Each is the vertex buffer for the game's graphics
library. The mode change (`8C01D8E0`) gives the old one back first.
- Through `8C08B474`, cleared when taken:
  - modes 1 and 2: 3,077,120 bytes (block 3,077,152);
  - mode 3: 1,600,000;
  - modes 5 and 7: 800,000.
- Mode 4, the movie: 80,560, taken by the movie code (`8C01F0A4`).
- Mode 6: none.

**Scratch.** In the race states (7 and 8), the game's scratch requests
(`8C01E3C0`) are served at channel 1's cursor without moving it. That
covers the 1 MiB scratch and the sound files. If one does not fit, it
returns 0.

### Every allocation and free, in order

Case A, the favoured reading, US addresses [program, inference]:

| # | Phase | Allocation or free | Block (bytes) | Where |
|---|---|---|---:|---|
| 1 | Boot, mode 6 | Pool set up, once (guarded by `8C0D0650`) | 13,147,168 free | `8C3763E0`–`8D000000` |
| — | Boot, CD music On | The reader's lease, at the bottom, right after set-up [code] | 290,848 | `8C3763E0`–`8C3BD400` |
| 2 | Boot | Channel 0 | 419,872 | `8CF997E0`–`8D000000` |
| 3 | Boot | Kept all session: the sound block 15,392; two 8 KiB buffers 16,512; about 1,600 of small ones | about 33,500 | below channel 0 |
| 4 | Boot | Given back: the sound driver's buffer 33,344; 16 KiB buffers; each logo picture 1,048,608 | — | — |
| 5 | Boot, mode 5 | Work area | 800,032 | below the kept blocks |
| 6 | Intro, menus | Movie work area 80,608; the movie library's buffers (not read); channels 3–8, 3,383,488; the menu's small blocks (not read); a texture buffer per file, given back | — | top part of the pool |
| 7 | Menu end | Channels 3–8 given back | — | — |
| 8 | Race start | Mode-5 work area given back. The race work area (mode 1 or 2) taken | 3,077,152 | `8CCAA3C0`−Y up to `8CF997E0`−Y |
| 9 | Race start | Channel 1 | 9,437,216 | `8C3AA3A0`−Y up to `8CCAA3C0`−Y |
| 10 | Race load | Channel 1's pieces and scratch, upward from its begin | none | inside channel 1 |
| 11 | Race load | Small blocks kept for the race: sound-bank structures (`8C045F20`), a 360-byte record (`8C082F40`) and others | H | below channel 1 |
| 12 | Race load | Texture buffer, each file, given back | 131,104 | lowest: `8C38A380` − Y − H |
| 13 | Race end | Race work area given back; mode-5 work area again; channel 1 reset, then given back | — | — |

- **Race start** (`8C020980`): the mode change, then channel 1, then the
  load (`8C0609E2`).
- **Race end:** `8C020AE0`.
- **Channel 0's pieces at boot** come to 157,696 to 179,168 bytes. The low
  end is the map's floor (below); the high end is the most the boot code
  can ask for [program, console].
- **The race (state 4) itself** was not read for allocations.

### With and without the lease (US, analytic)

No allocator simulation was run. The large blocks' places follow exactly from
the rules above; the small blocks are Y and H.

| | No lease | Lease, no fix | Lease, fix 5a | Lease, fix 5b |
|---|---|---|---|---|
| Free pool before the game's first block | 13,147,168 | 12,856,320 | 12,856,320 | 12,856,320 |
| Channel 0 block starts | `8CF997E0` | `8CF997E0` | `8CF997E0` | `8CFB97E0` |
| Race work area starts | `8CCAA3C0`−Y | same | same | `8CCCA3C0`−Y |
| Channel 1 block starts | `8C3AA3A0`−Y | **fails**: short by 77,920 + Y | `8C3EA3A0`−Y | `8C3F23A0`−Y |
| Deepest block starts | page `8C37E000` [console] | — | page `8C3BE000` | page `8C3C6000` |
| Room left at the bottom at the deepest | 31,776 to 39,936 | — | 3,072 to 11,232 | 35,840 to 44,000 |

- **The lease** [code: `src/core/vmu_native_heap.c`, bottom geometry].
  - It is taken when the pool is fresh, as one exact-fit block at its
    bottom: `0x47000` bytes plus one 32-byte header, 290,848.
  - The earlier records count 290,880. That adds one header and changes
    every figure here by 32 bytes.
  - After the lease, the game's blocks land exactly where they did without
    it, until one does not fit [inference, from the allocator's rules].
- **Without a fix, channel 1 fails first** [code, program, inference].
  - It needs 9,437,216 above `8C3BD400`.
  - The D-1 record's "short by 77,952" is the same figure, with 290,880 and
    Y left out.

### Reading the rows against this layout [console, inference]

- **The race work area is cleared when taken.** So it cannot overlap the
  unwritten `8CC60000`–`8CCA0000`:
  - Y is at most 41,920;
  - channel 1 ends at or above `8CCA0000`;
  - its payload begins at or above `8C3A0000`.
  The delivery record left this open. This layout reading resolves it, as
  an inference.
- **Channel 1's top is unused.** `8CC60000` up to its end is 262,144 +
  (41,920 − Y) bytes. So **U ≤ 9,133,120 + Y**: at most 9,175,040, and
  about 9,166,600 with Y about 33,500.
  - The decoder's safe bound, 9,314,304, assumed channel 1 might begin at D.
    The block at D is the texture buffer below channel 1, not channel 1.
- **The deepest point.** Y + H = 41,888 to 50,048, as in Q1.
- **Channel 0** has used at least 157,696 bytes: its pieces reached page
  `8CFC0000`. The map does not cover the last page, so above 288,768 it
  can show nothing.
- **Case B is disfavoured.** In case B, the work area is at the bottom and
  channel 1 at the top. It fits the rows only by coincidence: menus writing
  about 3 MB above the unwritten pages, and a block held mid-pool near
  `8C66D420`.

## Q3. How much a race really uses

- **Channel 1, the four races played** [console, inference]:
  - U ≤ 9,133,120 + Y, so at least 262,144 bytes stay unused at its top;
  - that includes the scratch reads at its cursor, which the map sees as
    writes.
- **No number for one track by itself.** The map keeps one maximum over
  the whole session.
- **No bound for other races** [record, inference].
  - Race files differ by track, direction (NORMALMODE or REVERSEMODE) and
    time of day (DAY, DUSK, NIGHT).
  - Textures pass through the texture buffer to video RAM [program]. Which
    other files stay in channel 1 was not read.
  - Per-race file sums exceed 9 MiB, so file sizes cannot give U.
- **The four races** [console, record].
  - **Nevada:** folder `NEVADA`.
  - **Aspen winter:** `ASPEN1` or `ASPEN2`.
  - **Canada Autumn:** one of `CANADA1`–`CANADA3`.
  - **Hollywood:** `HOLLY1` or `HOLLY2`.
  - The display names are in the disc's dictionaries and were not
    extracted.
- **Not played** [record]: `ATKEY1`, `ATKEY2`, `MEXICO`, `NEWYORK1`,
  `NEWYORK2`, and the other Aspen, Canada and Hollywood folders.
- **Main track files** (MERGEDTRACK plus NORMALMODE) [record: the
  inventory]:
  - they run from 2,898,683 (`ASPEN2`) to 6,326,920 (`CANADA3`);
  - the Canada folders are 6,226,907 to 6,326,920;
  - `ATKEY1` is 6,170,429;
  - Nevada's are 5,085,893, plus 4,510,239 of files no other track has.
  - These are context only: how much of each stays in channel 1 is not
    known.
- **The race work area** [program]. It is cleared when taken, so the map
  sees every page written. How much a race uses cannot be read from it.
  Not measured.
- **Two-player** [program, inference].
  - Script value 228 turns on the second controller's input (`8C0A3E76`,
    `8C0B19F4`) and chooses mode 3.
  - Mode 3's work area is 1,477,120 bytes smaller, so the bottom has far
    more room.
  - Channel 1 in two-player was not measured.
- **Reverse, other cars and other times of day:** not measured.

## Q4. The routes

Margins are US, from the rows unless marked. For PAL and JP, see the next
section.

| Route | What changes | Fits? | Margins | Main risk | Cost |
|---|---|---|---|---|---|
| **5b**: channel 0 −128 KiB, channel 1 −160 KiB | Two adjacent words per program, edited by the CD music reader's stage | Yes | Bottom 35,840–44,000; channel 1 ≥ 98,304; channel 0 about 109,600 (reading) | Channel 0's use after boot is not measured | A spec, one or two commits, one round |
| **5a**: channel 1 −256 KiB | One word per program | Yes, from the rows alone | Bottom 3,072–11,232; channel 1 from 0 to about 8 KB | Thin: a race variant needing a few KB more stops at its load | As 5b |
| Cut the race work area by at least 259,072 | The mode 1 and 2 size word | Not known | Not measurable from the map | Graphics overflow in heavy scenes; how the area is split among the polygon lists was not read | A spec, a new diagnostic, a build, two rounds or more |
| Mode 3 for a one-player race | The mode choice | Yes, 1.2 MB spare | — | It halves the vertex buffer for a full-screen race; mode 3's other set-up values were not compared | Not sound without a measurement |
| Lease in the unwritten 256 KiB | Reader | No | — | 256 KiB is less than 284 KiB, and channel 1 owns it | — |
| Lease in low RAM | Reader | No | — | `8C000000`–`8C010000` is 64 KiB and already used | — |
| Lease, or its read-ahead, in sound or video RAM | A new split-lease reader | Not known | Not measured | The game owns both. The bus to sound RAM is slow, and the music's output already plays from sound RAM | A design, two new maps, many commits and rounds |
| A smaller lease alone | New reader | No | — | Room at the bottom is 31,776–39,936. The smallest designed lease is 94 KiB | — |
| Option 3 lease (about 145,000) + a 176 KiB cut | New reader, K-UI route, one word | Yes | Bottom 66,976; channel 1 ≥ 81,920 | Loading loses its read-ahead | Six to eight commits over two to four rounds [record], plus the cut |
| Home 2 small lease (94–116 KiB) + a 160 KiB cut | New reader | Yes | Bottom 76,800–99,328; channel 1 ≥ 98,304 | Designed for Sakatsuku, not built | More than option 3 |
| **Option 4**: K-UI refuses CD music On for the three programs and says why | K-UI's Games options, within the owner's 29 November exception | — | — | No CD music for Speed Devils | Spec and build at high effort; one round [record] |

Tags for the table: sizes, words and modes [program]; lease sizes [code,
record]; fits and margins [console, inference]; costs [record, inference].

Notes on the routes:
- **The cut's window, for channel 1 alone** (US) [console, program,
  inference]:
  - at least 259,072: the lease's top, `8C3BD400`, less D's page;
  - 250,912 if D sits at the top of its page;
  - at most 304,064 − Y, the unused top.
  For any Y up to 41,920, the rows back only cuts from 259,072 to 262,144.
  256 KiB is the top of that range.
- **Splitting the cut** puts part of it on channel 0 [program, inference].
  - Channel 0 is the pool's first block. A smaller channel 0 moves every
    later block up by the same amount, and costs channel 1 nothing.
  - Channel 0's pieces are taken at boot (157,696 to 179,168 bytes).
  - Pieces go to the current channel. It is 0 from boot until the first
    race start sets it to 1. Of the 23 calls that set it, only the boot's
    (`8C01DD92`) passes 0. The others pass 1, 3, 8 or 10, or restore a
    value saved earlier.
  - So channel 0 can grow only before the first race [inference]. Whether
    it does was not traced: there are 105 piece calls (`8C01E214`), plus
    those of the 8-byte variant (`8C01E2D8`).
  - Menu code that used the current channel would, after a race, write
    into the freed channel 1. The game shows no such damage with CD music
    Off, so menu code likely names its channel [inference].
- **The edit** [program]. Each word is read twice, once for the request and
  once for the stored size, so the channel stays consistent.
  - No other literal of the channel 1 size exists in any of the three
    programs.
  - The two words are next to each other in each program.
  - The stage would match each program exactly and check each word's old
    value first. The TV 60 Hz catalog matches its programs the same way
    [record: precedent].
  - With CD music Off, the game runs unedited [inference].
- **Fixed addresses** [program, inference].
  - A cut moves blocks. So code that kept a fixed address inside the pool
    would matter.
  - A scan of each program's words for addresses inside its pool found one
    that code loads: a graphics library's default vertex-buffer base
    (uncached `8CC00000`). It lies inside channel 1 with or without either
    cut.
- **If a cut is too small** [program, inference].
  - A piece or scratch request returns 0, and the game writes at address 0.
    That is the boot ROM.
  - The game stops at that race's load, as today.
  - Nothing is written into the lease, which sits below everything.
- **Not proposed:** a smaller texture buffer.
  - It would help only at the bottom.
  - How the loader uses its 128 KiB was not read.

## PAL and JP

**The same code at shifted addresses** [program]. The routines read match
one for one: the allocator, the channel table, the mode change, the race
start and end, the race load, the texture loaders, the sound start and the
menu set-up and teardown.

| | US | PAL | JP |
|---|---|---|---|
| Channel 0 size word | `8C01E198` | `8C01E338` | `8C01E178` |
| Channel 1 size word | `8C01E19C` | `8C01E33C` | `8C01E17C` |
| Channel table | `8C14EF1C` | `8C14F13C` | `8C14EF9C` |
| Channel allocator | `8C01E0C0` | `8C01E260` | `8C01E0A0` |
| Race start / end | `8C020980` / `8C020AE0` | `8C020B20` / `8C020C80` | `8C020980` / `8C020AE0` |
| Lease block | `8C3763E0`–`8C3BD400` | `8C376600`–`8C3BD620` | `8C3764A0`–`8C3BD4C0` |
| Least cut at the bottom | 259,072 | 259,616 | 259,264 |
| Fix 5a, bottom margin | 3,072 | 2,528 | 2,880 |
| Fix 5b, bottom margin | 35,840 | 35,296 | 35,648 |

- **The map was US only.** For PAL and JP, D is taken to be at the same
  address as in the US run. Their blocks are the same sizes, taken from the
  same top [inference].
- **Their pools begin 544 (PAL) and 192 (JP) bytes higher.** So they need
  that much more cut.
- **Not read:**
  - PAL's boot routine differs from the US one at its start;
  - whether PAL or JP keep other blocks.
- **The fix applies there** with the words above [inference]. PAL's 50 Hz
  picture is a separate matter ([study](pal-50hz-on-tv.md)).

## Not measured

Nothing was built or run. These are the gaps, and why each is left open.
- **One session.** Every margin rests on one US session of four races
  [console].
  - Its cars, times of day and directions were not recorded.
  - The other tracks are locked on the owner's save.
  - Reverse and two-player were not played.
- **Y and H** are bounded by the rows and estimated from reading. They were
  not measured.
- **Channel 0's use after boot** was not traced: 105 call sites and more.
  - The map covers channel 0 only up to 288,768 used.
  - Fix 5b's channel 0 margin rests on this reading alone.
- **Race-state allocations** were not read:
  - whether a race allocates while it runs (state 4);
  - whether its use of channel 1 grows with its length.
- **Whether a race's small blocks all come back at its end** was not read.
  - A leak of even a few KB per race would make the unedited game fail
    within a few races, since it keeps only 31,776–39,936 bytes spare at
    its deepest. So a leak is unlikely [inference].
- **The race work area's use** cannot be seen in the map. It was not
  measured.
- **The menus' small blocks and the movie library's buffers** were not
  read.
- **PAL's boot difference** and the PAL and JP layouts were not read.
- **Display names to folders** were not extracted.
- **Free sound RAM and video RAM** were not measured.
- **No allocator simulation.** The placements are worked out by hand. They
  are exact for the large blocks only.
- **No independent review.** Before the commit, three facts were re-read
  and match:
  - the two size words in each program (419,840 and 9,437,184, side by
    side);
  - the single `0x900000` word in each program;
  - the lease's bottom geometry (one 32-byte header) [program, code].

  The reasoning itself was not checked again.

The owner's rule is to ask before any measurement beyond the step. So these
stay open. Two would close most of them; neither is requested here.
- **A channel watch.** A map-style diagnostic reader, run with CD music Off.
  - At each disc command, it would record channel 1's begin and largest
    use, channel 0's use, and the least room at the pool's bottom, with the
    game state.
  - That gives Y, H, U and channel 0's use for each race played.
  - Cost: a spec on the strongest model at max effort; a build at high
    effort; packaging at medium; one console session of about 30 minutes.
  - The resident has no spare room, so other rows would go [record].
- **A tripwire.** The game's empty error print would show memory messages
  only.
  - A race that later outgrows a cut would then name itself instead of
    hanging.
  - Cost: a spec, a build and a round.

## Recommendation

1. **Today:** CD music Off for Speed Devils. It works [console].
2. **Next: a spec for fix 5b**, on the strongest model at max effort. It
   should:
   - try first to settle by reading whether channel 0 grows before the
     first race. If that cannot be settled, it says so, and the owner
     chooses between 5b and 5a;
   - define the stage's edit for the three exact programs, with old-value
     and SHA-256 checks, after K-UI's checks;
   - write the run sheet.
3. **Build:** one behaviour change in one commit, on high effort. The ZIP
   and the record on medium effort. The reader changes; K-UI does not
   [inference].
4. **The first console test:** US; CD music On, Background New; the four
   playable races.
   - Run each race to the finish, back to the menu, then the next.
   - Write down the car, the time of day and the direction of each.
   - Let the attract demo run once.
   - Photograph the Diagnostics first line and the stage line.
5. **The decision it answers:** with the delivered 284 KiB lease, does a
   Speed Devils race fit once the game's two fixed channels ask for 288 KiB
   less?
   - **Yes:** CD music works on the races played. Next, PAL and JP, which
     the same build would cover with the words above, at the owner's choice.
   - **It stops before any race:** most likely channel 0 grows after boot.
     Fall back to 5a.
   - **It stops at a race load:** this layout reading is wrong. CD music
     Off stays. Next is the channel watch, or option 4.
6. **Fallback:** option 4.

## Model and effort for each next step

| Step | Model and effort |
|---|---|
| The fix 5b spec, with the channel 0 reading | The strongest model at max effort: a design decision |
| The stage edit, its host test | High effort |
| The ZIP and the record | Medium effort |
| Reading the console result | The strongest model at max effort: a wrong reading costs a round |
| PAL and JP: records and the run sheet | Medium effort |
| The channel watch or the tripwire, only if the owner asks | Spec on the strongest model at max effort; build on high effort |
| Option 4, if chosen | Spec and build on high effort |

Ultracode stays off: each step asks one narrow question.

## Related

- [cdda-speed-devils-ram-map-delivery.md](cdda-speed-devils-ram-map-delivery.md):
  the rows, the owner's four races, and the open questions this study
  answers.
- [cdda-speed-devils-ram-map.md](cdda-speed-devils-ram-map.md): the map
  spec and options 2, 3 and 5.
- [cdda-d1-s-result.md](cdda-d1-s-result.md): why a race stops with the
  lease, and options 1 to 5.
- [cdda-d1-round.md](cdda-d1-round.md): round D-1.
- [cdda-background-test-100.md](cdda-background-test-100.md): a
  module-only round of the CD music reader
  (`KUI/apps/games/retail-native-cdda.kui`), the module a stage edit would
  change.
- [lease-starves-pool.md](lease-starves-pool.md): how a reader's lease
  starves a game's pool.
- [cdda-small-lease.md](cdda-small-lease.md): the small-lease design
  (homes 1 and 2) and the lease's contents.
- [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md): the precedent for
  exact-program edits.
