<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Freestyle Scooter (Europe)

Written 24 December 2026 (CST). Paper work: nothing was built and nothing
ran on a console. This is cause 15 of
[what is left](cdda-what-is-left.md). It follows
[the restart study](freestyle-scooter-reboot.md),
[the low-keep spec](freestyle-low-keep-spec.md) and
[its console result](freestyle-low-keep-result.md) of 9 December.

Tags: [code] read in this repository at `d6d839b8`; [program] read in the
owner's program; [host] a run on the PC
([evidence](evidence/cdda-freestyle-study/README.md)); [console] the
owner's launches of 9 December; [record] an earlier document;
[inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix and the
recommendation stand. Nothing was found that would stop the disc at its
first launch.

- **Checked:** every script was run again and gave the same output. The
  patch check also passed on this thread's line as it is now (`691b5806`).
  Read again in the program, without the page's scripts: both writes, when
  the second one runs, everything else that can reach the reader's memory,
  and whether anything can look at the two changed places. Also the disc
  calls, the music, the movies, the sounds, the timers, the second starts
  and the way out of the game. The PC model ran once more, for 108 seconds
  of game time: no write (2.5). The places, files, tests and tools of the
  spec were looked up in the source.
- **Corrected:** two things in the spec that would have cost a build. K-UI's
  row takes the size of the file's payload, not of the file (6.3). After
  the test the second edit cannot simply become the default: as it was
  written, every accepted CD music reader would have changed its bytes at
  its next rebuild (6.7). Also the order of the music (section 3), which
  readers have December's list (6.2), and how many of the writes change
  something (2.4).
- **Added:** four more hidden checks that the game makes of its disc and
  its program, besides the protection read. All pass on a true copy
  (section 4). No disc read goes straight into sound memory, the fault that
  stopped Roadsters, and the reader accepts every block of memory that the
  game gives back (section 4). Two routines look at the reader's memory but
  only read it (2.5). The branch to build from (6.1) and the names of the
  check scripts (6.5).

## In short

- **What is wrong:** 60 times a second, for as long as it runs, the game
  writes a zero to a random place in the 16 KB where the reader lives.
  After a few of those the reader is broken.
- **December's fix was right, but it stopped only half.** The game also
  wipes that memory once, at its start. The fix stopped the wipe. Nobody
  had seen the second write.
- **Your three failures were one failure.** The reader's page, the black
  screen and the restart depend only on which part of the reader broke
  first. The game's disc calls were not the problem. On the PC the
  reader's own disc code answered all 348 that came in the first 12
  seconds.
- **The fix is one more instruction switched off,** in the same list as in
  December. On the PC the game then left the reader's memory alone, for 108
  seconds in the longest run. With December's fix alone it damaged it 261
  times in 5 seconds.
- **It can be built now.** No launch and no file has to come first.
- **Cost:** one small change in the reader and one line in K-UI. It can
  share a reader file with other games that need a small change like this.
- **Console:** one launch, no control.
- **Odds:** about 0.7 that it plays with its music at that launch, and
  about 0.9 that it gets past the point where it stopped in December
  [estimate]. What is left is that nobody has seen this game itself run
  from K-UI.
- **With CD music Off** it still will not start. Two more readers need the
  same change, and can get it when they are next rebuilt.
- **Next step:** build it. Until then, do not spend a launch on this disc.

## 1. The disc

| | |
|---|---|
| Disc | Freestyle Scooter, Europe, `T40214D 50`, V1.000 |
| `1ST_READ.BIN` | 849,824 bytes, CRC-32 `E3BBD1F1`, SHA-256 `b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c` |
| Tracks | 12. Tracks 4 to 11 are the game's eight pieces of music |
| Files | The game's own data is one file, `SLIP.GRV` (45.4 MB), which is not on hand. There are four movies and the sound driver |
| K-UI's launch check today | READY, first and repeat launch, with the everyday reader `1897440c59f4` [host] |

So K-UI starts this disc today, and it will fail as it did in December.
The everyday reader has December's list [code]. It does not have what
section 2 adds.

## 2. What the game does to the reader's memory

### 2.1 Two writes, not one

While a game runs, part of every reader stays at `8C004000`-`8C007FFF`,
the CD music reader's too. The game writes there from two places:

| | The wipe | The byte at every V-blank |
|---|---|---|
| Where | `8C0A4760` | `8C0AA320`, in the game's library (`TSVsync.c`), at `8C0AA350` |
| What it writes | zeros over `8C004100`-`8C007FFF` | one zero byte at `8C004000` plus the low 14 bits of a timer |
| When | once, 643 ms into the program, after disc request 5 | from 650 ms on, at each V-blank: 60 a second |
| December's list | skips it | **does not have it** |

The places are [program], the times [host]. A V-blank is the moment between
two pictures. The timer makes the place of each byte random. The second
write begins before the game reads its first data.

In five seconds of the PC model [host]:

| The game with | Bytes written into the reader's memory |
|---|---:|
| no list | 16,128 by the wipe and 261 one at a time |
| December's list | 261 one at a time |
| both edits (12 seconds, then 108 seconds) | **0** |

### 2.2 It never stops by itself

- The write is done while the word at `8C0DEE9C` is 1 and the word at
  `8C11D274` is 0 [program].
- The first word is 1 in the file. One routine clears it, `8C0AA7C0`. Its
  address is only in a small record named `NUCLEAR`, next to the wipe's
  address. The program uses that record for the wipe and never for this
  routine.
- Two routines set and clear the second word. Nothing calls them.
- So the makers had an off switch and shipped the game without using it.
  It looks like a guard against programs that live in this memory
  [inference].

### 2.3 Why December missed it

The restart study and [the sweep](low-area-sweep.md) looked for addresses
from `8C004000` to `8C007FFF` written down in the program. The restart study
also looked for ones built with shifts. This code has neither. It takes
`8C000001`, adds `3FFF`, and adds the timer's 14 bits. The sum lands
exactly on the reader's 16 KB.

The PC model found it because it watches the memory, not the code.

### 2.4 One cause for three failures

- The December page shows disc request 22 [console]. The writes begin
  before request 6. In the model the game has written 29 bytes by request
  22 [host]. On the console it was probably fewer: there the game reads
  real data, so request 22 comes sooner [inference].
- The CD music readers of that time filled 15,868 of the 16,384 bytes with
  program [record]. Nearly every write hit it. Nine in ten also changed
  something: the other bytes were zero already [host].
- Today's reader has 14,304 bytes of program there and a small stack
  [record]. Nine writes in ten would hit one or the other, and eight in ten
  would change something [host].
- A program with a few zeros in it can do anything: stop on its own page,
  hang with a black picture, or restart. Which comes first depends on the
  timer, so on chance [inference]. All three routes keep their reader in
  this memory.
- That page also shows that December's list worked. The wipe comes after
  request 5 [host]. A reader that shows request 22 was not wiped.
- So there was most likely no bad call to name. A damaged reader reported
  what it thought it saw [inference].

### 2.5 The game writes nowhere else in that memory

- Every address from `8C000000` to `8C00FFFF` that the program loads from a
  constant was listed with its uses. Only these two places write into the
  reader's area [program]. In December none was found that is built with
  shifts [record].
- The second reader searched the whole program another way: along every
  branch, with what the registers hold, also what is handed to other
  routines (`area_search.py`). The same two writes came out and no third
  [program].
- **The game keeps nothing of its own there,** in no level and no movie,
  nor does its stack reach down into it. Its own write would destroy it
  within minutes, on a console without K-UI too [inference].
- One routine reads `8C000000`-`8C003FF9` for two short patterns. It only
  decides whether a hidden developer's display may appear.
- Two routines read the area at `8C004020`, for the name of a developer's
  tool. One, `8C0A24C0`, runs while a level loads; without the name it goes
  on to one of the checks in section 4. It works the address out with
  shifts, so December's search did not see it. Nothing calls the other
  (`8C0ADA00`). Both only read [program].
- With both edits the model saw no write and no read in the area in 12
  seconds, nor in a run of 108 seconds, 6,480 V-blanks [host].
- The two changed places were never read as data in either run. No code in
  the program can address them as data [program], so nothing checks them.
- The game also left alone the 284 KiB that the CD music reader takes from
  the bottom of the game's memory: no write, no read [host].

**Other discs:** of 426 folders only this one has this library and this
write [host]. So the fix is for this game alone.

## 3. The game's disc calls

All of them are served today [host]. In 12 seconds the reader's own disc
code answered 348 requests, 340 of them the question in the last row. It
refused none and stopped on none.

| Request | Time in the model | What the game asks |
|---|---|---|
| 1, 2 | 265 ms | Start the disc system (24); the library's version (40) |
| 3, 4 | 265 ms | Read the volume descriptor and the root folder (17) |
| 5 | 271 ms | Read the sound driver, 10 sectors |
| | 643 ms | *the wipe; the V-blank routine is registered* |
| 6 to 8 | 652 ms | Read the first two sectors of `SLIP.GRV` |
| 9 and on | 683 ms | Where is the music? (34), at every second V-blank |

- **Music:** the game mixes tracks 4 to 11 into an order of its own when
  the first piece starts, and plays them in that order, each once. It keeps
  asking whether the track still plays, and starts the next one a second
  after it ends, as long as its own music setting is on [program]. So the
  track numbers in `STREAM.TXT` jump about; that is not a fault.
- It uses play (20), pause (22) and release (23). The reader serves these,
  and reports "playing" and "not playing" the way the game tests it [code].
  The model's 348 requests have none of the three: this was read, not run.
- **No streaming.** Nothing in the program uses the stream command (28) or
  the call that goes with it, which December's page had as a guess.

## 4. What could stop it next

| Point | What was found | Risk |
|---|---|---|
| Memory | One pool, `8C1C0D20`-`8D000000`, started once. The game takes the largest free block for itself: 12,808,832 bytes without the reader, 12,518,016 beside it, **2.3% less** [host]. How much a level needs is in `SLIP.GRV` | Small, but it cannot be read here |
| Movies | A movie takes what is free. The game skips it only if that is less than its movie player needs [program] | Low |
| Second starts | Hardware, memory, controller, disc and sound driver are each started once, by the main program [program] | None found |
| Memory the game gives back | The reader tests every such block and stops on one it does not accept [code]. The game gives back two: the sound driver's load buffer at its start, and its file buffer when it leaves. The reader's own test accepts both [program, host] | None found |
| Leaving the game | Through the console's menu call, after the library's own shut-down. K-UI's check accepts it. In the model A+B+X+Y+Start ended there [host]. The controller's buffers are not part of the pool, so no reader page `FAULT CODE 00000030` comes on the way out, as it does with 4 Wheel Thunder [program] | Low |
| Sound driver | `AUDIO64.DRV` 1.90f, a version the reader knows [code]. The same file is on 42 of the 426 discs, Rush 2049 among them | Low |
| The two sound channels the music uses | The game gives its sounds the lowest free channel. It reaches 62 and 63 only with 62 sounds at once [program] | Low |
| Disc calls from the V-blank | About 30 a second. The game holds them back by itself while it reads a file, plays a movie or starts and stops music. One that comes while the reader is busy is not accepted. The game skips it and asks again [program, code] | Low |
| Disc reads straight into sound memory, which stopped Roadsters | None. The game's file reader fills one 32 KB buffer in main memory and copies from there. The sound driver and the movies are read into main memory too, and Sega's sound library refuses any other place [program] | None found |
| A protection read | One sector at 548847, inside the program's own file, so the copy has it. If it failed, the game would disturb the picture some seconds later [program] | Low |
| Four more hidden checks | See below. All pass on a true copy, and nothing of ours touches what they look at [program, code] | Low |
| Timers, and the cache used as memory | The game's clock is timer 0, which it sets up itself. Nothing starts timers 1 and 2, and nothing uses the cache as memory [program] | None found |
| Picture | VGA is supported. On a TV cable the game follows the console: 60 Hz on the owner's, 50 Hz only on a European console [program] | None |
| Serial port, where the card is | No write in the model. The only code for it is in the library's crash printer [program] | None found |
| The map of the disc on the card | 24 of 160 places if the file is in one piece [record] | Low |

**The hidden checks** [program]. They fail without a message, so they are
listed here in case the game behaves oddly later. The sector numbers count
the 150 before the disc's first sector.

| Where | When | What must be true | On this disc |
|---|---|---|---|
| `8C0AA7E0` | the sound driver is loaded | `AUDIO64.DRV` starts above 371,249 | 526,577 |
| `8C0A24C0` | now and then while a level loads | `1ST_READ.BIN` ends at 549,150. If not, one value of the level is changed | 549,150 |
| `8C0A2480` | the lists of `SLIP.GRV` are read | `SLIP.GRV` ends at 544,030 or later. If not, entries get lost | 548,735 |
| `8C0A7F20` | every V-blank from 100 seconds on | one word of the disc library is as it is in the file (`8C056228`). If not, the game leaves by itself | it is. In the 108-second run the game went on [host] |

The first three hold as long as the copy keeps the disc's files where they
were. The copy that these numbers come from does.

**Where the 0.7 comes from** [estimate]: about 0.95 that nothing else
damages the reader, 0.9 that the memory is enough, and 0.8 for what no
reading can show, because this game has never been seen running from K-UI.

**If memory runs short,** the next step is known. The game's drawing buffer
is a 2 MiB block whose size is one constant (`8C0A6A3C`), with a copy of the
size at `8C0DE1F4`. A memory-fit row could make it 290,816 bytes smaller and
give the game all its own memory back. It is not in this build: nothing
says it is needed, and a smaller drawing buffer has its own risk.

**A failure for want of memory shows no message.** The game's own error
texts are switched off in the shop version [program]. It would look like a
level that does not load, or missing graphics.

## 5. Options

| | What | Judgement |
|---|---|---|
| **A** | December's list gets a second edit: the store at `8C0AA350` does nothing | **Recommended.** It removes the write itself, and nothing in the program can bring it back |
| B | Turn the makers' switch off in the file: `8C0DEE9C` from 1 to 0 | The same effect with the same tools. A does not depend on a word in memory |
| C | A launch with a page that names the disc call, or a filmed launch | Not needed. The cause is read out of the program, and a damaged reader names nothing reliable |
| D | Move the reader out of this memory | Far larger, for one game |
| E | Leave it shelved | The game then starts on no route |

## 6. The build (option A)

### 6.1 Base

- **Branch:** this thread's line, `claude/hopeful-franklin-iw92h9`, at
  `691b5806` or later. It holds all of `main`. Not `main` itself: at
  `5bd21d3b` it has no B1 reader, no reader Y and no Cleopatra Fortune
  reader, none of their routes in K-UI, and not all the scripts of 6.5
  [code].
- **Reader:** the everyday CD music reader `1897440c59f4`:
  `docs/evidence/cdda-run-fix/build.sh` with `recipes/standard`. The new
  recipe is that one with `TOY_LOW_KEEP_VBLANK=1` added. It is still the
  everyday reader on that line [code].
- **K-UI:** the newest line. Run `python3 tools/check_gui_lines.py` first.
  On 25 December the newest delivered K-UI is `805766aa1783`. The line also
  has Cleopatra Fortune's route, in no K-UI yet [record].
- **Sharing:** the switch reaches one program, by its exact size and
  CRC-32. It can go into one trial reader with every other disc of these
  15 studies whose fix is a small row and needs no launch first. Jet
  Coaster Dream 2 ([page](cdda-jet-coaster-dream-2-study.md)) is one. The
  ZIP and K-UI are then shared too. That page's section 8 says what a file
  shared with memory rows needs in its tests. The test of this page's
  switch counts only its own list, so it runs beside them unchanged
  [code].

### 6.2 Commit 1, reader: the second edit

It is ready as
[`low-keep-vblank.patch`](evidence/cdda-freestyle-study/low-keep-vblank.patch),
which applies to `d6d839b8`. It is not in the tree. It also applies to
`691b5806`, with moved lines only, and passes the same check there [host].

| File | Change |
|---|---|
| `include/kui/game_low_keep_catalog.inc` | In `kui_low_keep_freestyle_pal[]`, after `{0x09476c, 0x410b, 0x0009}`: `{0x09a350, 0x0194, 0x0009}`, inside `#if KUI_LOW_KEEP_VBLANK`. The comment "The game uses that memory for nothing else" is wrong and is replaced |
| `include/kui/game_low_keep.h` | `KUI_LOW_KEEP_VBLANK` is 0 unless the build sets it |
| `Makefile.vmu-native-toy-suite` | `TOY_LOW_KEEP_VBLANK ?= 0`, 0 or 1. With 1 it needs `TOY_LOW_KEEP=1`, gives `$(STAGE_OBJ)` alone `-DKUI_LOW_KEEP_VBLANK=1`, and is written to the build's list of switches |
| `tests/test_game_low_keep.c`, `.py` | The table in both forms |
| `tests/test_stage_low_keep.py` | The second edit when the build's list has the switch |

- **The edit:** file offset `0x09A350` is `8C0AA350`. `0194` is the store of
  the zero byte, `0009` does nothing.
- **Why a switch:** the source gives this list, with one edit, to the CD
  music readers, to the New readers without CD music and to the Standard
  reader with Virtual VMU Off. The switch keeps them as they are until a
  console run accepts the second edit. Windows CE, Smash, GD Play and the
  Standard reader with Virtual VMU On do not have the list
  (`src/loader/stage_startup_fix_policy.h`) [code].
- **Room:** 8 bytes, in the start-up stage only. The stage leaves memory
  before the game starts. No resident part of the reader changes.
- The stage checks the program's identity and every old value first. If
  one differs it writes nothing [host].
- **The edits are made only while the reader works with the size of the
  whole program.** On some discs K-UI or the reader leaves the end of the
  program out; the reader then shows the list's line and changes nothing.
  Not here: K-UI's launch record names all 849,824 bytes, and the reader's
  own check of the program's end keeps them all [host].

### 6.3 Commit 2, K-UI: the route

One row in `src/apps/games_cdda_trials.inc`, in the form of the others:

    /* Freestyle Scooter, Europe */
    {"T40214D 50","V1.000","E",849824u,0xe3bbd1f1u,
        {the SHA-256 of section 1},&trial_x},

`trial_x` is the reader file's path, build, size and CRC-32. **The size is
the payload's:** the file without its 64-byte header (`payload_bytes`,
`games_cdda_trials.inc`). The CRC-32 is the one in that header, also of the
payload. With the file's own size K-UI would refuse the right file. The
product has a space, not a hyphen. If the disc gets a file of its own, the
path is `0:/KUI/apps/games/retail-native-cdda-fs.kui`; the name `fs` is
free on that line [code].

