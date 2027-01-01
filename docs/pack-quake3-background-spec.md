<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, step B: Quake III on the Background New reader (spec)

Status: **passed on the console, 1 January 2027 (CST): K-UI
`14a69ce948c1`, [18.6](#186-console-result-1-january-2027).** Built as in
[section 18](#18-build-record-1-january-2027). Sections 1 to 17 are the spec
as it was approved.

The owner, 1 January 2027, asked whether the build may follow this plan
directly, on Opus 5.6 at high: "Yeah go straight into building it."

Written on Opus 5.6, ultracode off, in one session with no subagents. **No
independent review was run.**

It is step B of [the layer 2 study](pack-layer2-study.md#7-proposed-steps),
after [step A](pack-hook-proof-spec.md), which passed on the console on
1 January 2027.

Baseline:
- Source: `d3e82366`, the head of `claude/project-thread-cm51px`. Line
  numbers below are at that commit.
- The owner's K-UI: `3a1d5ff7043f` (4,144,584 bytes) [record:
  `gui-lines.json`].
- The reader: the stand-alone New reader K-UI ships today,
  `KUI/apps/games/retail-native-standalone.kui`, build `8ba142e721b5`,
  76,232 bytes, payload CRC32 `BD31B1E7`, SHA-256
  `0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0`
  (`resources/distribution/apps/games/`). **It is not changed and not
  rebuilt.**

Tags: [read] read in the owner's files, in this session's private scratch
copy (never committed); [code] this repository's source or its delivered
machine code; [count] a run in this session; [console] an owner's console
result; [record] earlier docs; [design] a choice this document makes;
[inference].

## In short

- **Why Quake III is slow today.** With Background loading Off, K-UI's
  reader of 11 December reads the card only inside the game's own disc
  calls, at about half the speed of the New reader [inference from two
  records]. With Background loading New, K-UI gives Quake III's small
  launcher the New reader that lives in the game's memory, and the next
  program overwrites it. The disc does not start that way [record].
- **The fix has two parts** [design]:
  1. K-UI starts this one reviewed disc on the **stand-alone New reader**.
     It lives below the game, where no program of Quake III writes, so it
     survives every hand-over.
  2. At each hand-over a small **stub** (412 bytes, step A's place and
     method) tells that reader which program comes next. Without this the
     reader still serves every read, but loses the interrupt that lets it
     fetch data while the game does something else.
- **The three hand-overs.** Launcher to intro and intro to game go through
  the transfer program, and the stub runs in both. The third is the way
  out: leaving Quake III then ends on K-UI's own page and a restart into
  K-UI. That page also shows the read speed, and its appearance proves the
  stub ran and knew the game.
- **No reader is built or changed.** The work is in K-UI, and step A's test
  code goes again.
- **CD music stays Off and virtual VMU stays Off.** Saves go to a real VMU,
  as on 11 December.
- **What should get better** [inference]: every load, and the opening
  movies. **What is not promised:** how play itself feels. No disc read
  during play was found in the game ([2.7](#27-how-quake-iii-uses-the-disc-read)).
  If play still feels slow with fast loads, the disc is not the reason, and
  it belongs to the input-lag study.
- **The console round:** Quake III twice, once on each reader, one photo.

## 1. What the round answers

| Question | How the round answers it |
|---|---|
| Does Quake III run on the full Background reader? | It gets through the intro into a match with Background loading New (X) |
| Is the reader alive in the third program? | Maps load, and the page at the end carries the reader's own counters |
| Did the stub run and know the game? | Leaving the game ends on K-UI's page. Without the stub it restarts the disc |
| Is it faster than on 11 December? | The same map timed on both readers, the same evening and card; the page gives the time per sector |
| Does play feel better? | The owner's words, on both readers |
| Points 2, 4, 5 and 7 of [the study](pack-layer2-study.md#6-not-established) | Settled for this disc, by reading and on the PC ([16](#16-the-studys-open-points-and-corrections)); the round confirms it |

It does **not** answer: anything about CD music in a pack game (step C),
any other disc (step D), or the cause of input lag.

## 2. Facts the design rests on

### 2.1 The disc and its programs [read, count]

Quake III Arena (US): product `MK-51061`, version `V0.800`, area `U`, boot
sectors (`IP.BIN`, 32,768 bytes) CRC32 `6FDA226E`. A GDI of 20 tracks with
raw 2,352-byte sectors; the game's files in tracks 3 and 20, its music in
tracks 4 to 19.

| Program | File | LBA | Bytes | CRC32 | SHA-256 |
|---|---|---:|---:|---|---|
| Launcher | `1ST_READ.BIN` | 548,951 | 98,692 | `1D36993F` | `5c7506857fdea9062ae322dd20bb4691ca5bcee1e066e90029666eb5c994f088` |
| Intro | `QUAKE3/INTRO.BIN` | 437,360 | 354,724 | `3C6D3F36` | `c8d4ea08a23a21023ddd368dcae7750fe4322afa73815c4eca8351e9f49d535b` |
| Game | `QUAKE3/Q3_USA.BIN` | 548,308 | 1,316,164 | `21B6B077` | `42b40b4f2e94b56f16d81fbb132987a48f231a5d02962d0498e8e5a917cdd5ae` |
| Transfer program | `GINXFER.BIN` | 548,238 | 8,436 | `688C64ED` | `fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3` |

There is one `GINXFER.BIN`, in the root. Its fifth sector, LBA 548,242, is
the one step A replaced. All three programs start at `8C010000`, one after
the other. `GINRESET.BIN` is on the disc, but none of the three names it.

### 2.2 Why Background loading New fails today [code, record]

K-UI checks the launcher, finds that its memory pool has room for the
combined New (X) reader, and gives it that reader with a 284 KiB lease in
the launcher's pool [that this launcher passes the check: inference from
its failing there]. The transfer then copies the next program over the
lease. The European disc restarted the console that way
([Test 89](cdda-background-test-89.md)), and the records list both discs as
failing with CD music Off too.

### 2.3 The stand-alone New reader [code]

- It lies wholly in `8C004000..8C008000`, takes no game memory, and holds a
  disc map of 128 slots.
- Quake III already runs with a reader in that place: the reader of
  11 December uses the same range, with its stack ending at `8C008000`
  [console, 11 December and 1 January].
- It has the SCI3 card driver, **runs** (many blocks in one go), the limit
  on time per call, and a timer row on its page.
- It carried a hand-over before: Unreal Tournament (US), 6 December, on an
  older build without runs [console].
- K-UI uses it today for games the combined reader cannot take. Quake III
  does not get it, because the combined reader can take the launcher.
- It serves everything Quake III asks for. Its disc service is the same
  source with the same build switches as the reader of 11 December, except
  that reader's rule for reads into sound memory [code, count]. Quake III
  does not need that rule: round 0's reader did not have it and ran the
  game [console].

### 2.4 The hand-overs [read]

| | From | To | How |
|---|---|---|---|
| 1 | Launcher | Intro | The launcher stages the program and the transfer file high in memory, then calls the transfer code |
| 2 | Intro | Game | The same, with the intro's own copy of that routine |
| 3 | Game (or intro) | out | The exit routine. Nothing is staged and no other program is started |

- Both routines stage the transfer file at `8CFD0000` and the program below
  it: `(8CFD0000 - sectors * 2048)` rounded down to 64 KiB. They fill the
  header at `+10h` with that address and at `+14h` with the sector count.
  For the intro `8CF70000`, 174 sectors; for the game `8CE80000`, 643.
- Both set the interrupt mask to 15 first and never lower it again. So the
  reads of the hand-over are served inside the disc calls, and nothing can
  interrupt between the stub and the next program's start.
- The transfer code copies its 8,192-byte header into the next program's
  context block if it has one: the intro has one (50 bytes change), the
  game has none [count].
- A program starts through the uncached view, drops only the instruction
  cache, and later writes the whole data cache back before changing its
  mode. What the stub leaves in the cache is safe.
- **The exit routine** of the intro (`8C033884`) and of the game
  (`8C11DFA8`) looks at the byte `8C0080FC`. The transfer routine sets it
  to 1. With 1 the routine asks the firmware to restart the disc (firmware
  menu function with r4 = 3). Otherwise it calls the same function with
  r4 = 1, which K-UI answers with its return page.
- That byte is also read at the next program's disc-library start, which
  takes the folder and the first audio track only if it is 1. **So it must
  never be cleared at the hand-over.**

### 2.5 The reader's interrupt route, and what a hand-over does to it [code]

- At launch K-UI's stage finds four addresses in the program it starts (its
  interrupt entry, two common handlers, and the default handler) and writes
  them, with a magic word, into the reader's region. The reader calls them
  the source.
- At the program's first disc call after its own start-up, the reader
  compares the live interrupt table with that source, puts its callback
  into two slots of the table, and sets its **cookie**. From then on the
  card's interrupt reaches the reader between disc calls.
- After a hand-over the next program builds its own table. The reader's
  cookie, table address and source still describe the old program. The
  reader notices that its slots are gone, never touches the table again,
  and serves reads inside the disc calls only.
- **The binder runs at every disc call while cookie and table address are
  0.** So it is enough to write the next program's four addresses and clear
  those two words. No reader code has to change.

The words, for build `8ba142e721b5`. The stub finds them as K-UI's own
checks do, and never by a fixed region address:

| What | Where | Value |
|---|---|---|
| Word with the exports' address | `8C004024` | `8C006FB8` |
| Exports: kind, version, bytes, callback, region cell | `8C006FB8` | `4B535231`, 1, 20, `8C006D88`, `8C006FCC` |
| The region's address | `8C006FCC` | `8C006FE0` (R) |
| Source: vector, normal, fpu, original, magic | R + 0..10h | magic `53524431` |
| Route: cookie, default, table address | R + 530h, 534h, 538h | `53434931` when made; `original`; `8C00F400` |

The constants are in `include/kui/native_sdk_sci_runtime.h` and
`include/kui/native_standalone_reader.h`.

### 2.6 What was run on the PC for this spec [count]

[`chain_check.py`](evidence/pack-quake3-background-spec/chain_check.py)
runs the delivered reader's own code, the real `GINXFER.BIN`, each
program's own routine that installs its interrupt table, and
[the prototype stub](evidence/pack-quake3-background-spec/stub-prototype.S)
in the small SH-4 interpreter of `tests/sh4_mini.py`. Results:
[README](evidence/pack-quake3-background-spec/README.md).

| Check | Result |
|---|---|
| The whole chain: launcher, intro, game | The route is made again in both, at the first disc call. The stub makes ten writes at each hand-over. The reader's code is unchanged |
| Leaving the intro or the game | Ends on K-UI's return page, r4 = 1 |
| The same without the stub | No route in either program, and its table is as the program made it. Leaving calls the firmware with r4 = 3 |
| The transfer file at another address | The same |
| Wrong rows (each address off by 4, the other program's, the launcher's) | Never a wrong route: no route and the table untouched. The one exception is a wrong `fpu`: the route is made, rightly, because this program uses `normal` |
| 15 kinds of mismatch (parameter block, exports, region, source) | The stub writes nothing, and the transfer runs as on the disc |
| K-UI's production search for the four addresses, on all three programs | Found, one match each: the values in 3.3. So the stage admits the launcher |

Not modelled: caches, interrupts, the card, the disc, or a program beyond
the routines named. It says that the design's logic is right, not that a
Dreamcast runs it.

Read in the reader's source for this spec [code]: nothing of a run depends
on the interrupt (a call takes what has arrived, the next call the rest);
after a finished read the card stream is paused or closed, which is what
the binder requires; and the interrupt level is raised only while a route
is made.

### 2.7 How Quake III uses the disc [read]

- **The intro** plays `RASTER.SFD` (3.9 MB), `IDLOGO.SFD` (4.6 MB) and
  `IDINTRO.SFD` (50.9 MB), reading without waiting while it draws. This is
  where the interrupt route matters most.
- **The game** reads each map's `GAME.ZIP` (1.6 to 1.8 MB) and
  `TEXTURES.ZIP` (1.1 to 1.4 MB) and player models (about 1 MB each), and
  waits for each read. Its loads gain from the reader itself more than from
  the route.
- **No disc read during play was found.** A vertical-blank handler asks for
  the drive's status every 128 frames. Music is CD audio.
- None of the three programs uses DMA channel 1, which the reader uses, or
  the card's serial port, outside the SDK's crash output.
- The game keeps timer 0 running at the rate the reader's timer row needs.
- **Leaving:** A, B, X, Y and Start together go back to the main menu. On
  the main menu, with nothing open over it, they leave the game.

## 3. The design

### 3.1 The disc's row

K-UI holds a table of reviewed pack discs, one row today. A row names the
disc by its boot fields, its boot sectors' CRC32 and its launcher's size
and SHA-256, and holds one line for each program a transfer can start
([4.1](#41-the-row-table)).

**With a row**, Background loading New (X), CD music Off, virtual VMU Off
and RAM patches Off, K-UI starts the disc on the stand-alone New reader and
prepares the hook. Any other disc, and this disc with any other setting
(Legacy (Y) too), runs as today.

### 3.2 The hook

As in step A ([3.1 there](pack-hook-proof-spec.md#31-layout)): the disc map
points the transfer file's fifth sector at a prepared copy in K-UI's own
file `KUI/apps/games/pack-hook-session.bin`. The game images are never
written.

| Offset in the sector | Content |
|---|---|
| `000h..0F4h` | The image's own 244 code bytes, with bytes 0 and 1 changed from `00 B0` to `7E A0`: a branch to `100h` |
| `0F4h..100h` | Zero |
| `100h..104h` | The stub's first two instructions: a branch over the block |
| `104h..194h` | The parameter block (3.3), written by K-UI |
| `194h..` | The rest of the stub. Code and block together at most 1,536 bytes; the prototype has 412 |
| to `800h` | Zero |

No spare sectors, no test reads, no page and no flash are needed any more.

### 3.3 The parameter block

36 little-endian words at `104h`: the bytes `KPH2`, the number of rows (1
to 4), two zero words, then four rows of eight words. Unused rows are zero.

| Word | Meaning | Intro | Game |
|---|---|---|---|
| 0 | Where the program is staged | `8CF70000` | `8CE80000` |
| 1 | Its sectors | 174 | 643 |
| 2 | `vector` | `8C04DEF8` | `8C128054` |
| 3 | `normal` | `8C04DF84` | `8C1280E0` |
| 4 | `fpu` | `8C04E0EC` | `8C128248` |
| 5 | `original` | `8C041C54` | `8C11F704` |
| 6 | Offset of the exit word in the program; 0: none | `000238D4` | `0010DFF8` |
| 7 | 0 | 0 | 0 |

The launcher needs no row: the stage publishes its four addresses, as for
any game.

### 3.4 What the stub does

The prototype follows these steps. The build may take it as it is.

1. Keep SR, with the interrupt mask set to 15, and set it. Both launchers
   have it at 15 already.
2. Find the sector's own address from the program counter (`base`).
3. Check the parameter block's magic and number of rows.
4. Read `header[10h]` and `header[14h]` at `base - 2000h`. Look for the row
   with both values. None: go to 8.
5. Find the reader: the word at `8C004024` must be a word address inside
   the reader's memory; the exports there must have the kind, version and
   size of 2.5; the region cell and the region likewise, the region on a
   32-byte line; R + 530h must lie inside; and the source's magic must be
   there. Anything else: go to 8.
6. Write the source: clear its magic, write the four addresses, set the
   route's three words to `0, original, 0`, write that cache line back,
   then set the magic and write its line back.
7. If the row has an exit offset: the word at `staged address + offset`
   must be `8C0080FC`. If it is, write the exports' address there instead.
   That makes ten writes: nine to eight words of the reader, one to the
   staged program.
8. Put `base + 4` in PR, set SR, jump to `base + 4`. The transfer code runs
   from its second instruction, as after its own first one.

**It must never stop the game.** Every mismatch in steps 3 to 5 ends in
step 8 with nothing changed, and the game runs as on the original disc.

### 3.5 Why the changes are safe

| Changed | Why it is safe |
|---|---|
| r0 to r13, PR, T | The transfer code reads no register before writing it, except PR [read; step A] |
| SR | Mask 15, which both launchers have set. The transfer code sets its own at the end |
| Eight words in the reader's region | The reader is idle: the launcher's last read is finished. The next disc call comes from the next program. A half-made change cannot be seen, because the magic is cleared first and nothing can interrupt |
| One word of the staged program | The address the exit routine reads the restart byte from. It has exactly one user in each program, the first instruction of that routine [count]. The program checks no sum of itself that was seen |
| The stack | Not used |
| The disc | No call |

Step A showed on the console that the tail of the transfer file is loaded
and that code runs there at the first hand-over, and that the game goes on
through the second with the same file in place [console].

### 3.6 The way out

With the changed word, the exit routine reads the first byte of the
reader's exports, `31h`. That is not 1, so the routine asks for the
firmware's menu with r4 = 1, and K-UI's reader shows its return page: about
15 seconds, then the console restarts and boots K-UI from the disc in the
drive.

Why not simply clear the byte `8C0080FC`: see 2.4, last point. Why not
leave it: then the firmware is asked to restart the disc. What it does with
the K-UI disc in the drive and our reader in place is not known, and there
would be no page to read.

The launcher itself needs no change. When it starts, the byte is a space of
the disc's title field [count].

### 3.7 When something does not fit

| Case | What happens |
|---|---|
| Another pressing, a changed launcher | No row: as today |
| The stand-alone module is not on the card | K-UI refuses the launch and names the setting ([4.2](#42-choosing-the-reader)) |
| The transfer file is not the known one, no room in the map, or the hook file cannot be written | The launch goes on, on the stand-alone reader, without the hook. The report says why |
| The stub meets a program without a row | It changes nothing. Reads are served inside the disc calls |
| The binder refuses (a table that is not the row's) | The same |

## 4. K-UI

### 4.1 The row table

In `include/kui/pack_hook.h` and `src/core/pack_hook.c` [design: one
module, one object, no new makefile line]. Style and checks as in
`src/core/native_direct_start.c`:

```c
struct kui_pack_program {
    uint32_t staged,sectors;                /* as the launcher fills the header */
    uint32_t vector,normal,fpu,original;    /* the program's SDK SCI family */
    uint32_t exit_word;                     /* offset in the program; 0: none */
};
struct kui_pack_disc {
    const char *product,*version,*region;   /* IP.BIN fields, exact */
    uint32_t ip_crc32,launcher_bytes;
    uint8_t launcher_sha256[32];
    uint32_t transfer_bytes;
    uint8_t transfer_sha256[32];
    uint32_t program_count;                 /* 1 to 4 */
    struct kui_pack_program programs[4];
};
/* Reads no file: product, version, area, boot file name and size. */
const struct kui_pack_disc *kui_pack_disc_candidate(const struct kui_game_metadata *);
/* The boot sectors' CRC32 and the launcher's SHA-256 are the row's. */
bool kui_pack_disc_launcher(const struct kui_pack_disc *,uint32_t ip_crc32,const uint8_t sha256[32]);
```

The transfer file's identity is in the row so that the launch test can use
an authored disc (7.3). K-UI holds no byte of the game's code.

### 4.2 Choosing the reader

In `prepare_source` (`src/apps/games_retail.c`), under
`#if KUI_VMU_GAME_CARDS`:

1. **The lookup**, beside direct start (about line 1896), when
   `native_dual`, the reader is `KUI_RETAIL_READER_ASYNC`, virtual VMU is
   Off and the launch is not a Smash one. `native_dual` already means no CD
   music and no Windows CE, and RAM patches are refused before. A candidate
   row: hash the launcher with `extent_sha_crc`, as direct start does.
   Not the row's launcher: one log line, and the launch goes on as today.
2. **The choice**, where the native check runs (line 2261,
   `cache==NATIVE_CACHE_SKIPPED`): with a row, set
   `standalone_candidate=true` and do not call
   `native_cache_prepare_repeat`. The check is for the combined reader,
   which is not used. The block that follows (line 2367) then loads the
   stand-alone module, takes its 128 slots and maps again if needed, as it
   does today for other games.
3. **No module on the card**: refuse. With `NATIVE_CACHE_SKIPPED` the
   existing refusals say nothing, so this needs its own line, for example
   "This disc starts more programs after its launcher." followed by the
   existing `NATIVE_CACHE_SET_INSTALL` text. Without this the launch would
   go on with the combined reader and restart at the hand-over.
4. The log line "virtual-A2 module cannot admit this executable" is wrong
   for a row. Use one that names the pack disc.
5. Nothing else changes: the program's CRC is read where it is today when
   the check is skipped (line 2475), and no repeat record is written.

### 4.3 Preparing the hook

**One call**, where `pack_hook_finish` stands today (line 2499): after the
session is prepared and before the map is encoded. The image reader opens
again on demand there, as it does for the Smash menu's capsule.

1. `KUI/apps/games/pack-hook-off.txt` on the card: no hook (4.5).
2. Find `GINXFER.BIN` in the root. Read its sectors. Size and SHA-256 must
   be the row's.
3. Make the prepared fifth sector: the image's sector, the two changed
   bytes, the stub, the block from the row.
4. Read the track file's blocks that hold that sector (5 or 6 for raw
   sectors), check that they hold the same 2,048 bytes, and put the
   prepared ones in.
5. Read the sectors before and after it, for step 8.
6. Publish `pack-hook-session.bin`, as step A does.
7. Change a copy of the map: the sector's blocks point at the hook file, at
   most two more slots, within the **selected module's** slots
   (`background_slots`, 128).
8. Check the new map and read the three sectors back from the card through
   the production image reader.
9. Only then replace the map.

Keep step A's functions for 4 to 9: `mode1`, `file_byte`, `run_place`,
`run_data`, the parts of `run_add` and `run_fill` that are not about spare
sectors, `kui_pack_hook_map`, `kui_pack_hook_apply`, `read_back`, and the
callbacks in `games_pack_hook.inc`. Two points for `kui_pack_hook_apply`:
- it must not ask `kui_native_foreground_manifest_valid`, which is the old
  reader's rule (Standard reader, 64 slots). In its place, the rule the
  stand-alone stage uses (`kui_native_standalone_launch_prepare`, the
  structural branch): SCI, `KUI_RETAIL_READER_ASYNC`, tracks and extents
  within the slots, no flag but `KUI_RETAIL_IMAGE_BOOT_CRC`;
- a failure anywhere leaves the map as it was.

It honours cancel and frees what it holds on every way out, as today.

### 4.4 What is recorded

- Log lines starting `Pack hook:`: the disc and its programs; the transfer
  file's place; the hook file's blocks and card block; slots before and
  after; `applied` with the milliseconds, or `not applied:` and the reason.
- The launch report's reader text (at most 63 characters):
  - `New (X), hook on: 2 programs`
  - `New (X), hook off: <reason>`, with step A's reason texts, or
    `pack-hook-off.txt`.
- `launch-timing.txt` names the module and its build already. The hook's
  time falls in its `report_cleanup` phase.

### 4.5 The one switch file

`KUI/apps/games/pack-hook-off.txt`, looked for only on a launch with a row.
If it is there, K-UI does everything of 4.2 and leaves the hook out. Its
content is not read. It is for one purpose: if the first launch fails, it
tells on the same card whether the hook or the reader is at fault.

### 4.6 What goes

Step A's test machinery has done its work. In a commit of its own, remove:
- `pack-hook-stop.txt` and `pack-hook-pass.txt`, and the calls in the
  foreground (Background loading Off) route;
- the walk of the volume, the free runs, the spare sectors and their
  pattern, the many copies;
- the old stub with its reads, page and flash;
- their tests.

With Background loading Off, Quake III and Generator then run exactly as on
11 December, without any hook.

## 5. Source layout

| File | Change |
|---|---|
| `include/kui/pack_hook.h`, `src/core/pack_hook.c` | The row table; the prepared sector with the new block; the test machinery removed |
| `src/apps/pack_hook_stub.S`, `pack_hook_stub.inc` | The new stub, from the prototype. `tools/make_pack_hook_stub.py` stays as it is |
| `src/apps/games_pack_hook.inc` | One preparing call instead of two |
| `src/apps/games_retail.c` | 4.2, 4.3 and the report text |
| `src/apps/pack_hook_object.c` | Unchanged |
| `tests/` | Section 7 |
| `Makefile` | The test target. **`Makefile.dc` must not change**: it counts whole as a reader input |

No file under `src/loader`, and no other reader input, changes.

## 6. Commits

1. The merge ([8, check 1](#8-checks-these-and-no-more)).
2. Step A's test machinery removed (4.6). K-UI then does nothing for a pack
   disc.
3. The row table and its test. Not yet used.
4. **Behaviour change 1:** Quake III on the stand-alone reader (4.2).
5. The stub, the prepared sector and their tests. Not yet used.
6. **Behaviour change 2:** the hook (4.3 to 4.5).
7. Documents, after the build: the build record in this file, the delivery,
   `installed` in `docs/gui-lines.json`.

## 7. Host tests

Authored data only in the repository, apart from 7.4, which needs the
owner's files and is run by hand.

### 7.1 The stub (`tests/test_pack_hook_stub.py`)

The committed bytes, in the interpreter, against the **delivered
stand-alone module** of `resources/distribution` (its low resident is at
file offset 62,220, 14,012 bytes, for `8C004000`). The programs are
authored: an interrupt table as the binder expects it, and an exit word.
`BinderCPU` in `tools/check_native_standalone_reader.py` and
`chain_check.py` show how.

| Case | Must hold |
|---|---|
| Two hand-overs in a row | The ten writes of 3.4 each time, no others. Ends at `base + 4` with PR the same and the mask at 15. The reader's own code then makes the route for each program |
| A second address for the transfer file | The same |
| Each mismatch of `chain_check.py`'s `refuse` list | Nothing written; ends at `base + 4` |
| A wrong exit word | The route words are written, the program is not |
| Interrupts open at entry | Leaves with the mask at 15 |
| The stub's constants | Equal to the two headers of 2.5 |
| The object | No relocations; code and block at most 1,536 bytes; no stack use |

### 7.2 The sector, the map and the rows (`tests/test_pack_hook.c`)

- The prepared sector: the two bytes, the code up to `0F3h`, zero to
  `100h`, the stub, the block from the row, zero elsewhere.
- Step A's map cases, kept: 2,048-byte and raw tracks, an odd file offset,
  one run in every position of an extent, every other sector unchanged
  through the production image reader, one slot too many, and each failure
  in turn. Now with the 128 slots of 4.3 too.
- The row: found for its own fields; not found with any one field changed;
  the launcher check with a changed CRC or hash. Each program's staged
  address and sectors follow from its size by the rule of 2.4, and each
  exit word lies inside it.

### 7.3 The launch (`tests/test_games_pack_route.py`, new)

`tests/test_games_native_cdda_route.py` already runs the real
`games_retail.c` on FAT32 and exFAT card images, and gives direct start an
authored disc by wrapping its row lookup. Do the same for a pack disc: an
authored launcher, an authored transfer file of 8,436 bytes that starts
with the known two instructions, and a row that names them. This also
covers the part that writes the hook file, which had no host test in
step A.

| Case | Must hold |
|---|---|
| The row's disc, New (X), virtual VMU Off | The stand-alone module is launched. Through the launched map the fifth sector reads as the prepared one, and every other sector of that track as in the image. No image file is changed. The report's text is 4.4's |
| With `pack-hook-off.txt` | The same module, the map without the hook |
| One byte of the launcher changed | As before this work |
| Virtual VMU On; Background loading Off; CD music On | As before this work |
| The transfer file missing, another size, one byte changed | The stand-alone module, no hook, the reason in the report |
| No stand-alone module on the card | The refusal of 4.2; nothing written |
| The harness's existing cases (ordinary discs) | Unchanged |

### 7.4 The owner's files (`tests/test_pack_hook_original.py`)

The path of a folder with the four programs comes from an environment
variable; without it the test says so and is skipped. It takes over
`chain`, `moved`, `plain` and `rows` of `chain_check.py`, but with **the
sector K-UI's own C code makes** and the committed stub, and also runs the
production search for the four addresses on all three programs against the
row table. A part takes up to 15 seconds; run them at the same time.

The files are in the owner's `Quake-III-pack.zip`, sent in the project chat
on 31 December 2026. They are private: never commit, publish or quote them.

## 8. Checks (these and no more)

1. **The base.** If the thread "Get WinCE and pack work ready for Main" has
   pushed its combined line, merge that. Otherwise merge Main yourself.
   With Main at `ca2ea46b` there are exactly two conflicts:
   - `src/experimental/sci3/sci3.c`: the same fix stands under this line's
     `CE_FORM` and under Main's `KUI_LATE_REREAD_FIX`. One condition with
     both;
   - `config/distribution.json`: the reader-inputs hash, computed again.

   Then `python3 tools/check_gui_lines.py` must pass, with the whole git
   history fetched (a shallow clone reports commits as missing that are
   there). If the merge changes a reader input, rebuild and compare the
   lines' delivered readers as [gui-lines.md](gui-lines.md) asks, unless
   that thread's record already shows it for the same inputs. Another line
   changes K-UI too, the limit on saved game settings
   (`claude/project-thread-iomhn8`): take it if it is in Main by then.
2. `make test-pack-hook`, `tests/test_games_pack_route.py`, and 7.4 with
   the owner's files.
3. `make test` once, at the last code commit, in parts at the same time. A
   target that fails is run alone at the merge. If it fails there too, it
   is named, not repaired. Known to fail before this work:
   `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`,
   `test-toy-test-switches`, and the Python test `test_asm_audit`.
4. `python3 tools/stage_distribution.py --print-reader-inputs` gives the
   merge's value. No commit of this work may change it.
5. K-UI by the recipe of `gui-lines.md` (`bash
   tools/build_distribution_gui.sh --candidate`, then
   `tools/runtime_package.py build … --build-id <HEAD, 12 hex>`). Record
   its size beside that of `3a1d5ff7043f` and of the merge. It should be
   smaller than the merge's.
6. The modules for the ZIP by their SHA-256: the stand-alone New reader
   (above), the reader of 11 December `9e2427c951f6`
   (`72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78`) and
   the usual Standard reader from `resources/distribution`.
7. **One review** of the finished change before packaging, by a fresh
   reviewer: the stub against 3.4, the wiring against 4.2 and 4.3, and that
   any launch without a row is as before.

Not asked for: `make test-game-vga` and any reader build (no reader
changes); an emulator run.

If a step fails, stop and report. Do not widen the work to make it pass.

## 9. Delivery

One manual-copy ZIP,
`KUI-Pack-Quake3-Background-<date>-<time>-<CST or CDT>-<K-UI build>.zip`,
America/Chicago time. `docs/evidence/pack-hook-delivery/package.py` is the
model.

| Path | What |
|---|---|
| `1-COPY/KUI/runtime.kui`, `boot.kui` | The new K-UI, the same file twice |
| `1-COPY/KUI/apps/games/retail-native-standalone.kui` | The stand-alone New reader, retained bytes |
| `1-COPY/KUI/apps/games/retail-physical.kui` | The reader of 11 December, retained bytes, for launch 2 |
| `2-ONLY-IF-LAUNCH-1-FAILS/KUI/apps/games/pack-hook-off.txt` | The switch file |
| `3-AFTER/KUI/apps/games/retail-physical.kui` | The usual Standard reader, to put back |
| `4-BACK/KUI/runtime.kui`, `boot.kui` | The K-UI it replaces (`installed` at the time of the build) |
| `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt` | As in step A |

The README's first line names the build the Diagnostics page must show, and
asks for no photo of it. It says that saves go to a real VMU, that
`pack-hook-stop.txt` and `pack-hook-pass.txt` may be deleted if they are
still there, that Quake III needs these settings each time, and what to do
if the report says the hook file cannot be written (delete
`pack-hook-session.bin`). No KUP, no bank, no user data, no game file. The
same short test list goes into the chat with the ZIP.

## 10. The console round

Cold boot from the CD before each launch.

### 10.1 Steps

Settings for both launches: CD music **Off** (it may start On: look just
before each launch), RAM patches Off, VMU tools "Use virtual VMU" Off.

**Launch 1. Background loading: New (X).**
1. Start Quake III Arena (US), `MK-51061`, `1ST_READ.BIN` `1D36993F`.
2. Let the opening movies run for about half a minute. Are picture and
   sound even?
3. Start a single-player match on the first arena. Count the seconds from
   the last button press until you can move.
4. Play about three minutes. Does it respond as it should?
5. Hold A, B, X and Y and press Start: the main menu. There, the same
   again. **Expected: K-UI's page with rows of numbers.** One photo of it;
   it stays about 15 seconds. This reader cannot write to the card while a
   game runs, so the page cannot be saved to a file.

**Launch 2, the control. Background loading: Off.** This is the reader of
11 December on the same card, the same evening.
6. The same movies, the same arena, the same count, a few minutes of play.
   No page is expected at the end; power off.

**Only if launch 1 fails** (a stop, a freeze, a restart, or movies that
stutter when those of launch 2 do not): copy `2-ONLY-IF-LAUNCH-1-FAILS`
onto the card and repeat launch 1 once. Delete the file afterwards.

**Bring back:** the photo; the two counts; a line on the movies and on play
for each launch; and from `KUI/apps/games`: `launch-timing.txt`,
`last-launch-a.txt`, `last-launch-b.txt`.

**Afterwards:** copy `3-AFTER`. The new K-UI can stay: Quake III then uses
the fast reader whenever Background loading is New (X) with CD music and
virtual VMU Off.

### 10.2 Reading the page

| Row | What to read |
|---|---|
| `BUILD` | `8BA142E721B5` |
| `SD OVR CRC TOK FOR` | CRC and TOK 0. Overruns are normal |
| `RUN ARM SHORT BLK SKIP` | BLK well above 0: the long reads ran |
| `TM SECT WAIT CALL TCR MAXC` | Valid if TCR is 2 and SECT (hex) is at least 5,000 in decimal. Time per sector = WAIT × 1.28 / SECT µs. The same reader needed 1,713 µs on Dead or Alive 2, 1,931 on Vigilante 8 and 2,018 on Star Wars [record: [runs](bgtime-result.md), [calls](bgcall-games-result.md)]. About 4,000 µs is the speed of the reader of 11 December [inference: from the Smash record's 0.5 MB a second] |

The page does not show whether the interrupt route was made. Even movies
are the sign for the intro; for the game the PC check stands.

### 10.3 Reading the result

| What is seen | What it means | Then |
|---|---|---|
| Launch 1: movies even, a match, the page at the end; the map loads clearly faster than in launch 2 | **Pass.** Quake III runs on the full reader in all three programs | Step C. The row stays on |
| The same, but play feels as slow as in launch 2 | The reader is not what slows play down | The input-lag study. Step B still passes |
| The same, but loads are not faster | The time goes into something else than reading. The page's time per sector decides: near 2,000 µs, the reader did its part | Read the two counts against the page |
| All well, but no page at the end | The stub did not run or did not know the game. The report says whether K-UI prepared the hook | Read the report. Speed in the game is not affected |
| The report says `hook off: …` | K-UI could not prepare it; the game ran without the route | Read the reason |
| K-UI refuses to start the game, with a text | The module is missing, or the setting is not the one named | Check the copy |
| A restart or freeze after the launcher or after the movies, and the repeat with the switch file works | The stub disturbs that hand-over | A study of the stub. The disc can stay on the reader without the hook |
| The same, and the repeat fails too | The reader fails in that program | A study. Background loading Off remains the way to play |
| A page `GD STOP` | The reader refused a disc call of that program. Its last row says which | A study; photo |
| A page that starts with `STANDALONE` or `NEW STANDALONE` | The stage refused the launcher | Read the text |
| Movies stutter or lose sound in launch 1, not in launch 2 | The route in the intro does harm | Repeat with the switch file |
| CRC or TOK above 0 on the page | The card gave bad blocks, which were read again | The time per sector does not count; go by the two counts |

## 11. Choices the owner can overturn

1. **The reader's choice and the stub go to the console together.** They
   are two behaviour changes, and the repository's rule is one for each
   console comparison. Here the switch file makes that comparison possible
   on the same card, without another K-UI. Leaving the stub out of the
   first round is the smaller way: the loads would gain nearly as much
   [inference], and steps C and D would still need the stub later. It is in
   because CD music needs the route and the movies may need it.
2. **Leaving the game ends on K-UI's page.** Without the changed word the
   game restarts the disc, as today, and there is no page to read.
3. **`pack-hook-off.txt`.** One file lookup on a launch of this disc. It
   saves a K-UI build if the first launch fails.
4. **Step A's test code goes.** The whole hook added 18,352 bytes to K-UI
   [record]; most of its source is the test part.
5. **The control launch.** Without it the comparison rests on memory of
   11 December.
6. **The review** (check 7).

## 12. Ways not taken

| Way | Why not now |
|---|---|
| **Capsules** (the study's layer 2: each program gets a fresh reader, started like a K-UI launch) | Needs new reader builds, spare sectors, and the program read twice. Not needed for a reader that takes no game memory. Step C may need it, because the CD music reader does take some |
| **The reader notices the new program itself** | A new reader build for every game on that module, with its own console round. The right form for step D if many discs are to use this |
| **Direct start of the game** (as Unreal Tournament with CD music) | Skips the intro and proves nothing for discs whose launcher is a menu |
| **Clearing the byte `8C0080FC`** for the way out | The game's disc library reads it at start |
| **Changing the reader's stored firmware address** for the way out | Depends on an address inside one reader build |
| **The combined New reader, protected** | It lies in the memory the next program is copied to |

## 13. What this does not cover

- **CD music in Quake III** (step C) and **virtual VMU** in it. With either
  one On, the disc behaves as today.
- **The European disc** (`MK-5106150`) and any other pressing: no row.
- **Generator.** Its menu program reads from the disc straight into sound
  memory [console, 11 December], which the stand-alone New reader refuses.
  It needs a reader change first, and stays on Background loading Off with
  the reader of 11 December.
- **A rule for every pack disc**, and what K-UI says when a setting cannot
  work with one (step D).
- **Compressed images.** As in step A, no hook; the New reader does not
  take them.
- **Any other way out of the game** than the ones of 2.4.

## 14. Not established, not measured

- **Nothing here ran on a Dreamcast.** That the route works after a
  hand-over on hardware is the round's question.
- **That the stub runs at the second hand-over.** The intro loads the
  transfer file as the launcher does [read], but step A's notes do not say
  how often the screen flashed. The page at the end of launch 1 shows it.
- **How much faster the loads get.** No load of this disc was ever timed.
  The reader is about twice as fast as that of 11 December [inference from
  two records], but a load also unpacks and sets up data, which does not
  change. So a load will shorten by less than half.
- **Whether play gets better.** See 2.7. The owner's words of 11 December:
  "Slow during play (slow to respond/felt slow)".
- **That the game never reads during play.** None was found by reading the
  program. Nothing was traced while it ran.
- **The movies' data rate**, and whether they ran evenly on 11 December.
- **That the page comes up after Quake III has shut its systems down.** The
  routine was run on the PC up to the page's first instruction. The page
  itself works after other games [console]. The buttons that leave the game
  are read in the program, not tried.
- **The time the preparation adds.** Estimate: well under step A's 0.7 to
  0.8 seconds, most of which was the walk through the volume. The log line
  has the figure.
- **K-UI's size.** Check 5 records it.
- **Long sessions, and more than one match.**
- No review of this spec was run.

## 15. What does not change

- Every reader module, every reader input, and `Makefile.dc`.
- Every other disc, and Quake III with any other setting.
- Menus, settings, start-up, the updater, saves.
- The game images on the card.

## 16. The study's open points, and corrections

| Point of [the study](pack-layer2-study.md#6-not-established) | Answer for this disc |
|---|---|
| 2. Leaving a full reader behind | It is not left behind. It holds no virtual VMU and no music, and an open card read carries on into the next program [code] |
| 4. The firmware's original entries | Not put back. K-UI's entries stay, as they do in step A [console] |
| 5. The reader's place against the staging area | No overlap: the reader below `8C008000`, the staging from `8CE80000` up [count] |
| 7. The second programs | The intro holds a context block, the game none. K-UI's production search finds the SDK family in both [count] |
| 8. The other discs with the transfer program | Open; step D |

Corrections to earlier records:
- The study expects step B to need a stage with a context seed and a new
  "pack" build of the reader. With the stand-alone reader neither is
  needed.
- The study lists virtual VMU, CD music and background loading as one aim
  of layer 2. This step gives the third alone.
- [The sound-memory record](pack-sound-memory-dma-spec.md#console-result-11-december-2026)
  supposes that the slowness during play comes from disc reads [inference
  there]. For Quake III no read during play was found in the program, so
  that may not be the reason.

## 17. Model and effort per step

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Build step B from this spec (merge, code, tests, review, package), in "Get pack games working" | Opus 5.6 | High | Off |
| Recording a console result that matches a row of 10.3 | Opus 5.6 | Medium | Off |
| A result that matches no row, or a study row | Opus 5.6 first | High | Off |
| Step C's spec (CD music in Quake III) | Opus 5.6, or Fable if the owner chooses it | Max | Off |

**Ready to build.** The build has to settle two things before it writes
code: its base (check 1), and the owner's four files in its own session for
7.4. Neither needs a decision of the owner.

## 18. Build record, 1 January 2027

Built on Opus 5.6 at high, ultracode off. One subagent, the review of
check 7. Host checks only.

### 18.1 Base and commits

The base is `9e54f471`: this branch moved to `8459b787` (Main `ca2ea46b`
with the Windows CE line and step A, from the thread "Get WinCE and pack
work ready for Main"), then the settings limit `1850ca0b` (pull request 47)
merged in `5fecafd5`, with its docs. That settings change is not part of
this step, but this K-UI delivers it.

| Commit | What |
|---|---|
| `924203f5` | Step A's stub, modes and volume walk go |
| `1a22a525` | The row |
| `82983230` | Behaviour change 1: the stand-alone New reader for this disc |
| `d5a9b8cf` | The stub and the prepared sector |
| `2bfdf161` | Behaviour change 2: the hook at the launch |
| `14a69ce9` | What the review found. K-UI is built from it |

### 18.2 Where the build differs from the spec

- **The 128 slots (4.3).** K-UI's own map check holds a map for a
  background reader to 64 slots, so a map of 65 to 128 slots that the
  stand-alone reader accepts would have been refused. The hook now applies
  the stand-alone rule itself, checks and reads back its copy of the map
  under the Standard reader's rule, and restores the reader before it
  replaces the map. Found by this step's own capacity test.
- **Virtual VMU On (4.2).** `MK-51061` is not in the list of games
  tested with virtual VMU, so the setting On counts as Off for this disc and
  the launch takes the new way too. Saves go to a real VMU either way.

### 18.3 Checks

| Check | Result |
|---|---|
| 1. Base | `check_gui_lines.py` passes. The base's readers were rebuilt at `8459b787` by the thread that made it: 35 of 35 CD music readers, 24 of 24 Windows CE files, stand-alone New `8ba142e721b5` and the pack reader `9e2427c951f6`, all the delivered bytes [record: `docs/wince-pack-main-merge.md` on `claude/project-thread-1og1n7`] |
| 2. `make test-pack-hook` | Passes: the C test and 13 tests of the stub |
| 2. `tests/test_games_pack_route.py` | Passes: 34 cases on FAT32 and exFAT |
| 2. The owner's files (7.4) | Passes at `2bfdf161`: `find`, `chain`, `moved`, `plain`, `rows`. The stub, the sector and the rows are the same in `14a69ce9` |
| 3. `make test` at `14a69ce9` | Run in parts. The three named targets and `test_asm_audit` fail, as they do at `9e54f471`. Nothing else fails |
| 4. Reader inputs | `9bc63876...`, as at the base |
| 5. K-UI | `14a69ce948c1`, **4,144,232 bytes**: 352 fewer than `3a1d5ff7043f` (4,144,584), 312 fewer than the base (4,144,544). SHA-256 `6fc663d68bec87f58fe627005b66c187a6965e40d25b4bb56040f6e86896fa2f`. `stage_distribution.py --verify-gui` passes |
| 6. Modules | By SHA-256, in the packager |
| 7. Review | Below |

### 18.4 The review

At `2bfdf161`, by a fresh reviewer. **No defect that can stop or corrupt the
game or damage a launch.** The reviewer also ran 56 pairs of launches
without a row through the old and the new code: the same result in each.

| Finding | What was done |
|---|---|
| A card error while looking for the transfer file was reported as an unknown file | Fixed: reported as a read error |
| No test noticed when one of the stub's two cache write-backs was missing | The tests now see both, and their order |
| Two refusal cases of the stub passed for the wrong reason | Fixed; each of the four changes named here was made on purpose and is caught |
| Failures while writing the hook file had no host test | Two added: a failed write, and a byte that reads back wrong. A cancel in the middle and a fragmented hook file are still without one |
| "As before" compares with and without a row, not old and new code | Left. The reviewer's 56 pairs are that comparison, run once |

### 18.5 Delivery

`docs/evidence/pack-quake3-delivery/` has the packager, the README text and
the package's lists. The round is section 10, with one step added for the
settings limit: a changed option says "Saved for this image." and is still
there after power off and on.

### 18.6 Console result, 1 January 2027

**Step B passes**: the first row of 10.3. [Files](evidence/pack-quake3-delivery/console-2027-01-01/);
the photo and the settings files are not in the repository.

| | Launch 1, New (X) | Launch 2, Off |
|---|---|---|
| Report | 1461, `New (X), hook on: 2 programs` | 1462, `Standard` |
| Reader | `8ba142e721b5` (`BD31B1E7`) | `9e2427c951f6` (`6A38D18E`) |
| CD music, RAM patches | Off, Off | Off, Off |
| Movies [the owner] | "Movies seemed smooth" | "a little more jittery" |
| From the last button to the match [the owner's count] | **about 8 s** | **about 12 s** |
| Play [the owner] | "Match felt better with background on, yeah" | |
| The page on leaving | Came up | None expected |

The page, from the photo:

| Row | Value | Read |
|---|---|---|
| `BUILD` | `8BA142E721B5` | The New reader |
| `SD DMA PIO CMD KEEP` | `C5E4 3A 3D1 3` | 50,660 blocks by DMA |
| `SD OVR CRC TOK FOR` | `201 0 0 0` | No bad block, no bad token; 513 overruns, which are normal |
| `RUN ARM SHORT BLK SKIP` | `254 77 8F49 0` | 36,681 blocks in long reads |
| `TM SECT WAIT CALL TCR MAXC` | `2B0E DA1D3B A7AEDF 22 D33E` | 11,022 sectors, 18.30 s of waiting: **1,660 us a sector** (1,713 on Dead or Alive 2, 1,931 on Vigilante 8, 2,018 on Star Wars) |

- **The hook worked at both hand-overs.** The page comes up only through the
  word the stub changes in the program that is left, here the game.
- **`TCR` is `22`, not the `2` that 10.2 asks for. The row still counts.**
  The low three bits choose the clock and are 2 as required; bit 5 turns on
  the timer's interrupt [inference: the game sets it for itself]. A timer
  that wraps early during a call would give a longest call (`MAXC`) near
  2^32. It is 54,078 ticks.
- `MAXC` is 69 ms, against 7.4 to 7.6 ms on earlier pages. Which call took
  it was not traced.
- **Why play feels better is not explained.** No disc read during play was
  found in the program (2.7).
- `launch-timing.txt` has two New (X) launches of this K-UI before the
  control. The reports keep the last two launches, so the first has only its
  timing. Nothing was said about it.

| Launch | From A to the hand-off, ms | `prepare_other`, ms |
|---|---:|---:|
| New (X), first | 2,570 | 383 |
| New (X), second | 2,453 | 384 |
| Off | 1,381 | 3 |

So the hook costs about 0.4 s of a launch, half of step A's, and New (X) as a
whole about 1.1 s.

**The settings for more than 128 games are saved and read back.** All four
files decode with K-UI's own code:

| File | Sequence | Games | |
|---|---:|---:|---|
| `launch-settings-a.bin`, `-b.bin` | 375, 376 | 128, 128 | Full, and not grown |
| `launch-settings-2-a.bin` | 1 | 1 | Resident Evil 2 (disc 1): Background On, CD music On |
| `launch-settings-2-b.bin` | 2 | 2 | The same, and Quake III: Background Off, CD music Off |

The second save had to read the first back, and it kept Resident Evil 2's
choice. The menu reads with the same routine; that it shows such a choice
after a power cycle was not reported by the owner.

**Quake III's saved choice is now Background loading Off**, from the control
launch. Before, it had none: New (X) with CD music Off is K-UI's default for
it, so launch 1 needed no change and saved nothing. To get the fast reader
back it has to be set to New (X) once.
