<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: five discs that load their sounds straight into sound memory

Written 24 December 2026 (CST). Paper work: nothing was built for delivery and nothing ran on a console. This is
cause 9 of [what is left](cdda-what-is-left.md): Hydro Thunder (Europe, US), Centipede (US), Roadsters (Europe, US).

Tags: [code] read in this repository at `d6d839b8`; [program] read in the owner's programs; [host] a run on the PC
([evidence](evidence/cdda-sound-memory-games-study/README.md)); [console] the owner's launches; [record] an earlier
document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The cause, the fix, the first disc and the odds stand. Nothing was found
that would stop a disc at its first launch and that this page does not name.

- **Checked:** every script but `model.sh` was run again, with the same output. The two trial links come out with the
  same size and CRC-32 from `d6d839b8` and from the line as it is now (`691b5806`). There K-UI also gives link B the
  same five answers. Read again in the programs, without the page's scripts: the loading routine of all but Roadsters
  (Europe), the sound library's writer in Hydro Thunder (E) and Centipede, and every caller in the GAME PR tables.
  Each row list was also matched against the disc's own header, as the start-up part does it: product, version,
  region, size and CRC.
- **Corrected:** the page after a quit does not show the game's stack (8.10). Hydro Thunder (US) copies with another
  loop than the one that installs its driver; the rows are right all the same (6.1). A reboot with no page can also
  be a fault in the game's own interrupt code (4.2, 8.10). The patch puts the new profiles first, and the test wants
  them last (8.3). The route script named for check 7 does not build at `691b5806`; the newer one does (8.8).
- **Added:** what still leaves no page (8.4), which test would pass without seeing commit 4's row (8.8), and that
  Hydro Thunder's five buttons do not always quit (5).
- **Not run again:** the load times (`one-sector.txt`), the launch check over the 426 programs and with the other
  reader files, and the accepted readers.

## In short

- **What is wrong.** These games load their sounds from the disc straight into the sound chip's own memory. Our
  readers can put disc data into main memory only. They refuse that read and stop the game.
- **What fixes it.** All five have the same small loading routine, and it already knows a second way: the last piece
  of each file goes through a small buffer in main memory and is copied on from there. The fix sends every piece that
  way. The reader changes the routine in memory before the game starts; nothing on the card changes. On the PC all
  five routines then load the same bytes as before, at the same speed.
- **Why not as on 15 December,** when the reader itself wrote into sound memory? That changes the part of the reader
  that every game shares, for five discs. That one build was never seen to play any game.
- **What rebooted Roadsters?** *Found on 26 December 2026:* its drawing buffer lies partly in the reader's memory
  ([the reboot page](cdda-roadsters-reboot.md)). What this study could say: as far as reading can tell, not the sound read. Those reads are all over before the
  first logo. The reboot came just before the main menu, where the game starts its first CD track. And "a hard reboot
  with no page" is just what our CD music reader does when a game quits by itself, so it hid its own cause. The new
  reader shows a page there instead.
- **It can be built now.** No launch and no file has to come first.
- **Cost:** five small changes, three in the reader and two in K-UI. One reader file for these discs. No other game
  is touched.
- **Which one first:** Hydro Thunder (Europe). It needs nothing else, and the read comes 4 to 5 seconds in, so its
  first seconds already tell. If it stops before its title, do not run the others.
- **Launches:** one for each disc, so one to five. No control.
- **Odds at the first launch** [estimate]: Hydro Thunder (Europe) 0.6 to 0.65. Centipede 0.5 to 0.55. Hydro Thunder
  (US) 0.5, and more once the European one plays. Each Roadsters 0.25 to 0.35, because its reboot is not explained.
- **For you to decide:** you shelved Roadsters on 15 December and left Centipede out on 19 December. In this build
  they cost only their own rows. Whether to launch them is up to you.
- **Next step:** build it.

## 1. The discs

| Id | Disc | Product, version | `1ST_READ.BIN` | CRC-32 | Sound driver | Tracks |
|---|---|---|---:|---|---|---:|
| 571 | Hydro Thunder (Europe) | T-9702D-50, V1.009 | 1,888,290 | `55E9B520` | AUDIO64 1.80e | 37 |
| 573 | Hydro Thunder (US) | T-9702N, V1.002 | 1,922,582 | `0BD36DCB` | AUDIO64 1.80b | 37 |
| 131 | Centipede (US) | T40602N, V1.004 | 3,332,420 | `711A898A` | AUDIO64 1.80g, MANATEE for movies | 19 |
| 1018 | Roadsters (Europe) | T22901D 50, V1.010 | 840,576 | `702D56A6` | AUDIO64 1.90b | 12 |
| 1019 | Roadsters (US) | T22901N, V1.007 | 815,104 | `F918AAE8` | the same file | 12 |