A missing or different file refuses the launch, as for the other named
discs. K-UI's text then ends in "or set CD music Off". For this disc that
is no way out: it does not start with CD music Off either.

### 6.4 What stays unchanged

Every accepted reader's bytes; every other disc's route, record and answer;
the reader's resident programs, card driver and music player; K-UI's menus,
startup and updater. The reader-inputs hash in `config/distribution.json`
moves with commit 1. It is recorded again in a commit of its own, after
check 1.

### 6.5 Host checks

1. Every accepted reader rebuilds to its delivered bytes with the switch
   off. The scripts, all under `docs/evidence/` on the line of 6.1:
   - `cdda-run-fix/check-run-fix-readers.sh`: 12 with runs.
   - `cdda-b1-build/readers15.sh`: 15 without runs.
   - `cdda-yamazaki-build/three_more.sh`: round B1's, the everyday
     stand-alone reader and Deep Fighter's. The stand-alone ones have the
     list too.
   - Reader Y and the pd 2.02 reader, by the `build.sh` in
     `cdda-yamazaki-build/` and `cdda-cleopatra-build/`, and any newer one.
   - Windows CE: `cdda-yamazaki-build/wince_inputs.py` first. If none of the
     24 recipes reads a changed file, nothing has to be built. If one does:
     `cdda-s1-zero-tail-cache/check7_ce.py`.
