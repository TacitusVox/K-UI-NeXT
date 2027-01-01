<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, step A: proof of the hand-over hook (spec)

Status: **delivered on 31 December 2026 (CST); passed on the console on 1 January 2027 ([17.8](#178-console-result-1-january-2027)).** The test
on the owner's transfer file (6.4) passes. The delivered build, its checks and
where it differs from section 9 are in
[17.7](#177-the-owners-transfer-file-and-the-merge-of-the-newer-windows-ce-line-31-december-2026);
the earlier builds of 25 December are in [section 17](#17-build-record-25-december-2026).
Sections 1 to 16 are the spec as written on 11 December 2026, when nothing
was built and one existing check was run for the baseline:
`python3 tools/check_gui_lines.py`.

The owner, 11 December 2026: "Yes, write the spec for step A on Fable at
max".

Written on Fable at max effort, ultracode off, in one session with no
subagents. **No independent review was run.**

It is step A of [the layer 2 study](pack-layer2-study.md#7-proposed-steps).

Baseline:
- Source: this branch at `c2ecf5f1` (Main `2a1679b4`, documents, and the
  sound-memory reader commit `9e2427c9`).
- **This branch cannot build the owner's K-UI as it stands** [count]:
  `check_gui_lines.py` fails. The CD music line
  (`claude/hopeful-franklin-iw92h9`, head `c14b9dd0`) has 8 code commits
  this branch lacks. The build starts with that merge
  ([section 7](#7-checks-these-and-no-more)).
- The owner's K-UI: `70cec325e38a`, delivered by the CD music thread on
  11 December 2026, 07:23 CST, and seen on the owner's run that day
  [record: that line's `docs/gui-lines.json`]. This branch's copy of the
  file still names `1ea24df141e9`; the merge brings the newer record.
- The reader for the pack discs: the foreground reader with the
  sound-memory rule, build `9e2427c951f6`, 73,728 bytes, payload CRC32
  `6a38d18e`, SHA-256
  `72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78`,
  installed as `KUI/apps/games/retail-physical.kui`
  [record: [the sound-memory spec](pack-sound-memory-dma-spec.md)].
- Console state [console, 11 December]: with that reader, Background
  loading Off and CD music Off, Generator, Quake III and King of Fighters
  work. The two pack discs feel slow during play.

Tags: [read] read in the owner's files, in this session's private scratch
copy (never committed); [code] this repository's source; [count] a run in
this session; [console] an owner's console result; [record] earlier docs;
[public] a public source read in this session (the KallistiOS source under
`.deps`); [design] a choice this document makes; [inference].

## In short

- **What it is** [design]: a K-UI test build. No reader changes. The pack
  discs keep running on the reader of 11 December.
- **The hook**: in a prepared copy of one disc sector, two bytes of the
  transfer program change, so its first instruction jumps to a small
  **stub** behind it. The stub reads 32 **spare sectors** through K-UI's
  reader, compares every byte, and then lets the transfer program run as
  on the original disc.
- **K-UI never writes to a game image.** The prepared sectors live in one
  small file of K-UI's own on the card, and the disc map points at it.
- **It is off unless a file on the card asks for it** [design]. With no
  such file, K-UI does what it does today, for every disc.
- **How the owner sees the result**: in **stop mode** the stub ends on the
  reader's own stop page, with three numbers of its choosing. That page is
  proven on the console [console: Generator, round 0]. In **pass mode**
  the screen flashes green for about half a second and the game goes on.
  Whether that flash is visible is not established.
- **One console round in two parts**: stop mode on Quake III and
  Generator, then pass mode on both, with King of Fighters as the
  ordinary game.
- **What it answers**: points 1, 3 and 6 of
  [the study](pack-layer2-study.md#6-not-established). It also counts the
  free space on the owner's two images, which step B needs.
- **Not built, not measured**: the stub is not written. Its size, the
  time the preparation adds to a launch, and the free space on the
  owner's images are estimates or unknown
  ([section 13](#13-not-established-not-measured)).
- **Three things found while writing** that the build must know:
  the K-UI lines check fails on this branch (merge first); the owner's
  K-UI is now `70cec325e38a`; and the launcher shuts down less than the
  study said ([section 15](#15-corrections-to-earlier-records)).

## 1. What the round answers

| Question (the study's point) | How the round answers it |
|---|---|
| Does the tail of the transfer block survive in memory? (section 2 of the study) | The stub lies in that tail. If it runs, the tail survived |
| Do disc reads work at the hand-over moment? (point 1) | The stub makes two reads there and compares 65,536 bytes |
| Are there spare sectors on a real image? (point 3) | K-UI finds them on the owner's images or says why not, and records the largest free run |
| Does the map change need no reader change? (point 6) | The reader of 11 December serves the prepared sectors, for the image kinds the owner's two discs have |
| Is the hook harmless? | In pass mode both games must start and play as on 11 December |

It does **not** answer: anything about a full reader inside a game
(points 2, 4, 5 and 7; step B); the other 36 discs (point 8); the
slowness.

## 2. Facts the design rests on

### 2.1 The transfer code [read]

`GINXFER.BIN` is 8,436 bytes: an 8,192-byte header and 244 bytes of code
at file offset `2000h`. SHA-256
`fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3`, the
same on Quake III, Smash Pack and Generator [record]. The file's fifth
disc sector holds the code and then 1,804 bytes the file does not own.

Read again for this spec, instruction by instruction:

- The first two instructions are `bsr .+4` and `nop` (bytes
  `00 B0 09 00`). Their only effect is to put the address of code offset 4
  into PR. The code finds itself from that value.
- **No register is read before the code writes it, except PR.** It loads
  r0 to r9 before use, uses no stack, and sets every register again at
  the end.
- It copies `header[20]` sectors from `header[16]` to `8C010000`, word by
  word, through the cached view of memory.
- It then looks through the copied program for a context block and copies
  the first `header[12]` bytes of its own file into it. `header[12]` is
  `2000h`, so only the header is copied, never the code or the tail.
- It ends with `rte` to `AC010000`, with a new SR, stack, VBR and GBR.

So a stub may use every register, on two conditions: it enters the code
at offset 4 with PR holding that same address, and SR is as it was.

### 2.2 The launcher's routine [read: Quake III only]

Read in Quake III's `1ST_READ.BIN` (`8C01068A..8C0109DC`):

1. It sets the interrupt mask to 15 and leaves the block bit as it was.
2. It makes a call with the arguments `2, 8CFF0000, 400h, 8CFE0000`,
   retried up to 8 times. By its shape this starts the disc file system
   with its work areas there [inference]. That is why the staging area
   ends at `8CFE0000`.
3. It opens the next program and the transfer file, and reads both **in
   whole sectors**: the transfer file at
   `(8CFE0000 - its size)` rounded down to 64 KiB, which is `8CFD0000`;
   the program below it.
4. It closes both and calls the file system's finish function.
5. It checks the header's magic, version, id and `header[12] >= 2000h`,
   and fills the header's fields. No checksum of the code was seen.
6. It stores the folder name and first audio track at
   `8C0080F0..8C0080FD`.
7. It calls the code at `8CFD2000` with its own stack.

Two consequences:
- **The launcher's own reads of both files already run with interrupts
  masked, through K-UI's reader, and worked on 11 December** [console].
  The stub's reads differ in two ways only: they come after the file
  system's finish call, and they call the disc entry directly.
- The transfer file's path can come from `GINSU.INI`
  (`Ginsu.XferExecutable`); Quake III's and Generator's launchers hold
  that key [read: strings]. A disc could carry a second copy outside the
  root.

Generator's and Smash Pack's launchers hold the same constants and
strings [read], but their routines were not read in full. Whether they
read whole sectors and check no checksum is **not established**; the
round shows it for Generator.

### 2.3 K-UI's reader at that moment [code]

The reader on the card is `src/loader/retail_async.c` built as the
foreground reader. What the stub relies on:

- **The entry** (`.Lgd_common`, `src/loader/retail_resident.S`): the
  address is read from `8C0000BC`; r7 is the function, r4 and r5 its
  arguments, r6 is 0. The reader pushes 36 bytes on the caller's stack,
  runs on its own stack with interrupts blocked, and restores the caller's
  SR, PR and r8 to r14.
- **INIT** (function 3) clears any command still owned and sets
  2,048-byte sectors (`reset()`, `src/core/retail_gd.c`). A program's own
  disc library calls it at start-up too.
- **A request made while an earlier command is still owned returns 0 and
  shows no page** (`request()`). So the stub calls INIT first.
- **A read** (command 17): the four parameters are the sector as a FAD
  (LBA + 150), the count, the destination and 0. The destination must be
  in `8C008000..8D000000` and 32-byte aligned. The request returns a
  token. The bytes then arrive during later EXEC (2) and CHECK (1) calls
  (`kui_retail_async_call`). CHECK returns 1 while the read runs, 2 when
  it is complete, and a negative value when it failed.
- **How the bytes are written**: for each piece the reader first writes
  back and drops the cache lines of the destination, then stores through
  the uncached view (`map_guest`, `purge`, `write_out`). Nothing stale is
  left in the cache.
- **The card is released after each completed command**
  (`native_foreground_complete`) and opened again for the next.

### 2.4 The reader's stop page as a display [code, console]

When a request is refused, the reader shows a page and stops
(`native_reader_report`, `src/loader/retail_resident.c`). For this reader
family it reads:

```
GD STOP
FN CMD          <function> <command>
LBA COUNT DEST  <p0 - 150> <p1> <p2>
```

For a read command the three values are taken from the request's
parameters **before** they are checked [code: `request()`], and a read
whose fourth parameter is not 0 is always refused. So a caller can put
three 32-bit values on the screen with one refused request.

The page and its two rows were seen on the console with round 0's reader
[console: Generator, `0003879C 0000000A 00900000`]. The reader of
11 December is the same source with another memory placement; its makefile
chain does not set the switch that drops the two rows [code]. Its page
itself was never shown on the console (it had no stop).

### 2.5 The disc map [code]

- A track's file is described by extents: file block, card block, count,
  in 512-byte blocks (`include/kui/retail_image.h`). The reader finds the
  extent for a block by search (`locate()`, `src/core/retail_cursor.c`).
  **An extent may be split; no reader code depends on how many pieces a
  file has.**
- The rules a map must meet (`kui_retail_manifest_validate`): each
  track's extents follow each other from file block 0 and cover the file
  exactly; every card range is inside the partition; no two extents
  overlap on the card.
- This reader takes a map of at most 64 slots (tracks plus extents), read
  from its capability record (`foreground_slots`).
- Raw 2,352-byte sectors: the reader checks the 12 sync bytes and the
  mode byte, and copies the 2,048 data bytes. **It checks no EDC or ECC**
  [code: `header_byte()`].

## 3. The prepared sector and the stub [design]

### 3.1 Layout

The prepared copy of the transfer file's fifth sector (2,048 data bytes):

| Offset | Content |
|---|---|
| `000h..0F4h` | The image's own 244 code bytes, with bytes 0 and 1 changed from `00 B0` to `7E A0`: a branch to offset `100h`. Bytes 2 and 3 (`nop`) stay and run as the branch's delay slot |
| `0F4h..100h` | Zero |
| `100h..` | The stub: a branch over its parameter block, the block, then code and constants. At most 1,536 bytes |
| `700h..710h` | Scratch: the four request parameters |
| `710h..720h` | Scratch: the four status words |
| `720h..800h` | The stub's stack, 224 bytes, growing down from the end of the sector |

`header[12]` is not changed: it is also the size of the context copy.

**K-UI holds no byte of the game's code.** The 244 bytes are read from
the image at launch. K-UI knows the file's SHA-256 and the two bytes it
changes.

### 3.2 The parameter block

Eight little-endian words at offset `104h`, filled by K-UI:

| Word | Content |
|---|---|
| 0 | The bytes `KPH1` |
| 1 | FAD of the first spare sector |
| 2 | Number of spare sectors, N (32) |
| 3 | Pattern seed |
| 4 | Flags. Bit 0: stop after a pass |
| 5 | Flash delay count. 0: no flash |
| 6 | Rounds of EXEC and CHECK allowed for one read |
| 7 | 0 |

**The pattern**: word `w` of the spare run (`w` from 0, 512 words a
sector) is `seed + w * 9E3779B1h`, modulo 2^32. Every word of the run is
different, so a wrong sector, a shifted sector and a wrong byte all show.
The seed is `4B504831h + FAD`.

K-UI sets the flash delay count to `02000000h` and the rounds to
`00010000h`. The first is about half a second by instruction count
[inference; not measured]. The host tests pass small values.

### 3.3 What the stub does

1. Keep the entry SR. Set the interrupt mask to 15; change no other SR
   bit.
2. Find the sector's own address in memory from the program counter
   (`base`). The file's header is at `base - 2000h`. Set the stack to
   `base + 800h`.
3. Check the parameter block's first word. Wrong: fail 01.
4. `n` = the smaller of N and `header[20]`. The test must fit inside what
   the transfer's copy will overwrite. If `n` is 0, go to step 8.
5. If `header[16]` is below `8C010000 + n * 2048`, the staged program
   lies where the test would read: fail 06. The same if the transfer file
   itself (`base - 2000h`) lies below that address.
6. INIT (r7 = 3, r4 = r5 = 0). Then read sector 0 of the run to
   `8C010000`, and, if `n > 1`, sectors 1 to `n - 1` to `8C010800`
   ([3.4](#34-the-disc-calls)).
7. Compare `n * 512` words at `8C010000` with the pattern. First
   difference: fail 05.
8. If the stop flag is set: show the pass page and stop
   ([3.5](#35-signals)).
9. Otherwise flash: keep the border colour (`A05F8040`) and the video
   configuration (`A05F80E8`); write green (`0000FF00h`) and set the blank
   bit (bit 3); count the delay down; write both values back.
10. Restore the entry SR. Put `base + 4` in PR and jump to `base + 4`.
    The transfer code runs from its second instruction, as after its own
    first one.

### 3.4 The disc calls

One call: load the entry from `8C0000BC`, r6 = 0, r7 = function, call it.

One read of `count` sectors from `fad` to `dest`:

1. Write `fad, count, dest, 0` to the scratch at `700h`.
2. REQUEST (r7 = 0, r4 = 17, r5 = the scratch). A result of 0 or less:
   fail 02. Otherwise it is the token.
3. Up to the allowed number of rounds: EXEC (r7 = 2), then CHECK (r7 = 1,
   r4 = the token, r5 = the status scratch at `710h`). Result 2: done.
   Result 1: again. Anything else: fail 03.
4. Rounds used up: fail 04.

Two reads, so that a second request after a completed one is proved too:
step B's code will make several.

### 3.5 Signals

**The page.** The stub calls INIT, then makes a read request (command 17)
whose fourth parameter is 1 and whose first three are chosen. The reader
shows its page ([2.4](#24-the-readers-stop-page-as-a-display-code-console))
and never returns:

```
GD STOP
FN CMD          00000000 00000011
LBA COUNT DEST  bbbbccnn dddddddd eeeeeeee
```

- `bbbb`: the high half of `base` (expected `8CFD`).
- `cc`: the code. `nn`: `n`, the sectors the test covers (`20` for 32).
- The reader shows the first parameter less 150, so the stub adds 150 to
  it.

| `cc` | Meaning | `dddddddd` | `eeeeeeee` |
|---|---|---|---|
| `00` | Pass. Shown in stop mode only | `header[20]`: sectors of the program about to start | `header[16]`: where the launcher staged it |
| `01` | The parameter block is not there: the tail is not what K-UI wrote | The word found | 0 |
| `02` | A request was not accepted, and the reader showed no page | The result | 1 or 2: which read |
| `03` | A read ended as failed | CHECK's result | Status word 1 |
| `04` | A read did not finish in the allowed rounds | CHECK's last result | Status word 2 (bytes so far) |
| `05` | Bytes differ | Byte offset of the first wrong word | The word found |
| `06` | The staged program lies where the test would read | `header[16]` | `header[20]` |

The pass page's two details tell which program was about to start and
where it was staged. Step B needs both for Generator.

**A page from the reader itself.** If the reader refuses one of the two
real reads, or the card read fails, the reader shows its own page. It is
told apart by its values: a small LBA (the spare sector), and `8C010000`
or `8C010800` as DEST.

**If the page call returns** (it should not): the stub writes a border
colour, sets the blank bit and loops for ever. Green after a pass, red
(`00FF0000h`) after a failure.

### 3.6 What the stub changes, and why the hand-over is the same

| Changed | Why it does not matter |
|---|---|
| r0 to r15, PR | The transfer code reads none of them before writing it, except PR, which the stub sets as the replaced instruction would [read] |
| SR | Restored before the jump |
| `8C010000..8C010000 + n*2048` | The transfer's copy overwrites all of it: `n` is at most `header[20]` |
| The cache lines of that area | The reader drops them and writes uncached [code]; the stub's compare loads them; the copy then stores the same lines, as without the hook [inference; not run on hardware] |
| The scratch and stack in the tail | Dead memory in the staging area. The context copy takes only the header |
| The reader's state | One INIT. The next program's disc library does its own |
| Two video registers | Written back. Pass mode only |
| Time | The two reads, the compare, and the flash's half second |

Not touched: the other register bank, MACH, MACL, GBR, VBR, the FPU, and
any memory outside the rows above.

The launcher's own memory at `8C010000` is overwritten by the test before
the copy overwrites it. Nothing returns to the launcher: the transfer code
never does, and a failing stub stops.

### 3.7 Rules for the code

- Hand-written SH-4 assembly, one source file. Position-independent: no
  address of its own is a constant. The object has no relocations.
- It runs wherever the launcher staged the file. It must not depend on
  `8CFD0000`, nor on `base` being 64 KiB aligned (only the page's `bbbb`
  reads better if it is).
- Integer instructions only. No FPU, no multiply (MACH and MACL stay
  untouched), no change of register bank, no `rte`.
- Its stack use plus the reader's 36 bytes must leave at least half of
  the 224 bytes free. The build records the figure.
- The code and constants must end at or before offset `700h`. The build
  fails otherwise.

## 4. K-UI's preparation [design]

### 4.1 The switch and the conditions

Two file names on the card:

- `KUI/apps/games/pack-hook-stop.txt`: stop mode.
- `KUI/apps/games/pack-hook-pass.txt`: pass mode.

K-UI looks for them only when the launch uses **foreground control**:
Virtual VMU Off, Background loading Off, CD music Off, a native GD image,
and the Standard module on the card is a foreground reader
(`foreground_control`, `src/apps/games_retail.c`). Any other launch gets
nothing new, not even the lookup.

Their content is not read. If both exist, stop mode. **If neither exists,
none of the code below runs**: no extra disc read, no log line, the same
map and the same launch report as today.

With a switch file, the hook is prepared when both of these hold:

1. The module's capability flags word is 0 (not a Smash CE child's
   reader), and the launch is not a Smash launch (`smash_native`,
   `smash_native_menu`, `smash_collection` all false).
2. The disc's root holds a file named `GINXFER.BIN`.

Otherwise K-UI logs one line saying which condition failed and launches
as today.

### 4.2 The transfer file

- K-UI walks the whole directory tree
  ([4.3](#43-spare-sectors)) and collects every file named `GINXFER.BIN`.
  Names are compared as `kui_game_metadata_find` compares them: without
  the version suffix, ignoring case.
- A copy is **hooked** if it is 8,436 bytes and its SHA-256 is the known
  one. Another copy is logged and left alone.
- If the root copy is not the known file, or more than 4 copies would be
  hooked: no hook.
- For each hooked copy the sector to replace is its fifth (its LBA + 4).

### 4.3 Spare sectors

**The walk.** A new function reads the volume the way the game's file
system would and marks every sector in use:

- the first 16 sectors of the session;
- the volume descriptors up to the terminator;
- the path tables each descriptor names;
- every directory, from the root of each primary and supplementary
  descriptor;
- every file, rounded up to whole sectors.

It gives up, and K-UI launches without the hook, on anything it does not
fully understand: a record with an extended attribute or an interleave; a
malformed record; a directory over 256 KiB; more than 1,024 directories or
8,192 records; more than 8 levels; an extent outside the image's data
tracks.

**The free runs.** A free run is a stretch of sectors not marked in use,
inside one mapped data track of the session K-UI boots, whose sectors are
mode 1 (2,048 bytes, or raw with a 16-byte header), at least 16 sectors
from either end of the track.

**The choice.** K-UI takes the largest free runs first, up to four. From
the middle of a run it takes 64 sectors: 16 guard sectors, the N = 32
spare sectors, 16 guard sectors. It reads all 64 from the image.
**Every one must read cleanly and hold only zero bytes.** The first run
that passes is used. None passes: no hook.

K-UI records the length and place of the largest free run whether or not
the hook is applied. That number is step B's input.

Why zero is required: a sector no file owns could still be data a game
reads by number. None is known. A zero sector is padding.

### 4.4 The hook file

One file of K-UI's own, `KUI/apps/games/pack-hook-session.bin`, written
again at each hooked launch. Its name follows the rule for generated files
beside the loaders: update packages treat `*-session.bin` as the owner's
data, never as software.

- It holds one **run** per replaced stretch of a track file: one for each
  hooked copy's sector, one for the 32 spare sectors.
- A run is whole 512-byte blocks: all the blocks of the track file that
  the replaced sectors touch. For a 2,048-byte track at a whole-block
  offset that is 4 blocks a sector. For raw sectors, and for a track that
  starts at an odd offset, the first and last block also hold bytes of the
  neighbouring sectors.
- **Each run starts as a copy of the image's own blocks.** K-UI then
  replaces only the 2,048 data bytes of each replaced sector. Sync, header
  and the neighbours' bytes stay as they are in the image. The EDC and ECC
  of a replaced raw sector become stale; the readers check neither
  [code].
- At most about 175 blocks (90 KiB).
- It is written with the care of the Smash menu's capsule file
  (`src/apps/smash_menu_capsule_file_prepare.inc`, which is not edited):
  created, expanded as one contiguous piece, its place read from the
  allocation table, written, synced, opened again and read back.
- Its card blocks must not touch any extent of the map.

It contains a copy of the game's 244 code bytes and, for raw images, some
neighbouring bytes. It stays on the owner's card. It is never asked for
and never part of a package.

### 4.5 The map change

For each run, the track's extents are rewritten so that the run's file
blocks point at the hook file. An extent that contains the run becomes up
to three: before, the run, after. That is at most 2 more slots a run.

- The change is made on a copy of the map. The copy must pass the
  production check (`kui_retail_manifest_validate`) and the foreground
  rule (`kui_native_foreground_manifest_valid`), within the module's
  `foreground_slots`.
- A run that would touch a track's first or last file block, the boot
  file's sectors, or the first 16 sectors of the session is refused.
- **Too many slots: no hook.** The mapping capacity and the rule that
  drops audio files to fit are not changed.

### 4.6 The check before launch

With the new map, K-UI reads back from the card, block by block, through
the production image reader (`kui_retail_image_read`):

- every replaced sector: it must be the prepared bytes;
- the sector before and the sector after each run: they must be the bytes
  read from the image earlier.

Only then does the new map replace the old one. **Any failure anywhere in
section 4 leaves the launch exactly as it is today**, with one log line
giving the reason.

### 4.7 What is recorded

Log lines, all starting `Pack hook:`: the switch found; the root file's
LBA and whether it is the known file; directories and records walked;
copies found and hooked; the largest free run (length, LBA, track, sector
size); the spare sectors chosen; the hook file's blocks and card block;
slots before and after; `applied (stop)` or `applied (pass)` with the
milliseconds the preparation took; or `not applied:` and the reason.

The launch report (`last-launch-a.txt`, `last-launch-b.txt`) keeps its
format. Only its reader text changes, and only with a switch file on a
disc that has the transfer file:

- applied: `Standard, hook stop: files 1, spare 123456+32, free 400000`
  (or `hook pass`): copies hooked, first spare LBA and count, largest free
  run;
- not applied: `Standard, hook off: <reason>`.

The text stays under the report's 64-byte limit. The report already names
K-UI's build and the module's build and CRC [code].

### 4.8 Where it sits in the launch

In `prepare_source` (`src/apps/games_retail.c`):

- The reading part (root lookup, walk, choice, zero check, building the
  runs in memory) goes after the line "Foreground control selected",
  while the image reader is open.
- The writing part (hook file, map copy, check, swap) goes where the
  Smash menu capsule is prepared today: after
  `kui_native_session_prepare` and before the map is encoded.

All arithmetic and every decision is in a new core module that the host
can test. The part in `games_retail.c` only reads sectors, reads and
writes files, and logs. It honours the launch's cancel like the steps
around it, and frees what it holds on every way out.

The hook file of an earlier launch is left on the card when a launch
does not use the hook.

## 5. Source layout

| File | Content |
|---|---|
| `include/kui/pack_hook.h`, `src/core/pack_hook.c` | The walk, the free-run choice, the prepared sector, the pattern, the runs, the map change. No file system calls: it works through callbacks (read a disc sector, read track-file blocks, publish the hook file, read card blocks). Linked into K-UI only |
| `src/apps/pack_hook_stub.S` | The stub's source |
| `src/apps/pack_hook_stub.inc` | The stub's bytes as a C array, made from the source by `tools/make_pack_hook_stub.py`. Committed, so K-UI's build needs no new assembly rule and the host tests run the same bytes. A test makes it again and compares |
| `src/apps/games_pack_hook.inc` | The callbacks and the two calls of 4.8, included by `games_retail.c` |
| `tests/test_pack_hook.c`, `tests/test_pack_hook_stub.py`, `tests/test_pack_hook_original.py` | Section 6 |
| `tests/sh4_mini.py` | Two instructions added (section 6.3). Tests only |
| `Makefile`, `Makefile.dc` | A `test-pack-hook` target, part of `test`; the new object and dependencies for K-UI |
| `docs/gui-lines.json` | This branch added to `lines` (rule 5 of [gui-lines.md](gui-lines.md)) |

`src/core/retail_image.c` and every other file a reader is built from stay
as they are.

## 6. Host tests

Authored data only. **No byte of a game is in a test or in the
repository.** Where a test needs the transfer code's shape, it uses 244
authored bytes that start with the same two instructions.

### 6.1 The walk and the free runs (`tests/test_pack_hook.c`)

Small volumes built by the test:

| Case | Must hold |
|---|---|
| Root only, the transfer file in it, one large free run | Every sector of every file, directory, descriptor and path table is marked; the run found is the hand-computed one |
| Three directory levels, a second copy in a subdirectory, a directory of several sectors, an empty file, a file ending exactly on a sector | The same; both copies found |
| A supplementary descriptor with its own tree | Its directories and path tables are marked |
| Each thing the walk gives up on (4.3), and a directory that names its own parent as a child | "No hook", no crash, within the limits |
| Runs at a track's edge, a run crossing two tracks, an audio track, a mode 2 track | Guards kept; the run is cut at the track; only mode 1 data tracks count |
| The largest run is not zero, the next is | The second is chosen; the first is still reported as largest |
| A window with one sector that does not read | The run is skipped |

### 6.2 The sector, the runs and the map (`tests/test_pack_hook.c`)

| Case | Must hold |
|---|---|
| The prepared sector | Bytes 0 and 1 changed, 2 to `0F3h` as given, zero to `100h`, the stub, the parameter block, zero elsewhere. A stub over 1,536 bytes is refused |
| The pattern | Matches a second, independent computation |
| A 2,048-byte track; one starting at an odd file offset; a raw 2,352-byte track | After the map change the production check passes. Read through the production image reader from an in-memory card, **every sector of the track** is either the prepared bytes (replaced sectors) or the original bytes (all others) |
| A run inside one extent; at an extent's start; at its end; across two extents; two runs in one track; runs in two tracks | Slot counts as computed by hand; later tracks keep their file offsets |
| One slot too many | Refused; the map is byte for byte unchanged |
| The whole preparation through the callbacks, on an authored image | Applied; then each failure in turn (no free run, publish fails, read-back differs, map full): not applied, the map unchanged |

### 6.3 The stub as assembled (`tests/test_pack_hook_stub.py`)

The committed bytes run in `tests/sh4_mini.py`. The interpreter gets
`stc sr` and `ldc sr` (and whatever else of the stub's few instruction
kinds it lacks; the commit lists them). A Python model stands at
`8C0000BC` and follows the reader's rules of 2.3 and 2.4: INIT, the
request checks, the token, bytes arriving over several rounds, the three
page values.

| Case | Must hold |
|---|---|
| Pass mode | Calls in order: INIT; REQUEST(17, FAD, 1, `8C010000`); rounds; REQUEST(17, FAD+1, 31, `8C010800`); rounds. Ends at `base + 4` with PR = `base + 4` and SR as at entry. The two video registers were written and written back. No memory changed outside the test area and the tail's scratch and stack |
| Stop mode | Ends in the model's page with `bbbb 00 20`, `header[20]`, `header[16]` |
| `header[20]` of 0, 1, 5, 32 and 1,000 | `n` is 0, 1, 5, 32, 32; with 0 no read is made |
| Each of codes 01 to 06, by a fault in the model or the data | The page values of 3.5 |
| The model refuses a real read | The model's own page, as the reader would show |
| The page call returns | The colour and the endless loop |
| The same at a second load address, not 64 KiB aligned | The same results |
| The object | No relocations. Code and constants end before `700h`. Deepest stack recorded |

It checks the code as assembled. It does not check the Dreamcast.

### 6.4 The owner's transfer file (`tests/test_pack_hook_original.py`)

The check AGENTS.md asks for when the original is at hand. The file's
path comes from an environment variable; without it the test says so and
is skipped. The file must have the recorded SHA-256.

In the interpreter, at `8CFD0000`, with an authored "next program" that
holds one authored context block, and the header filled as a launcher
fills it:

- run the original file to code offset `7Ch` (the copy and the context
  search are done there);
- run the prepared sector K-UI's code makes from it, with the stub and
  the model, to the same place.

Must hold: memory at `8C010000` over the program's length is the same in
both runs, and equals the authored program with the header copied into
its block; r1 to r9 and PR are the same in both.

The file is this session's private copy of the owner's upload. If the
build session no longer has it, the build asks the owner for one of the
three ZIPs again. It is never committed.

**Not run on the host:** a launcher's routine. No harness can run it. The
console round is its test.

## 7. Checks (these and no more)

1. Merge `origin/claude/hopeful-franklin-iw92h9` into this branch. Then
   `python3 tools/check_gui_lines.py` from the clean checkout must pass.
   Follow rule 1 of [gui-lines.md](gui-lines.md): rebuild each line's
   delivered modules from the merge and compare their bytes, and run the
   lines' K-UI tests. For this line that module is the reader of
   11 December. **If a module built from the merge differs from its
   delivered bytes, stop and report**: another line changed a source it
   shares, and that must be understood before a K-UI is delivered.
2. `make test-pack-hook` (6.1 to 6.3), and 6.4 with the owner's file.
3. `make test` once, at the last code commit. For a target that fails,
   run that target alone at the merge commit. If it fails there too, it
   is named in the record, not repaired.
4. `python3 tools/stage_distribution.py --print-reader-inputs`: the value
   must be the one in `config/distribution.json`. No reader input may
   change.
5. Build K-UI by the recipe of gui-lines.md
   (`bash tools/build_distribution_gui.sh --candidate`, then
   `tools/runtime_package.py build ... --build-id <HEAD, 12 hex>`).
   Record its size next to the size of the same build without the hook
   commits.
6. The reader for the ZIP: build `Makefile.native-foreground-wave` at
   commit `9e2427c9` in a scratch checkout. Its SHA-256 must be
   `72c1e170...c57b78`. Run `foreground-launch-route-tests` on that file:
   the production route still picks it at `retail-physical.kui`.
7. Read the wiring in `games_retail.c` once more against 4.1: with no
   switch file, no new code path runs. K-UI's file-system front end has no
   host harness [code: `tools/run_native_foreground_launch_route.py` says
   so], so this is a reading, not a run.
8. **One review** of the finished change before packaging, by a fresh
   reviewer: the stub's assembly against 3.3 to 3.7, the walk's bounds,
   and the block arithmetic of 4.4 and 4.5.

Not asked for: `make test-game-vga` (no reader is built from changed
source); an emulator run (it would say nothing about the console's
launcher or card).

If a step fails, stop and report. Do not widen the work to make it pass.

## 8. Commits

1. The merge of the CD music line.
2. Tests only: the interpreter's added instructions.
3. The stub: its source, the made array, the tool, 6.3, and this branch in
   `docs/gui-lines.json`. Not yet used by K-UI.
4. The core module and 6.1, 6.2. Not yet used by K-UI.
5. **The one behaviour change**: K-UI prepares the hook (4.1, 4.8), with
   the makefile lines.
6. Documents, after the build: the builds, hashes and check results in
   this file; the delivery; `installed` in `docs/gui-lines.json`.

## 9. Delivery

One manual-copy ZIP,
`KUI-Pack-Hook-Proof-<date>-<time>-<CST or CDT>-<K-UI build>-9e2427c951f6.zip`,
America/Chicago time:

| Path | What |
|---|---|
| `KUI/runtime.kui`, `KUI/boot.kui` | The new K-UI, the same file twice |
| `KUI/apps/games/retail-physical.kui` | The reader of 11 December, the same bytes (check 6). Retained, not rebuilt from new source |
| `KUI/apps/games/pack-hook-stop.txt` | The switch for part 1. One line of text saying what it is |
| `PART-2/KUI/apps/games/pack-hook-pass.txt` | The switch for part 2 |
| `CONTROL/KUI/runtime.kui`, `CONTROL/KUI/boot.kui` | The K-UI it replaces (`installed` at the time of the build), to go back |
| `README.txt` | The steps of section 10 in plain words. Its first line names the Diagnostics line the new K-UI shows. It asks for no photo of that line. It says: if the card's `retail-physical.kui` is the owner's own plain reader, save it first and put it back after the round |
| `INVENTORY.txt` | Every file with its size and SHA-256, marked changed or retained; "every other file on the card is left as it is" |

No KUP, no bank, no activation record, no user data, no game file.

## 10. The console round

Settings as on 11 December: Virtual VMU Off, Background loading Off,
CD music Off, RAM patches Off. Cold boot from the CD each time.

### 10.1 Steps

**Part 1: stop mode** (the card as copied from the ZIP).

1. Check the Diagnostics page's first line against the README.
2. Start Quake III. Expected: where the first hand-over would happen, the
   page "GD STOP" with two rows of numbers. Write down the second row.
3. Power off and on. Start Generator, and go on until its first
   hand-over (wherever the disc makes it). Expected: the same page. Write
   down the second row.

**Part 2: pass mode.** On the PC, delete `pack-hook-stop.txt` from the
card and copy `pack-hook-pass.txt` from `PART-2`.

4. Start King of Fighters: as always.
5. Start Quake III and go into a match. Expected: as on 11 December. A
   green screen for about half a second at each hand-over (two on the way
   into a match).
6. Start Generator and start a game. Expected: as on 11 December, with a
   green screen at each hand-over.
7. Copy `KUI/apps/games/last-launch-a.txt` and `last-launch-b.txt` from
   the card right after step 6, and send them with the notes. They hold
   the last two launches.

Afterwards: delete `pack-hook-pass.txt`. With neither file on the card
K-UI behaves as before.

### 10.2 Reading the result

| What is seen | What it means | Then |
|---|---|---|
| Part 1: the page, second row `8CFD0020 ...` | The tail survived; the stub ran; both reads were right, byte for byte; the map change works on this card and image | Part 2 |
| Part 1: the page, `cc` not `00` | The stub ran and names the step that failed (3.5) | A study of that code |
| Part 1: the page with a small LBA and DEST `8C0108..` or `8C0100..` | The reader itself refused or failed the stub's read | A study |
| Part 1: no page, the game starts | The hook was not applied, or the launcher loaded another copy of the transfer file. The report's reader text says which | Read the report |
| Part 1: a freeze, a black screen, the launcher's own error, or a reset | The stub was not reached or crashed: the launcher does not load the whole sector, or checks the file, or the stub is wrong. If Quake III passes and Generator does this, it is Generator's launcher | A study; that disc stays on layer 1 for now |
| Part 2: both games as on 11 December, green flashes seen | The hook is harmless, at every hand-over seen | Step B |
| Part 2: both games as on 11 December, no flash seen | The hook is harmless at the first hand-over (part 1 proved the stub runs there). Whether the stub ran at later ones is not shown: the flash may not be visible on this display | Step B, which brings its own signs |
| Part 2: a hang or crash at a hand-over that worked on 11 December | The stub's test or its exit disturbs that hand-over. Which hand-over matters | A study |
| Either part: a red or green screen that stays | The stub tried to show a page and the call returned: the reader on the card is not the one this round names. Green: after a pass. Red: after a failure | Check the reader file |
| King of Fighters differs from before | Not the hook (no transfer file): the merged K-UI itself | Go back to `CONTROL`, report |

## 11. Choices the owner can overturn

1. **A switch file instead of always-on.** Chosen because step A has no
   use but the proof, and because this branch becomes a K-UI line: every
   later K-UI, from any thread, carries this code (rule 1 of
   gui-lines.md). With no file it is dead code there.
2. **Two modes in one build**, chosen by the file's name, instead of two
   K-UI builds.
3. **The reader is in the ZIP again**, as the same bytes, so the round
   does not depend on which reader the card holds now.
4. **`CONTROL/` holds the K-UI it replaces.** That is one more K-UI build
   (the installed one, from its own commit). Leaving it out saves that;
   the owner then goes back with the CD music thread's ZIP of
   11 December.
5. **The flash.** It writes two video registers for half a second. It can
   be left out (delay count 0): part 2 then shows only that the games
   start.
6. **Zero sectors only, 16 guard sectors, N = 32.** Smaller numbers find
   room on a tighter image.
7. **The one review** (check 8). Striking it saves its cost; the stub then
   goes to the console on the host tests alone.

## 12. What this does not cover

- Compressed images (ZSO), CD images (CDI and the like), mode 2 tracks:
  no hook. The map kinds differ or the foreground reader does not take
  them [code].
- A disc whose transfer file is not in the root, or is another file.
- A rebuilt image with no free zero run: no hook, and the report says so.
- Smash Pack: its own route is untouched and not part of the round.
- Any launch with Background loading, CD music or Virtual VMU on.

## 13. Not established, not measured

- **The stub is not written.** Its size (estimate: under 600 bytes of
  1,536) and stack depth are not counted.
- **The time the preparation adds to a pack disc's launch** (the walk, 64
  sector reads, writing and reading back about 90 KiB). Estimate: some
  seconds. The log line carries the figure.
- **Whether the owner's images have a free zero run of 64 sectors**, and
  how many map slots they use. K-UI reports both in the round.
- **Whether Generator's launcher loads the transfer file in whole
  sectors, masks interrupts, and checks no checksum.** Read for Quake III
  only.
- **Whether the launchers on these discs load the root copy.**
- **Whether a blanked screen shows the border colour.** The blank bit and
  the border register are in the KallistiOS source [public]; what a
  console shows is from the register documentation as remembered, not
  read again.
- **The cache argument of 3.6** is reasoned from the code, not run on
  hardware.
- **The reader's stop page under the 11 December placement** was never
  seen on the console; by its build flags it is the same page [code].
- **Which K-UI ran in the pack round of 11 December.** Its README named
  `1ea24df141e9`; the CD music thread delivered `70cec325e38a` that
  morning. The record does not say which line the owner saw. Both hold
  what that round needed.
- **How large K-UI grows.** Check 5 records it.
- No review of this spec was run.

## 14. What does not change

- Every reader module, the Smash collection's route and its `.inc` files,
  `src/core/retail_image.c` and the other reader inputs.
- Menus, start-up, branding, the updater, saved settings.
- Every launch that does not use foreground control: nothing is added,
  not even the look for the switch files.
- Every foreground launch without a switch file (two file lookups more).
  Every launch with one on a disc without `GINXFER.BIN` in its root (one
  root lookup and one log line more).
- The game images on the card.

## 15. Corrections to earlier records

- [The study](pack-layer2-study.md), section 1 step 5 and section 6
  point 1, says the launcher "shuts its own systems down" before the
  jump. Read again in Quake III's routine: the one shutdown call is the
  disc file system's finish function. The later calls only store the
  folder name and first audio track. Nothing else is shut down there
  [read].
- This branch's `docs/gui-lines.json` names `1ea24df141e9` as installed.
  The CD music line's newer record names `70cec325e38a`. The merge of
  check 1 corrects it.

## 16. Model and effort per step

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Build step A from this spec (the merge, the code, the host tests, the review) | Opus | High | Off |
| Packaging, the delivery record | Opus or Sonnet | Medium | Off |
| Recording a console result that matches a row of 10.2 | Opus or Sonnet | Medium | Off |
| Reading a console result that matches no row, or a study row | Fable, asked for first | Max | Off |
| Step B's spec | Fable, asked for first | Max | Off |

Nothing is started on Fable without the owner's go-ahead for that step.

The build is best run in this session, where the owner's transfer file
still is; otherwise 6.4 needs one of the three ZIPs again.

## 17. Build record, 25 December 2026

Host and build results only. Nothing here ran on a Dreamcast.

### 17.1 Commits

| Commit | Content |
|---|---|
| `a65a0848` | The merge of the CD music line at `691b5806` |
| `7ae8ea04` | Tests: `stc sr` and `ldc sr` in `tests/sh4_mini.py`; nothing else was missing |
| `97deb7a6` | The stub, its tool, 6.3, and this branch in `docs/gui-lines.json` |
| `8954c309` | The core module, 6.1, 6.2, and the 6.4 test |
| `b0cb56ea` | **The behaviour change**: K-UI prepares the hook |

The merge had conflicts in three files, each of them two additions at one
place behind their own switches, and kept both sides:
`src/loader/retail_async.c` (three places),
`tools/native_standalone_symbols.py`, and the reader-inputs hash in
`config/distribution.json`, computed again for the merged sources.

### 17.2 Checks

| Check | Result |
|---|---|
| 1. Lines | `check_gui_lines.py` passed at the merge. **It fails since:** the Windows CE line pushed 68 more commits, up to `314d063a`: K-UI's menus, covers and file pages, and no file under `src/loader`. They were not merged in this pass; 17.4 is that merge |
| 1. Modules rebuilt from the merge | **All the same bytes.** This line's reader `9e2427c951f6`; the 12 CD music readers with runs and the 15 without; `9b45e89e94cc`; the stand-alone `8ba142e721b5`; Deep Fighter `f6419bb24044`; reader Y `091554d03891`; Cleopatra's `2109d2a0ef78`. The 24 Windows CE recipes give the payloads recorded in `evidence/cdda-cleopatra-build/results/wince-readers.txt`. The Standard reader `9209cc9e1e42` was not rebuilt: its tool replays recorded commits, not the merge |
| 2. `make test-pack-hook` | Passed: 36,730 checks of the preparation, 28 tests of the stub |
| 2. The owner's transfer file (6.4) | **Not run: the file was not in the build session.** The test's comparison ran only on an authored stand-in, to see that it works |
| 3. `make -k test` at `b0cb56ea` | Three targets fail: `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`, `test-toy-test-switches`. Each compares sources with an earlier state, and each fails with the same message alone at the merge `a65a0848`. Whether they failed on the two lines before the merge was not run |
| 4. Reader inputs | `89a0bd5b69ac1fb39ca2081ecaa0869becf851d14fa579418f20b447fa02b5b9`, the recorded value |
| 5. K-UI | `b0cb56ea381d`: 4,071,444 bytes, SHA-256 `9cca0d3d1fc63264de47a680dff2efae9881fdc5707de0343490b15070fc2cc1`. The same build at the merge, `a65a0848a2ed`: 4,053,092 bytes. The hook adds 18,352 |
| 6. The reader for the ZIP | Built at `9e2427c9`: SHA-256 `72c1e170...c57b78`. `tools/run_native_foreground_launch_route.py`, the command of `foreground-launch-route-tests`, passes on that file with this K-UI's source: `retail-physical.kui` |
| 7. The wiring against 4.1 | Read. Without a switch file a foreground launch looks up the two names and does nothing else new; any other launch does not even look |

The stub is 496 bytes of the 1,536 allowed. Its deepest stack is 44 of 224
bytes, the reader's 36 included.

KallistiOS and the compiler were built in the session by
`tools/setup_kos.sh`, with `gnu_mirror=ftp.gnu.org` because the network
rules refuse the usual mirror. This K-UI's KallistiOS banner carries that
build's date.

### 17.3 Where the build differs from the spec

- **`Makefile.dc` is unchanged.** Section 5 puts the new object there, but
  the file counts whole as a reader input, so any line in it fails check 4.
  `src/apps/pack_hook_object.c` includes the core file instead, and K-UI's
  link takes every C file of `src/apps`.
- At most 32 files named `GINXFER.BIN` are noted; more means no hook. The
  spec has no such number.
- Volume descriptors other than primary, supplementary and terminator, and
  versions other than 1, count as not understood.
- The read-back compares the neighbours' 2,048 data bytes. The sync, header
  and error-correction bytes of a raw neighbour are copied from the image
  and not compared: the production reader does not hand them out.
- `tests/pack_hook_model.py` is a new file: 6.3 and 6.4 share the model of
  the reader.
- `tests/test_games_native_cdda_route.py` links the new module.

### 17.4 The merge of the Windows CE line

The owner approved this merge on 25 December 2026. It is `51230789`:
`claude/great-darwin-yjmgfi` at `314d063a`, 68 commits, all of them K-UI's
menus, music, reports and card work with their host tests. It brings no
reader source, no recipe, no delivered module and no change to
`docs/gui-lines.json`.

One conflict, in `src/dreamcast/main.c`: the CD music line had put the
functions that free the menu songs for a launch, and the Windows CE line
`music_silent_reason()`, at the same place. Both are kept, one after the
other. This line's own changes do not touch that file.

| Check | Result |
|---|---|
| 1. Lines | `check_gui_lines.py` **passes** at `51230789`. `claude/project-thread-f3qmr9` has two documents-only commits that are not contained, as before |
| 1. Modules rebuilt from the merge | **All the same bytes**: the same list as in 17.2, the 24 Windows CE recipes included. The Standard reader `9209cc9e1e42` was again not rebuilt, for the same reason |
| 2. `make test-pack-hook` | Passed: 36,730 checks, 28 tests; the stub is still 496 bytes |
| 2. The owner's transfer file (6.4) | **Still not run: the file has not arrived** |
| 3. `make -k test` | The same three targets fail as in 17.2, with the same messages. No new one |
| 4. Reader inputs | `89a0bd5b...02b5b9`, the recorded value: no input file changed, so the record needed no edit |
| 5. K-UI | **`51230789b2be`**: 4,081,824 bytes, SHA-256 `0a09795346f73863cbc5b9bf5ab3fc56e9f59753cdf67500d4c1f6e3798c9adc`. It takes the place of `b0cb56ea381d` for the delivery |

The K-UI recorded as `installed` is still `805766aa1783` (delivered 24
December 2026). It is the control K-UI of section 9. Against it, the new
K-UI has the hook and also the Windows CE line's 68 commits, so a
difference in the menus between the two does not come from the hook.

### 17.5 The review (check 8)

One independent pass read `a65a0848..9acdffb9`, the build before the merge
in 17.4. It found **no defect** in the stub, in `pack_hook.c` or in the
wiring. Its four points:

1. **6.4 is still open, and nothing else covers what it checks.** The stub's
   tests rest on section 2.1's reading of the transfer file: what
   `header[16]` and `header[20]` hold, and that the file reads no register
   but PR. If that reading is wrong, these tests are wrong with it and still
   pass. 6.4 must run on the owner's file before the ZIP goes out.
2. **The part that writes the hook file has no host test**
   (`src/apps/games_pack_hook.inc`). The reviewer read it line by line
   against the code it calls and found it correct. A mistake there would
   show in the report as `hook off: cannot write the hook file` or as
   `read-back differs`, and the game would start as it does today.
3. **An old hook file in three or more pieces blocks the hook** until it is
   deleted. `pack-hook-session.bin` can end up like that when a PC copies
   the card. The delivery's README gets this line: if the report says
   `cannot write the hook file`, delete
   `KUI/apps/games/pack-hook-session.bin`.
4. **Stub code 03 is practically unreachable on the console.** A card read
   error there shows the reader's own page, "IMAGE READ FAILED", with the
   spare LBA, the count and DEST `8C010000` or `8C010800`; the first number
   of its FN CMD row can be 0, 1 or 2. The Python model of
   the reader reports such an error differently: there the stub sees it.

Two experiments of the reviewer's own, built with the compiler's memory
checks. They are not tests in this repository:

- 193,586 random block maps: every result was valid.
- 300,000 altered ISO volumes: no crash, no hang, no read or write outside
  a buffer.

The reviewer could not check: anything on hardware, the launchers'
routines, and the owner's `GINXFER.BIN`. Neither the launchers nor that
file were available.

### 17.6 The merge of Main, 28 December 2026

`e5847c51` merges Main `cc6e7405` (K-UI 3.0 RC2 is public; 436 commits). The
one conflict was the reader-inputs record, recomputed as `b61109f5...`
because the sound-memory switch of this line is not on Main.

- `python3 tools/check_gui_lines.py`: passes at `e5847c51`.
- `make test-pack-hook`: passes.
- **Readers.** Main's version text went from `3.0.0-rc.1` to `3.0.0-rc.2`
  after its last reader check (`f3d405bb`), and every reader shows it on its
  launch line. So every reader rebuilt from Main today differs from its kept
  file in that one character and the checksums over it. With the text set
  back in a scratch copy, the merge gives the kept bytes for all of these:
  the 24 Windows CE recipes, the 15 CD music readers without runs, the 12
  with runs, 29 readers of single games, the two stand-alone readers and
  this line's reader (`72c1e170...`), 83 in all. Not rebuilt: the Standard reader
  `9209cc9e1e42`, as before.
- **Not run:** `make test` at the merge, and any K-UI build.

**What this changes for the delivery (section 9).** The K-UI must be built
again from the merge. `51230789b2be` lacks RC2's readers and menu work. The
K-UI to go back to is now RC2, `a41ab75b56b9`, which the owner has.

### 17.7 The owner's transfer file, and the merge of the newer Windows CE line, 31 December 2026

The owner sent Quake III's startup files. They are private: nothing of them is
in the repository.

**6.4 passes on the owner's `GINXFER.BIN`** (SHA-256 `fa121969...51ed5b3`).
With and without the hook, memory at `8C010000`, r1 to r9, PR and SR are the
same after the copy and the context search. The test itself was wrong in one
place, which the authored stand-in could not show: the code finds itself a
second time, with another `bsr` at `2Ah`, so PR at `7Ch` is the sector's
address + `2Eh`, not + 4. Section 2.1 reads the same way otherwise. The test
now checks PR at both places. The stub did not change.

**Room on the disc [count, from the owner's file list, not the image].**
Quake III's track 3 has one run of 194,983 sectors that no listed file owns;
tracks 3 and 20 each end with 134 more. Directories are not in that list, and
whether the sectors are zero is still for K-UI to find.

**The merge.** The owner's card has K-UI `fd3df5a0f801`, from
`claude/project-thread-eulyl2` [console, 28 December]. That line was not in
this branch's `gui-lines.json`. Its head `cff5c30d` is merged as `3a1d5ff7`.
One conflict, the reader-inputs record, recomputed as `60b3997b...`. So the
K-UI of this round has the owner's 96-slot map for Windows CE music too.

| Check | Result |
|---|---|
| 1. Lines | `check_gui_lines.py` passes at `3a1d5ff7` (a shallow clone first reported 126 missing commits; they are there with the whole history) |
| 1. Readers | With the switch of this line off, its edits to the shared reader sources leave the Windows CE line's text, line numbers and comments apart [read with `unifdef`]. Built from the merge with the version text of 17.6: the 24 Windows CE recipes, the 12 CD music readers with SCI3 and the three fixes, and this line's `9e2427c951f6`, 37 in all, the recorded bytes. The others of 17.6 were not built again |
| 2. `make test-pack-hook` and 6.4 | Pass |
| 3. Host tests at `3a1d5ff7` | Every `test` target and program passes but the three of 17.2. In the Python tests one more fails, `test_asm_audit`, for `src/loader/sci_stream_fast.h`: it fails the same way on the Windows CE line alone. Run in parts, in parallel |
| 4. Reader inputs | `60b3997bef870583ae3f76683a60eea59d44689c1db6373f3ae319579f83210b`, the recorded value |
| 5. K-UI | **`3a1d5ff7043f`**: 4,144,584 bytes, SHA-256 `989e6f71...5ad94a`; 10,144 more than RC2 `a41ab75b56b9`. `stage_distribution.py --verify-gui` passes with RC2's software |
| 6. The reader for the ZIP | Built again at `9e2427c9`: SHA-256 `72c1e170...c57b78`. The route check passes on it: `retail-physical.kui` |
| 7. The wiring against 4.1 | Read again in the merge: unchanged |
| 8. The review | That of 17.5. No code of the hook has changed since |

**The delivery** differs from section 9 in three points:
- Both switch files are on the card from the start, because stop wins while
  both are there. For part 2 the owner deletes one file, which K-UI's File
  Manager can do.
- The ZIP also holds the usual `retail-physical.kui` to put back.
- The K-UI to go back to is RC2. `fd3df5a0f801` was not at hand in this
  session; the owner has its ZIP.

`KUI-Pack-Hook-Proof-31DEC2026-2234-CST-3a1d5ff7043f-9e2427c951f6.zip`, 12,213,262 bytes, SHA-256
`6381d2f12ed33d21e197b78d30ee79c8ed2ac1cc554afe7352d722d041929a67`. Packed by
[package.py](evidence/pack-hook-delivery/package.py);
[README](evidence/pack-hook-delivery/package-README.txt). Console: 17.8.

### 17.8 Console result, 1 January 2027

**Part 1, stop mode: both pages are a pass** [console, two photos of the owner].
Reader `9e2427c951f6`, `FN CMD` `00000000 00000011` on both.

| Last row | Which program | Read against 3.5 |
|---|---|---|
| `8CFD0020 000000AE 8CF70000` | Quake III's `INTRO.BIN`: 354,724 bytes are AEh sectors, and a launcher stages them at `8CF70000` | Code 00, 32 sectors compared |
| `8CFD0020 00000189 8CF00000` | No program of Quake III has 189h sectors, so this is Generator's [inference: the owner ran these two and did not label the photos] | Code 00, 32 sectors compared |

So on both discs the tail of the transfer file survives in memory, our code
runs there, and two disc reads at the hand-over return the right bytes.
Generator's launcher loads the whole sector and stages the file at the same
place, `8CFD0000`.

**Part 2, pass mode: the hook ran on both discs, and an ordinary game was left
alone.** "Generator and Quake flashed green. KOF did not" [the owner]. So a
blanked screen does show the border colour (open in section 13). The last two
launches, from [the reports](evidence/pack-hook-delivery/console-2027-01-01/):

| | Quake III | Generator Vol. 1 (USA) |
|---|---|---|
| Report | 1449 | 1450 |
| K-UI, reader | `3a1d5ff7043f`, `9e2427c951f6` (`6A38D18E`) | the same |
| Background loading, CD music | Off, Off | Off, Off |
| Hook | `pass`, 1 transfer file | `pass`, 1 transfer file |
| Spare sectors used | 142,571 + 32 | 77,309 + 32 |
| Largest free run | 194,983 sectors | 64,512 sectors |
| `1ST_READ.BIN` | 98,692 bytes, `1D36993F` | 162,784 bytes, `0DF1FD41` |

Quake III's free run is the one counted from its file list in 17.7.

**What this settles** of [the study's open points](pack-layer2-study.md#6-not-established):
1 (disc reads at the hand-over), 3 (room on both images: the study expects 40
to 150 sectors a capsule) and 6 (the map change needs no reader change) for
raw GDI images with 2,352-byte sectors on Quake III [count] and for
Generator's image, whose sector size the report does not give.

**Step A passes in full.** "All three seemed to play normally, yeah" [the
owner, 1 January 2027, about King of Fighters, Quake III and Generator]. That
is the row "the hook is harmless, at every hand-over seen" of 10.2. How many
times each disc flashed was not told.

**Preparation time.** `launch-timing.txt` holds this round's five launches in
the order of the README, all on `3a1d5ff7043f` and reader `9e2427c951f6`
([extract](evidence/pack-hook-delivery/console-2027-01-01/launch-timing-3a1d5ff7043f.txt)):

| Launch | From A to the hand-off, ms | `prepare_other`, ms |
|---|---:|---:|
| 1. Quake III, stop | 2,810 | 880 |
| 2. Generator, stop | 2,568 | 819 |
| 3. King of Fighters Dream Match 1999 (US), no hook | 4,394 | 128 |
| 4. Quake III, pass | 2,809 | 942 |
| 5. Generator, pass | 2,621 | 883 |

The hook's work falls in `prepare_other`, so it costs about 0.7 to 0.8 s of a
launch [inference: read against the game without the hook]. Section 13 had
guessed "some seconds".