"Id" is the disc's number in the corpus of 20 November. SHA-256, for the K-UI rows of 8.6 [host]:

    571   d6e4e74828281cd06366c5d19d8b30d33c016677288a1bed243ab187443e8c2c
    573   5749211daa4bb371e4d9da4f600bcda38fb5b4c1b1450762f72a58ef337fb1dc
    131   02c3a4d11ab7814e42bdb0d9de086b4a330bc0f1e73f3ab41b52b01ebbafad2e
    1018  3ef48a632796a951b68ae3d5b3499b12caa3eae0c1a3a6c114bcfd465222595d
    1019  6534c7c73abc65718017925d0c0af86c3b6d1c9e09407ee648f51a5fdc46da56

A later US pressing of Hydro Thunder, V1.020, holds the European program byte for byte [code:
`include/kui/game_vga_catalog.inc`]. The European rows fit it.

## 2. Why they stop

### 2.1 The read that is refused

- **The game** [program]. All five have the same routine for reading a file, by its form a Sega sample. It asks the
  disc for all whole sectors in one request, straight to the place its caller named. Only the last, partial sector goes
  through a 2 KB buffer on the routine's own stack and is copied from there. For a sound bank the caller names sound
  memory.
- **The reader** [code]. `guest()` in `src/core/retail_gd.c` (71-117) knows main memory only. For any other place
  the request gets the answer 0, and the reader's disc entry stops the game. Every reader shares that file, so
  CD music Off does not help. (Since 1 January 2027 K-UI takes the game's own reader with CD music Off too:
  [CD music Off](cdda-music-off.md).)

| Disc | Launches so far [console] | What it fits [program] |
|---|---|---|
| Hydro Thunder (E) | 11 December: stopped on three readers, with CD music Off too. One printed the request: sector `85C77`, `75` (hex) sectors, to `00830040`. 19 December: "Passed the bootstrap and started the intro credits, then crashed. No report." | The 117 whole sectors of `WRAP.KAT`. It is the first bank the game loads, right after its first screen, 260 frames |
| Centipede | 19 December: the 0x100 page with SP `8C007F7C`, which is the disc entry's | `CBANK.KAT`. The page did not name the call |
| Roadsters (E, U) | 14 December: the 0x100 page at `A0830040`. 15 December, on the reader with a sound read: a reboot (section 4) | `ENGINES.KAT`, their first bank |
| Hydro Thunder (U) | none | The same files, sizes and routine as the European disc |

### 2.2 What else stands in the way today

K-UI's own launch check over the five programs [host: `launch-answers.txt`, `hydro-us-what-if.txt`]:

| Disc | With the everyday reader | What it takes |
|---|---|---|
| Hydro Thunder (E) | READY | Nothing |
| Centipede | refused: its pool begins inside the end of the program | Kit I's recipe, which it already has (`TOY_F3_TAILS=1`) |
| Roadsters (E, U) | refused: the game can start its memory pool a second time, in a form this reader does not follow | `TOY_HEAP_DIRECT=1`. The switch and both rows exist |
| Hydro Thunder (U) | refused: "SDK not recognized" | Two places in K-UI (8.5). No reader change |

With kit I's recipe, `TOY_HEAP_DIRECT=1` and the two places, all five are READY.

## 3. Every disc read into sound memory

| Disc | Files | Largest | When |
|---|---|---:|---|
| Hydro Thunder (E, U) | 42 `.KAT` banks, 4,812,752 bytes | `GAME.KAT`, 970,464 (474 sectors) | `WRAP` and `COMM` (118 and 110 sectors) after the first screen, then menus, boats and tracks through the whole game |
| Centipede | `CBANK.KAT` alone | 1,721,956 (841 sectors) | At the start, and again after each movie, because movies use the other sound driver |
| Roadsters (E, U) | `ENGINES`, `DRIVERS`, `SHELL`, 1,577,824 bytes; one bank for each track | `ENGINES`, 869,152 (425 sectors) | The three before the logos; the track's bank as a race loads; the three again at every restart of the sound |

- Every size is a multiple of 4 [record: the disc lists]. Nothing else goes there directly. The sound drivers are read
  into main memory and put in place by the sound library [program].
- **None meets the reader's music.** The music sits at `0D040`-`0FFFF` of sound memory, or `15000`-`17FFF` under the
  movie driver. The banks begin at `30040` or above [code, program].

## 4. What rebooted Roadsters

**Answered on 26 December 2026** ([the reboot page](cdda-roadsters-reboot.md)): the game keeps its drawing lists at a fixed
address that lies inside the reader's memory. That is way 2 of section 4.2, a fault while faults are blocked. It also gives
about 4 frames a second in a PC run, so 4.3 needs no clock that stands still. The text below is from before.

### 4.1 The way from the start to the menu