2. The new reader against the everyday one, same label: only the stage
   differs. In a shared reader, each disc's switch is compared alone.
3. The list on the real program, in both forms: `test_game_low_keep.py`
   with the owner's two files. It passes with the patch today [host].
4. The switch reaches the stage's objects and no other. The dry run shows
   46 compiler commands with it, the same 46 that have the list, and 82
   without [host]. Repeat on the final tree.
5. `tests/test_stage_low_keep.py --build` on the built reader: two edits.
6. `run.sh` of this page's evidence on the final tree: 0 writes.
7. K-UI's launch check over the 426 programs, before and after: only this
   disc's file changes. The route test with the packed file: it is taken;
   a missing or wrong file is refused with its text. The scripts of the
   last round fit: `cdda-yamazaki-build/routes_all.sh` with
   `routes_compare_y.py`, and `trial_routes.py`.
8. `make test-game-vga` and `tools/check_native_test_vga.py`, and the
   stage's size (`stage_stack.py` in the same folder), as for every reader.
9. K-UI: every line contained, `boot.kui` the same as `runtime.kui`,
   `tools/stage_distribution.py --verify-gui`, the launch tests.

**One independent read** of the two commits: the edit against the program,
the reach of the switch, the row's identity, the ZIP's contents.

### 6.6 The console run