US addresses; the European program does the same [program].

| Step | Disc reads | Into sound memory? |
|---|---|---|
| Sound start, `8C029EC0` | Driver, `ENGINES`, `DRIVERS`, `SHELL` | **Yes: 769 sectors in three requests** |
| Titus logo (state 75) | The front end and the movie, into main memory | No |
| Movie (76) | None. It plays from main memory | No |
| LOADING (74) | The front end again, then **the first CD track** | No |
| Title (1) | The front end again, beside the music | No |
| Main menu (2) | | No |
| Only if the title stands alone for about 15 seconds | The sound starts again: the same 769 sectors, then the demo race | Yes |

So no sound read was running when the US logos were slow, nor on the way into the menu. The two leads of 15 December,
the copy with interrupts closed and the wait for the sound bus, both sit inside that read [record: its independent
read]. They explain neither the slow logos nor the place of the reboot. What was new at that place is the first CD
track, and loads beside it [inference].

### 4.2 What "a reboot with no page" means

**Corrected on 26 December 2026:** there is a third. A fault or interrupt that the game has no handler
for goes to its SDK's default routine, which restarts the console ([the reboot page](cdda-roadsters-reboot.md)). The two that
this section named:

1. **The game quits by itself.** It calls the console's menu, and this reader then restarts at once. The page and the
   15 seconds that older pages describe are left out of it [code: `src/loader/retail_resident.c` 1190-1236; host:
   `exit-page.txt`]. Roadsters quits when it finds the lid open, which it asks for every frame, every 64 frames and
   before each file, or on A+B+X+Y+Start [program]. The reader says "open" only after a disc change of its own
   [code], so neither is expected.
2. **A CPU fault while exceptions are blocked.** The CPU then resets by itself. The reader's code runs that way
   [code]. So does the start of the game's own interrupt code, so this does not name the reader alone.

### 4.3 The five frames a second

The game waits at the end of each frame until its clock, the console's timer 2, has moved far enough. If that clock
stands still, the wait runs to its built-in end: about 0.22 to 0.25 seconds a frame, 4 to 5 frames a second
[program: arithmetic]. That is what the owner saw in the US version. **Why the clock stood still was not found.** Both
programs have the same wait, and the European one ran normally. The reader takes no hold of timer 2 [code; record: 181
console reports].

### 4.4 The answer, and what stays open

- Without the sound read both games stop before their first logo. With it both came further. So it is needed.
- It is not shown to be the cause of the reboot, and nothing found points to it. One way is left open: a title that
  stands alone for 15 seconds reads the banks again. How long the owner's did is not recorded.
- That build was never seen to play any game: its control was not reported [record]. It also predates the SCI3 card
  driver, the runs and the three fixes.
- No reading can settle it. The program's way is ordinary up to the reboot, and the reader left no page. A page at
  that place can, so the new reader gets one (8.4).

## 5. What could stop each game next

| | Hydro Thunder (E, U) | Centipede | Roadsters (E, U) |
|---|---|---|---|
| **Main memory** | Pool 12,635,424 bytes. The game asks for 11,301,376 at its start, the reader for 290,816. About 1,043,000 stay free [program, host: `start-model.txt`] | Not known. When a texture finds no room the game throws old ones out [program]. **The likeliest second cause here** | About 4.1 MB of its pool is never used [program] |
| **A second start of the pool** | None | None | Only after A+B+X+Y+Start in a race. The reader follows it on paper; that never ran on a console |
| **Sound channels** | E opens its own, 0 to 15. U takes the lowest free one | Lowest free one | Lowest free one |
| **CD music calls** | Ordinary play, stop, pause | Ordinary | Ordinary |
| **Movies** | None | 14, with the other sound driver | One, from main memory |
| **Quitting** | On five buttons in one state of its front end (elsewhere they only go back there), or when its disc library reports an open lid | On any fatal error of its own | Lid or five buttons |
| **The reader's own memory** | Not touched | Not touched | Not touched |

- Channels 62 and 63, which the music uses, are taken only if all lower ones are busy. The four sound driver files are
  among the 18 that the music player was checked on [record].
- **Every way of quitting is a silent restart today.** With 8.4 each shows a page that says where the game quit.
- The track map fits: four of the five were launched from this card before [console]. Hydro Thunder (U) has the same 37
  tracks [inference].

## 6. The ways to fix it

| | What it does | Verdict |
|---|---|---|
| **1. The reader writes to sound memory itself,** in short pieces with interrupts open | The address check, the copy and the sound-bus rules, in the part of the reader that stays beside every game. Between two pieces the game's own sound code may use the same bus | No. The nearest precedent is the build of 15 December. Reads in runs never go there, so they would need a rule too |
| **2. The reader copies through a buffer in main memory** | All of 1, plus room for the buffer | No. The reader's read-ahead already holds the data in main memory. It adds nothing to 1 |
| **3. The game's routine takes one sector at a time into its own buffer and copies it on** | 26 to 40 halfword rows for each program, written by the start-up part | **Recommended.** The reader's disc and music code stays as it is |
| **4. The game loads the whole bank into main memory first** | A block as large as the bank | No. 1.72 MB in Centipede, 0.97 MB in Hydro Thunder, beside the reader |

### 6.1 How the rows work

The rows replace the body of the game's own routine with our own code. For each sector: ask the disc for one sector
into the stack buffer, then copy it to its place. The end, the error message and the answer stay the game's. Which copy
to use follows from the place: these games name sound memory as `A08…`, so address bit 29 is set there and never for
main memory at `8C…` [program: Hydro Thunder (E) `8C09C9F6`, Centipede `8C164138`; console: Roadsters' page].

| Disc | Routine | Disc read | Copy to main memory | Copy to sound memory |
|---|---|---|---|---|
| Hydro Thunder (E) | `8C0990D0` | `8C1BDA3E` | `8C09A970` | `8C0A1E34` |
| Centipede | `8C0ACCEC` | `8C01FE0E` | `8C05DC78` | `8C162328` |
| Roadsters (U) | `8C063790` | `8C0A8E5E` | `8C078D04` | `8C07AF86` |
| Roadsters (E) | `8C066FB0` | `8C0AF1DE` | `8C07D294` | `8C07F516` |
| Hydro Thunder (U) | `8C0BA2E4` | `8C1D8FBE` | `8C0AD99C` | the same |

- **The copy to sound memory is the sound library's own writer** (`acG2Write`). It writes 32 bits at a time, waits for
  the bus before every eighth, closes interrupts for that one sector, and holds the library's own sound transfers back.
  Hydro Thunder (U)'s library has none, so the game's own copy does both. For a place above its source, as sound
  memory is, that copy writes 32 bits at a time from the end down, and does not wait for the bus. The untouched
  routine already uses it so for the last piece of every bank. The library installs its sound driver with a loop
  of its own, upwards, also without waiting [program].
- **Both halves already run in these games.** Each reads its sound driver through this routine, whose last piece takes
  the stack buffer, and then installs it with that writer or, in Hydro Thunder (U), that loop. Hydro Thunder (E) and
  Centipede did both on the owner's console before they stopped [program, console].

### 6.2 What ran on the PC

- **The routines, before and after** [host: `read-test.txt`]. The game's own code in an SH-4 interpreter, with banks
  and other files of every size: the same bytes arrive, nothing else changes, failed reads are answered as before. With
  the rows no request names sound memory. The stack grows by 0 to 40 bytes. Nothing else jumps into the changed code.
- **Load time** [host model of the linked everyday reader: `one-sector.txt`]. 118 sectors take 183 ms, against 184 in
  one request; 841 take 1.30 s both ways. With 1 ms of closed interrupts for each copied sector: 195 ms and 1.41 s. No
  wrong byte.
- **Two trial links of the reader** [host: `trial-link.txt`], never delivered, both deleted. With everything in: file
  377,988 bytes, resident worker 55,328 (the accepted reader J has 56,032), 1,568 bytes free in the low part as before,
  1,079,192 in the start-up part. K-UI answers READY for four of the five, and for the fifth with 8.5. With the three
  new switches off, the changed source links the same bytes as the source of today.
- **That link's own start-up code** writes exactly the wanted programs [host: `linked-rows.txt`], and its low part
  shows the new page [host: `exit-page.txt`].

### 6.3 A trap that Centipede would have met

The start-up part checks a row against the whole file, but writes it only if the size that K-UI names is the row's
size too. For Centipede K-UI names 3,201,376 of 3,332,420 bytes, because its pool begins inside the rest. The boot
screen would show `MEMORY FIT: T40602N`, and nothing would be changed [code, host: `apply-test.txt`]. Commit 1 repairs
it for this table. The other tables of that kind (VGA, 60 Hz, ports, low memory) have the same trap. No disc in any of
them is named shorter today, so no earlier result is in doubt.

## 7. Which disc first

**Hydro Thunder (Europe).**

- One of its stops printed the very request, so there is no doubt what stopped it.
- K-UI is READY for it already. No new proof and no shortened program stand in between.
- The first bank comes right after the first screen. Credits that go on into the title mean that the read works.
- It has no movies, one start of the pool, and room to spare.

Then Centipede, then Hydro Thunder (US), then Roadsters. **Roadsters would be the worst first choice:** two things in
it are unexplained, and the fix does not claim to repair them. If it failed first, nobody could say whether the new
way of loading was at fault.

## 8. The build

[`reader-switches.patch`](evidence/cdda-sound-memory-games-study/reader-switches.patch) holds commits 1 to 3 as they
were linked, without the rows. [`hydro-us-what-if.patch`](evidence/cdda-sound-memory-games-study/hydro-us-what-if.patch)
holds the two places of commit 4. Both were made at `d6d839b8` and also apply at `691b5806`, with moved lines only
[host].

### 8.1 Base, names and recipe

- **Line:** `claude/hopeful-franklin-iw92h9` at `691b5806` or later, not `main`, which lacks the last readers and
  routes. Fetch and look first. The newest delivered K-UI is `805766aa1783`; Cleopatra Fortune's route is merged since,
  in no K-UI yet [record].
- **Reader file:** `0:/KUI/apps/games/retail-native-cdda-sm.kui`. The name `sm` is free [code].
- **Recipe `sm`:** kit I's, `docs/evidence/cdda-run-fix/recipes/i`, with the `build.sh` beside it (SCI3, runs and the
  three fixes), plus:

| Switch | | For |
|---|---|---|
| `TOY_HEAP_DIRECT=1` | exists | Roadsters. It cannot share a file with `TOY_BURRRN` or `TOY_AIRFORCE` |
| `TOY_GD_STOP_PAGE=1` | exists, accepted in the CART reader | A refused disc call names itself on the page. Its 33 fixed offsets are right for this low part too [host: `page-offsets.txt`] |
| `TOY_MEMORY_FIT_OWN_SIZE=1` | commit 1 | Centipede |
| `TOY_SOUND_ROWS=1` | commit 2 | All |
| `TOY_EXIT_PAGE=1` | commit 3 | All, Roadsters above all |

### 8.2 Commit 1, reader: a row is written with its own size

- `src/loader/native_game_vga_stage.inc`, `kui_native_vga_handoff`: with `KUI_GAME_MEMORY_FIT_OWN_SIZE` the memory-fit
  row is applied with `native_memory_fit_profile->bytes` in place of `exec_bytes`. The CRC argument stays: it is the
  whole file's.
- `Makefile.vmu-native-toy-suite`: `TOY_MEMORY_FIT_OWN_SIZE ?= 0`, 0 or 1, needs `TOY_MEMORY_FIT=1`, goes to
  `$(STAGE_OBJ)` only, and is written to the build's list of switches.

### 8.3 Commit 2, reader: the rows

- `include/kui/game_memory_fit_catalog.inc`, inside `KUI_NATIVE_SOUND_ROWS`: five lists and six profiles. Put the
  profiles **after** the existing ones; the start-up test expects those first. `reader-switches.patch` has them
  before the others, as they were linked. That makes no difference to the reader, but the test would fail: move them.
- The rows come from the script, never by hand: `read_rows.py --rows FILE`, with FILE outside the repository. Each
  names an old and a new halfword, as the other rows of that file do. The script checks the program's CRC-32 and takes
  the old ones from it.
- `Makefile.vmu-native-toy-suite`: `TOY_SOUND_ROWS ?= 0`, needs the two switches above, `$(STAGE_OBJ)` only.

| Profile | Size, CRC-32 | Rows | At | SHA-256 of the new halfwords, first 16 |
|---|---|---:|---|---|
| T-9702D-50 V1.009 E | 1,888,290 `55E9B520` | 32 | `8C099126`, `8C0991BC` | `26a8103fbead551c` |
| T-9702N V1.020 U | the same program | the same list | | |
| T40602N V1.004 U | 3,332,420 `711A898A` | 40 | `8C0ACDB0`, `8C0ACE64` | `f40f6bb0a8479677` |
| T22901N V1.007 U | 815,104 `F918AAE8` | 34 | `8C0637CA`, `8C063810`, `8C0638C4` | `46d1bcfe082bb481` |
| T22901D 50 V1.010 E | 840,576 `702D56A6` | 34 | `8C066FEA`, `8C067030`, `8C0670E4` | `05c3f0e817507e1d` |
| T-9702N V1.002 U | 1,922,582 `0BD36DCB` | 26 | `8C0BA358` | `d863a9b18e2e7b19` |

### 8.4 Commit 3, reader: a page where the reader restarts silently

- `src/loader/retail_resident.S`, the word `.Lmenu_report` of the menu call: with `KUI_NATIVE_EXIT_PAGE` it points to
  `kui_vmu_observe_return_hook` in place of `kui_retail_menu_return`. That is the way the other exits already take to
  the 0x100 page. The game's own caller and registers are still there. The disc check, function 2 of the same call,
  still answers 0.
- `Makefile.vmu-native-toy-suite`: `TOY_EXIT_PAGE ?= 0`, needs `TOY_EXIT_STACK=1`, goes to the low part only.
- **What still leaves no page:** a game that quits before the reader is installed. The picture then stands still
  [code: `kui_vmu_observe_low_failure`].