**The ZIP:** `KUI/boot.kui`, `KUI/runtime.kui` and the one reader file, by
manual copy, then a cold start. Confirm the K-UI build on the first line of
the Diagnostics page.

- **One launch:** Freestyle Scooter (Europe), CRC-32 `E3BBD1F1`. CD music
  On, Background loading New, RAM patches Off, Virtual VMU Off.
- **No control.** The change reaches this one program. Checks 1, 2, 4 and
  7 show that every other game keeps its reader, its route and its answer.
- **On the way in** the reader shows `LOW AREA KEPT: T40214D 50` for a
  moment. Missing it does not matter.
- **Play** into a level and stay for at least two pieces of music. Then
  load a second level. That is the test for the memory. Do not press
  A+B+X+Y+Start: it leaves the game.
- **At the end** hold both triggers with A, B, X and Y for about 3 seconds
  until `REPORT SAVED TO SD`. Then Start goes back to K-UI.
- **Bring back:** `KUI/apps/games/launch-timing.txt`,
  `KUI/SURVEY/STREAM.TXT` and a photo of the report's page 2. If K-UI
  refuses the disc, `diagnostics.txt`. No video is needed.

| What the owner sees | What it means | Next |
|---|---|---|
| The game plays, with music | The fix holds | Accept the disc, then 6.7 |
| It plays, without music | The game's own music setting may be off: look there first. `STREAM.TXT` says whether the game asked for a track | Read the report, medium effort |
| It plays, but a level does not load, or graphics are missing | Most likely memory | The drawing buffer's row (section 4), high effort |
| A restart, a black screen or the reader's page before the game shows anything | Something new stops it. The list was applied: K-UI gives this reader file only to the exact program | A diagnosis at high effort, from the page or the report, with a reader whose page names the call |
| The picture breaks up some seconds into the game | The protection read failed | A diagnosis of that one read, high effort |
| The game leaves by itself after 100 seconds or more | Its hidden check of its own disc library failed (section 4) | A diagnosis of that one word, high effort |
| K-UI refuses the disc | The reader file is missing or not the one it names. CD music Off does not help here | `diagnostics.txt` says which |

**About the page that names the call.** `TOY_GD_STOP_PAGE=1` exists and is in
the accepted CART reader [code]. This disc's cause does not need it. If the
shared trial reader is built for several first launches, it is worth
turning on there: a stop page would then name its call at the first try.
It changes the worker, so it is that reader's decision, not this page's.

### 6.7 After it passes

- `KUI_LOW_KEEP_VBLANK` becomes 1 in `include/kui/game_low_keep.h`. The
  two readers that this disc uses with CD music Off, the stand-alone New
  reader and the Standard reader, then get the second edit when they are
  next rebuilt. Until then the game needs CD music On.
- **In the same commit the CD music recipe must pass the value both ways:**
  `-DKUI_LOW_KEEP_VBLANK=0` with the switch at 0, as `TOY_LOW_KEEP` does
  today (`Makefile.vmu-native-toy-suite`, its `ifeq ($(TOY_LOW_KEEP),0)`
  branch). The patch passes nothing at 0. With only the header changed,
  every accepted CD music reader would get the second edit at its next
  rebuild and stop matching its delivered bytes (check 1) [code].
- The stand-alone and the Standard reader do change their bytes then. That
  is wanted, but it is a round of its own, with its own checks and records.
- Take the disc off [the shelved list](shelved.md).

### 6.8 Stop and ask