- **What the owner will notice:** with this reader file A+B+X+Y+Start ends on a page, not in K-UI.

### 8.5 Commit 4, K-UI: Hydro Thunder (US)

Under a switch that only K-UI sets, `KUI_NATIVE_HYDRO_US` (0 unless `Makefile.dc` sets it for the two objects, in the
form of `GUI_AIRFORCE`):

- `src/core/vmu_native_heap.c`, the list of reviewed starts, beside the European disc: 1,922,582 bytes, the SHA-256 of
  section 1, load `8C0A8970`, call `8C0A897C`, pool `8C3F1D00`, size `00C0E300`, `START_ROW_WHOLE(0u)`. Pool and size
  came out alike for six different fillings of unknown memory [host: `start-model.txt`].
- `src/core/vmu_native_layout.c`, `pd109_from_bound`: if no controller call was found, look once more with
  `uniform_r5_root`, the accepted form of a neighbouring library version. Still exactly one call.

**The reader needs neither.** Its start-up part accepts K-UI's record without them [host: `hydro-us-replay.txt`], so
the switch stays off there and no reader byte moves. Of the 426 programs only this one changes its answer [host].

### 8.6 Commit 5, K-UI: the route

- `src/apps/games_cdda_trials.inc`: `trial_sm`, with the file's path, build, size and CRC-32, and six rows: the five
  discs of section 1, and T-9702N V1.020 with the European program's values. Regions `E` and `U` as on the discs;
  `T22901D 50` has a space, not a hyphen.
- **The size is the payload's,** the file without its 64-byte header, and so is the CRC-32. With the file's own size
  K-UI would refuse the right file.
- Centipede's row moves here from `trial_i`. Kit I's file and Disney's rows stay.
- A missing or different file refuses the launch, as for the other named discs.

The recipe, the reader-inputs pin in `config/distribution.json`, the evidence, the docs and the K-UI's entry in
`docs/gui-lines.json` go in commits of their own.

### 8.7 What stays unchanged

Every accepted reader's bytes. Every other disc's route, record and answer. The reader's disc service, card driver, runs
and music player. K-UI's menus, startup and updater. The old switch `TOY_GD_SOUND_READ` stays in the source, off.

### 8.8 Host checks

1. **Rows:** `read_rows.py` prints `results/rows.txt` again. The rows in the source are the ones that `--rows` writes.
2. **Routines:** `read_test.py` and `apply_test.py` pass. Commit 4: `replay.py` on the final tree, whose own source
   takes the place of the patch.
3. **The two tests of the table:** `tests/test_game_memory_fit.*` and `tests/test_stage_memory_fit.py` compare the
   whole table and know one disc's option at a time. They get an option for these six, and run with the owner's files
   too. The second one passes today on a trial link without the rows; with them it stops at the size of the table
   [host]. Commit 4's row needs `KUI_NATIVE_HYDRO_US` in the test of the start-up rows
   (`tests/run_native_exit_rules.sh`, `test_vmu_native_heap_start_row.c`). Without it that test passes and never sees
   the new row. `test_vmu_native_layout_rules.c` tests the form of the controller call, not its new use in
   `pd109_from_bound`: check 7 covers that [code].
4. **The packed reader:** `linked_rows.py` says "the wanted program" six times; `exit_page.py` shows the game's own
   caller; `page_offsets.py` says "33 offsets, 0 wrong".
5. **The five switches off,** same label: kit I's reader, byte for byte. With them on, the auxiliary part stays the
   same, the low part has as much room as before, and the worker is not above 56,032 bytes.
6. **Accepted readers.** The reader-inputs pin moves, so show that all rebuild to their delivered bytes. Under
   `docs/evidence/`: `cdda-run-fix/check-run-fix-readers.sh`, `cdda-b1-build/readers15.sh`,
   `cdda-yamazaki-build/three_more.sh`, readers Y and pd 2.02 by the `build.sh` in `cdda-yamazaki-build/` and
   `cdda-cleopatra-build/`, and any newer one. Windows CE: `cdda-yamazaki-build/wince_inputs.py` first.
7. **K-UI's launch check over the 426,** before and after (`cdda-cleopatra-build/routes_all.sh`, with a line for the new
   file): Hydro Thunder (US) becomes READY and the five go to the new file. Nothing else changes. `trial_routes.py`
   beside it, with this file and these rows: a missing or wrong file refuses the launch. Do not take
   `routes_all.sh` of `cdda-yamazaki-build/`: it calls `cdda-b1-build/routes.sh`, which stops at the link step on
   `691b5806`, because K-UI has one source file more since Cleopatra Fortune's route [host].
8. `make test-game-vga`, `tools/check_native_test_vga.py`, the start-up part's size (`stage_stack.py`),
   `make test-shared-game-launch`, `tools/stage_distribution.py --verify-gui`.