- An accepted reader does not rebuild to its bytes.
- The new reader differs from the everyday one outside its stage, and no
  other disc's switch explains it.
- K-UI's answer changes for any other program.
- The launch shows something that is not in the table, or a second launch
  seems to be needed.

## 7. What earlier pages have wrong

| Page | What it says | What is true |
|---|---|---|
| [freestyle-low-keep-result.md](freestyle-low-keep-result.md) | The stop is one of three: a failed card read, a refused command, an unsupported function. Perhaps a stream read for the logo movie | None of the three is needed. No start-up call is refused, and nothing in the program streams. The reader was damaged |
| [freestyle-low-keep-spec.md](freestyle-low-keep-spec.md), [freestyle-scooter-reboot.md](freestyle-scooter-reboot.md) and the comment in the list | After the wipe the game uses that memory for nothing else | It writes there at every V-blank |
| [low-area-sweep.md](low-area-sweep.md) | Freestyle has one known write into the area | It has two. The sweep sees only addresses written down in the program. This one kind of worked-out address is now searched too: no other disc has it in this area |
| [cdda-what-is-left.md](cdda-what-is-left.md), row 15 | Next step: a filmed launch | Next step: a build. No launch first |
| [shelved.md](shelved.md) | The page does not name the call; shelved | The cause is known and the fix is small |

## 8. Not established

- **Any screen of the game.** Its data file is not on hand, so the model
  stays on the first, empty screen, in the 108-second run too. Levels,
  movies, music and three of the hidden checks were read in the program and
  not run.
- How much memory the largest level needs.
- That the reader itself breaks from these writes. It was not run on the
  PC. It rests on where the bytes land.
- Which piece broke first on each of the three December routes.
- Whether later parts of the game write into the area through an address
  made from what memory holds only while the game runs. Neither search of
  the program can see such an address. 108 seconds of the model showed none.
- Whether `LOW AREA KEPT` was on the screen in December.
- The deepest use of the stage's stack. The repository's tool refuses this
  family of readers, as before.

## 9. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The build: two commits, the host checks, the reader and K-UI | Opus, high | off |
| The independent read | Opus, high | off |
| ZIP, README, records | Opus, medium | off |
| Reading the console result, if it plays | Opus, medium | off |
| A new stop that the table does not explain | Opus, high | off |

No step here needs the strongest model.