9. `python3 tools/check_gui_lines.py` before the K-UI build. `boot.kui` and `runtime.kui` are identical. Two builds
   in empty folders are identical.

### 8.9 The independent read

One, on the five commits. Its main questions: does each new halfword do what `read_rows.py` says, against the program
itself? Can commit 1 write a row into a program that is not the row's? Does commit 3 leave the stack and the masks as
the 0x100 page needs them? Can commit 4 answer for any other program?

### 8.10 The console run

**The ZIP:** `KUI/boot.kui`, `KUI/runtime.kui` and the one reader file, by manual copy, then a cold start. The README
names the K-UI build for the first line of the Diagnostics page.

- **Settings:** CD music On, Background loading On - New (X), RAM patches Off, Virtual VMU Off.
- **First and alone: Hydro Thunder (Europe),** CRC-32 `55E9B520`. The boot screen shows `MEMORY FIT: T-9702D-50` for a
  moment; missing it does not matter. Let the credits run into the title. Listen for sounds in the menus. Drive one
  race, with engine sounds and music.
- **If it reached its title,** the others, one launch each, those the owner wants:
  - **Centipede:** the movie, the menu with its sounds, then one level. The bank is read again after each movie.
  - **Hydro Thunder (US):** as the European one. The line says `T-9702N`.
  - **Roadsters:** at the title press Start and go on to the menu, then one race. Do not leave the title alone: after
    15 seconds the demo race reads the banks again and blurs the answer.
- **No control.** The change reaches six named programs. Checks 5 to 7 show that every other game keeps its reader,
  its route and its answer.
- **At the end** hold both triggers with A, B, X and Y for about 3 seconds until `REPORT SAVED TO SD`. Then Start goes
  back to K-UI. Do not press A+B+X+Y+Start.
- **Bring back:** `KUI/SURVEY/STREAM.TXT`, `KUI/apps/games/launch-timing.txt`, photos of both sides of any page, and one
  line on how far each game got. If K-UI refuses a disc, `diagnostics.txt`. No video.

| What the owner sees | What it means | Next |
|---|---|---|
| The game plays, with its sounds and its music | The fix holds | Accept the disc. Run the next one |
| K-UI refuses the disc | The reader file is missing or not the one it names | Copy it again; else `diagnostics.txt` |
| `MEMORY FIT: NOT APPLIED` | The program in memory is not the row's | A host check |
| A page, SP `8C007F7C`, WHICH `B` | A disc request was refused; LBA, COUNT and DEST name it. COUNT above 1 with DEST `008…` or `A08…`: the rows did not work here. Any other DEST: a new kind of read | One reading at the caller, high effort |
| The same, WHICH `A` | The card did not deliver | `launch-timing.txt` and the page's card rows, medium |
| The same, WHICH `C` | A disc function the reader does not have | One reading, high |
| A page, SP `AC007FB8` | The game quit by itself. GAME PR says where: the next table | As in the next table |
| A page with another FAULT code than `00000100` | One of the reader's own checks | The code names it. Medium |
| A reboot with no page | No longer the game's own way out: a CPU fault with exceptions blocked, in the reader's code or in the game's own interrupt code (4.2, 2) | A diagnosis, max effort. No second launch before it |
| It plays, but its own sounds are missing or wrong | The banks did not arrive whole, or late | `STREAM.TXT`, high |
| It plays without CD music | `STREAM.TXT` says whether the game asked for a track | Medium |
| It hangs with no page | Memory first, above all in Centipede | [The lease note](lease-starves-pool.md), then high |
| Roadsters' logos are slow again | The game's clock stands still (4.3) | `STREAM.TXT` saved at the title: its timer rows. High |

| Disc | GAME PR | Why it quit |
|---|---|---|
| Hydro Thunder (E) | `8C0792CE` | A+B+X+Y+Start |
| | above `8C1B0000` | Its disc library reported an open lid or a changed disc |
| Hydro Thunder (U) | `8C088110` | A+B+X+Y+Start |
| | above `8C1B0000` | As above |
| Centipede | `8C056E9E` | A fatal error of its own. The page does not say from where: it shows the registers, and perhaps 128 bytes beside R12, but not the game's stack. Photograph it all |
| | `8C05E8B2`, `8C05E8E8` | It could not set up the disc |
| Roadsters (U) | `8C02CCD4` | It saw A+B+X+Y+Start |
| | `8C02CC20`, `8C020EF2`, or `8C01A0BA`, `8C0695A4`, `8C0694BC`, `8C0694EA`, `8C01B7D0`, `8C01A3D8` | It found the lid open: each frame, every 64 frames, or before a file |
| Roadsters (E) | `8C02CE94` | It saw A+B+X+Y+Start |
| | `8C02CDD6`, `8C020C34`, or `8C019DBA`, `8C06CDA4`, `8C06CCBC`, `8C06CCEA`, `8C01B4D0`, `8C01A0D8` | As in the US version |

### 8.11 After it passes

Nothing more to build. The file stays these discs' own, like the files of the other named discs, and the everyday
reader does not change. Take the discs off [the shelved list](shelved.md). With CD music Off they still will not start:
the readers for that setting refuse the same read, and have no such rows. (Since 1 January 2027 K-UI gives them their
own reader for that setting too: [CD music Off](cdda-music-off.md).)

### 8.12 Stop and ask

- An accepted reader does not rebuild to its bytes, or K-UI's answer changes for any other program.
- An old halfword does not match, or the new ones have another SHA-256 than in 8.3.
- The new reader has less room than the trial link in its low part or worker.
- Hydro Thunder (Europe) stops before its title. The others then wait.
- A second launch of a disc seems to be needed.

## 9. What earlier pages have wrong

| Page | It says | What is true |
|---|---|---|
| [What is left](cdda-what-is-left.md), cause 9 | First a `STREAM.TXT` from Roadsters on the reader of 15 December | Not needed. Build first, and Hydro Thunder (Europe) goes first |
| [Batch 2 review](cdda-cl-batch2-review.md), kits E and K | Diagnose Roadsters first; its open failure applies to Hydro Thunder too | It belonged to a reader that writes sound memory itself. The rows do not |
| [The delivery of 15 December](cdda-sound-memory-read-delivery.md) | Two leads for the slow logos: the closed interrupts, the wait for the sound bus | Both sit in the sound read, which is over before the logos |
| [Centipede's diagnosis](cdda-kit-i-centipede-diagnosis.md), section 5; [shelved.md](shelved.md) | The only fix is a reader with the sound read; "No safer fix exists" | The rows are a smaller one. The diagnosis itself stands |
| [Round 2b's spec](cdda-f1-later-round-2b-spec.md); the [A1 spec](cdda-disc-check-a1-spec.md) and its [delivery](cdda-disc-check-a1-delivery.md) | A game that quits by itself gets the reader's RET page for about 15 seconds, then a restart | Not on the CD music reader. It restarts at once, with no page |
| [Leftovers spec](cdda-early-sdk-leftovers-spec.md), 2.3 | Opening Hydro Thunder (US) would only move its stop | True then. With the rows it is worth opening, in two places of K-UI alone |

## 10. Not established

- What rebooted Roadsters: [found](cdda-roadsters-reboot.md) on 26 December 2026.
- Anything these games do after the point where they stopped. Their data files are not on hand, so no title, menu, race
  or level was run here.
- Where in Centipede a fatal error came from, if it quits with one. The page of 8.4 gives only the registers.
- How long the copy into sound memory takes on the console in play. The model used 0.3, 1 and 2 ms a sector. At 2 ms
  the largest bank takes 2.0 s in place of 1.3.
- How Centipede gets on with 290,816 bytes less.
- That these games stop their music while they load. If one did not, the music would break in the model, with one
  large request too. A real drive cannot do both, so it is not expected [inference].
- The second start of Roadsters' pool on a console.
- Centipede's stop of 19 December: the bank fits, but the page did not name the call.
- How many other discs read into sound memory. The 426 programs were not searched for it.

## 11. What it shares

- **One K-UI and one ZIP** with every other cause that is ready.
- **Not one reader file, by preference.** The pages of [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md),
  [Stunt GP](cdda-stunt-gp-study.md) and [Freestyle Scooter](cdda-freestyle-study.md) plan a file whose resident part is
  the everyday reader's, byte for byte. This one's is not. It would work: K-UI answers READY for the first and the third
  with this recipe, and for Stunt GP it needs that page's own K-UI change [host: `trial-link.txt`]. But then a failure
  there could be this file's.
- **Commit 1** serves any row on a program that K-UI names shorter than its file. **Commit 3 and `TOY_GD_STOP_PAGE`**
  are worth having in every reader that is built for first launches: a stop then names its cause at the first try.
- **`TOY_HEAP_DIRECT`** with the [Shutokou Battle trial](cdda-shutokou-trial-study.md) and others. Roadsters is no good
  proof of it: it starts its pool again only after a reset in a race.
- It does not depend on round B1's result.

## 12. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| The five commits and their host checks | Opus, high | off |
| The independent read | Opus, high | off |
| Packing, records | Opus, medium | off |
| Reading the result when the tables above answer it | Opus, medium | off |
| Reading a page they do not answer | Opus, high | off |
| A reboot with no page | Opus, max | off |

No step needs Fable. Size [estimate]: about 60 lines of source, the generated rows (198 of 8 bytes, start-up part only)
and the tests; one reader build and one K-UI build.
