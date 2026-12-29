<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music F-2: the reader through a program hand-over (finding and spec)

Status: **study, finding and written spec, 11 December 2026 (CST).
Documentation only. Nothing built. Host only: no console run.**

The owner, 10 December 2026 (22:08 CST): "Go ahead and do both of the
studies." This is the second: step F-2 of the
[roadmap](cdda-finish-roadmap.md), from its
[brief](cdda-fable-brief-f2.md). The first is
[F-1](cdda-f1-pool-table.md). The brief's question:

> When a game hands over to another program, can the CD music reader keep
> going, or at least stand down cleanly so the game runs on without music?

Written on Fable at max effort, ultracode off, in one session with no
subagents. **No independent review was run.** No mutation testing, by the
owner's word of 8 December.

Baseline:
- K-UI `1ea24df141e9`, installed ([round 3](cdda-bd-round.md)).
- CD music reader `2169b7ca8619`, installed. Its packaged bytes are
  `docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui`,
  SHA-256 `a53928f7…8b35b8da` [record]. This study and its round leave
  the reader as it is.
- Source: the working branch at `8319aa52`. That is Main `f0788416` plus
  the F-1 study, which changed documentation only.

Tags:
- [program]: the owner's startup programs and the US Unreal Tournament
  game program, read on the computer (no game bytes are in the
  repository);
- [code]: this repository's source at `f0788416`;
- [count]: a host count or run;
- [record]: earlier docs;
- [console]: an owner's console run, as its record gives it;
- [design]: a choice this document makes;
- [inference] and [estimate].

Evidence: [`evidence/cdda-f2-study-2026-12-11`](evidence/cdda-f2-study-2026-12-11/README.md).

## In short

- **The answer: no to both, inside the reader** [design]. The reader
  cannot keep going through a hand-over. It also cannot stand down while
  the game runs.
- **The reason is one fact.** The reader is not only the music player. It
  is also the game's disc drive. The tables it reads the disc with sit in
  the memory that a hand-over overwrites [code]. There is no proved place
  to move them to, and the low reader has 4 bytes of room for the code
  that would move them [count].
- **Even a perfect stand-down would give silence.** On these discs the
  music belongs to the program that is loaded second [program, count].
  Silent play is what CD music Off gives already, where the disc runs at
  all.
- **What works instead, for a disc with a launcher: K-UI starts the
  game's own program in place of the launcher** [design]. The game is
  then an ordinary game. K-UI checks it, the reader takes its lease in
  it, and the music plays. This document calls it a **direct start**.
  - K-UI only. No reader change. No worker bytes.
  - K-UI already does this for Sega Smash Pack's native route [code].
  - It is ready for Unreal Tournament (US) now. On the host, K-UI's
    launch check and the installed reader's checks both accept the US
    game program [count]. The PAL disc boots the same game directly and
    plays with CD music [console].
  - Looney Tunes and Rogue Spear can follow. Each needs a review of its
    game program, which the owner would supply.
- **The menu and demo discs stay silent**: nine of the brief's twelve.
  K-UI cannot know which part the player will choose. The only ways seen
  change K-UI's menu or start-up, which the owner's rules exclude
  ([8](#8-the-menu-and-demo-discs)). They keep CD music Off.
- **A correction to the brief.** It says every one of the twelve stops or
  restarts with CD music On. Eight never launch: K-UI refuses them first,
  with a message that names the setting [count]. Only Unreal Tournament
  (US) and Sengoku Turb reach a fault [console]; Looney Tunes would
  [inference].
- **Reach** [count, estimate]: 1 soundtrack disc now, up to 3 with two
  file reviews, 9 out of reach. Quake III Arena ×2, which the roadmap
  counts as out, have launchers of the same kind and might come back the
  same way [inference].
- **Next step:** one K-UI round, [5](#5-direct-start-round-1-the-spec),
  for Opus at high effort. It can share a K-UI build and a console
  session with F-1's round 1.

## 1. The brief's three questions

| Question | Answer |
|---|---|
| **Detect.** What marks a hand-over in time? | For a disc menu: the disc read whose span meets the lease. The low reader sees it before the read, as Sengoku's page shows [console]. For a launcher: only the read of the transfer program's file. The copy itself is a memory copy that passes through no reader code [record]. See [3.3](#33-the-five-reasons), R4 |
| **Stand down.** Release the lease, put back the hooks, leave a machine the new program runs on? | **No, not safely.** Putting back hooks is not the problem: the old program's code is overwritten anyway. The problem is the disc service. See [3](#3-why-the-reader-cannot-stand-down-while-a-game-runs) |
| **Follow.** Prove the new program and lease again? | **No.** It needs K-UI's whole launch check and the reader's install again while the game runs, in memory the new program is using. See [3.4](#34-follow) |

The brief asked for a spec "at least for the stand-down", or "a finding
that neither can be done safely, with the reason". This is the finding.
The spec in [5](#5-direct-start-round-1-the-spec) is for the way that
does work.

## 2. The twelve discs today

What K-UI `1ea24df141e9` does with CD music On, Background loading
New (X) and Virtual VMU Off. "Admitted" and "refused" are from the stored
run of the production launch check over the 426 startup programs [count:
`tables.txt` B].

| Disc | Shape [count: file lists] | Today with CD music On | After this study |
|---|---|---|---|
| Unreal Tournament (US) | Launcher, 170,208 bytes. Game: `UTDC.BIN`, 2,609,020 bytes | Admitted. Restarts after the bootstrap screen [console, 6 December]. Plays with CD music Off [console] | Direct start, round 1 |
| Looney Tunes Space Race (PAL) | Launcher, 108,344 bytes. Game: `SPACERACE.BIN`, 2,217,196 bytes | Admitted. Not tried. The launcher is the same kind [program], so expect the same restart [inference] | A row, after a review of `SPACERACE.BIN` |
| Rogue Spear (PAL) | Launcher, 169,120 bytes. Game: `RELEASE.BIN`, 3,215,524 bytes | The launch check admits the launcher; the track map refuses the disc before launch (98 tracks) [record] | A row after a review of `RELEASE.BIN`, and the larger track map |
| Sengoku Turb F.I.D | Menu, 390,788 bytes, with 28 program-like files | Admitted. The menu runs. A menu entry stops on the reader's page `0x100` [console, 9 December] | Out of reach. CD music Off |
| DreamOn 1 | Menu, 997,952 bytes, with whole demo games | Refused before launch (driver or layout) | Out of reach. CD music Off |
| Dreamcast Express Extra | Menu with whole trial games | Refused before launch (the exit check) | Out of reach. CD music Off |
| Dreamcast Generator (J) | Launcher with a list of demos | Refused before launch (the exit check) | The same |
| Dreamcast Magazine GD Vol 3 | Menu with trial games | Refused before launch (the exit check) | The same |
| Dreamcast Magazine GD Vol 5 | The same | The same | The same |
| Dreamcast Magazine GD Vol 8 | The same | The same | The same |
| DreamOn HW2 | Menu with whole demo games | The same | The same |
| Visual Park | A 2,274,828-byte program with a browser and other parts | The same | The same |

- For the eight refused discs, K-UI's message names the setting, for
  example "Set CD music Off" [code: `src/apps/games_native_cache.inc`
  188–227].
- Rules that would admit their menus are not worth building for CD
  music. A menu that is admitted stops as soon as it starts a part, as
  Sengoku's does. That covers the exit rules for group B's seven and the
  layout rule written for DreamOn 1.
- Whether DreamOn 1, DreamOn HW2 and the magazine discs run with CD
  music Off was not tried ([11](#11-not-established)).

## 3. Why the reader cannot stand down while a game runs

### 3.1 What the reader is made of

Three parts [code]:

1. **The low reader**, in `8C004000..8C008000`. It serves every disc read
   the game makes, from the card.
2. **The lease**: 284 KiB (`0x47000` bytes) at the bottom of the game's
   own memory pool. It holds:
   - the worker, which plays the music (`0x11000` bytes);
   - the disc map, 2,172 bytes at `+0x11000`: where each of the disc's
     files lies on the card;
   - the engine state, 1,888 bytes at `+0x11880`: the read in progress.

   When the lease is taken, the low reader's pointers to its map and
   state are switched into the lease
   (`kui_vmu_native_background_manifest_bind`,
   `src/loader/retail_resident.c` 1491–1553). Before that they sit in the
   reader's start-up memory, `8CE00000..8CFE0000`.
3. **The hooks**: patches in the game's own code
   (`src/loader/vmu_native_passive.c` 1066–1105,
   `src/loader/vmu_native_passive_stage.inc` 560–660):
   - the controller driver's submit entry and its completion slot. The
     completion gives the music its heartbeat;
   - the allocator's start entry and its slot, and the release entry;
   - each exit entry;
   - the SDK's coherence slot, and the heap restart slot where the game
     has one.

### 3.2 What a hand-over does to them

- **A launcher** (Unreal Tournament US) stages the game high in memory
  and runs a transfer program, which copies the game to `8C010000`
  upward. That is over the launcher, over the hooks in it, and over the
  bottom of its pool, where the lease is [record:
  [UT diagnosis](cdda-unreal-diagnosis.md)].
- **A disc menu** (Sengoku Turb) loads a small loader high in memory. The
  loader reads the chosen program to the same place, with ordinary disc
  reads [record: [H2-A result](cdda-h2a-result.md)].

Either way the new program's bytes land on the worker, the disc map and
the engine state. The low reader survives. Its tables do not.

### 3.3 The five reasons

- **R1. The disc service dies with the lease** [code]. To stand down, the
  reader would have to keep reading the disc for the new program for as
  long as it runs. So the map and the state, about 4,060 bytes, would
  first have to move to memory that both programs leave alone.
- **R2. No such memory is proved.**
  - The reader has two low readers and a game gets one of them. One has
    **4 bytes** left: its last byte is at `8C007DFC`, its variables fill
    `8C007E00..8C007E80`, and `8C007E80` is its limit. The other has 12
    bytes before its variables and 736 after them [count: `tables.txt`
    C]. Neither can take 4,060 bytes.
  - Below `8C004000` is the system's.
  - The reader's start-up memory is inside the game's pool once the game
    runs. Sengoku's loader loads at `8CE00000`, and UT's launcher stages
    the game at `8CD60000` [record].
  - The boot area, `8C008000..8C00FFFF`, is used by some games: Monaco
    Grand Prix fills `8C0073E0..8C00B3DF` and Dead or Alive 2 fills
    `8C00C000..8C00F3FF` [record]. The transfer program also puts the
    stack at `8C00F400` [record]. The second programs of these discs are
    not on hand, so their use of it cannot be reviewed.
- **R3. The low reader cannot gain the step.** A stand-down would be new
  code in the low reader, which has no room, or lease code that rewrites
  the low reader's variables from outside while a disc call is in
  progress. In the menu case the only call from the low reader into the
  lease at that moment is the failure path: it ends in the worker's stop
  page and is not built to return [code: the linked reader,
  `native_background_map` to `kui_vmu_observe_low_failure`].
- **R4. A launcher's hand-over cannot be seen in time.** Nothing of it
  passes through the reader except the read of the transfer program's
  file. A file being read is a trigger, not a proof that the old program
  is finished. The menu case is seen in time, but R1 to R3 still hold
  there.
- **R5. The gain is silence.** On these discs the music belongs to the
  second program: UT's game program [program], the game behind each
  launcher, the demos behind each menu [count: file lists]. A stand-down
  gives at best what CD music Off gives. UT (US) plays with CD music Off
  today [console].

Moving the disc service out of the lease for good would remove R1. That
is "moving the reader off the low area", which the brief rules out, and
the low area is full [count].

### 3.4 Follow

To go on playing, the reader would have to do for the second program
what K-UI and the reader's start-up code do for the first: find its
allocator, pool, exits and controller driver, prove them, place a lease
and patch the hooks.

- That work is K-UI's launch check and the reader's install. Both run
  before the game, in memory that is free then. At a hand-over that
  memory belongs to the programs: Sengoku's loader loads inside it.
- The code that would do it has nowhere to live through the copy (R2,
  R3).
- A direct start reaches the same end with code that exists: the second
  program is checked and installed as a first program.

### 3.5 What earlier records said

The [UT diagnosis](cdda-unreal-diagnosis.md) of 6 December listed three
fixes for the launcher case. Its options 2 (follow the transfer) and 3
(drop the helper when the transfer is read) were not recommended, for the
low reader's room. This study agrees, adds the menu case, and gives the
reason that holds for both: the disc service. Its option 1 (K-UI does not
offer CD music for such a disc) is [7](#7-an-option-name-the-reason-before-launch)
here. The [UT study](cdda-unreal-study.md) of 7 December then found that
K-UI can start the game program itself. That is the direct start.

## 4. Direct start: K-UI starts the game's own program

### 4.1 The idea

A launcher disc holds two programs: a small boot file, and the game. The
boot file's whole job is to load the game. K-UI can load the game itself.
Then there is no hand-over, and the game is the program K-UI checks and
the reader installs in.

### 4.2 K-UI does this already

Sega Smash Pack's native route, in `prepare_source`
(`src/apps/games_retail.c` 1651–1680) [code]:

1. It checks that the disc's boot file is the exact original menu, by
   SHA-256.
2. It finds the engine file, `MDE_US.BIN`, in the disc's root directory,
   by name and exact size.
3. It makes that file the boot program (`smash_native_boot_target`,
   1088–1095). Every later step works on it: the checks, the record, the
   reader's start-up code.
4. After the record's read of the program it checks the engine's SHA-256
   (about line 1980).

A direct start is the same four steps, with a table row in place of the
Smash Pack constants.

### 4.3 Why it is safe

- **Nothing new runs on the console.** The reader is today's. Its
  start-up code loads the boot program that K-UI's launch map names. Only
  K-UI's choice of that name is new.
- **The game gets today's whole launch check.** K-UI runs it on the game
  program: the pool, the allocator, the exits, the controller driver, the
  layout. A game it cannot prove is refused with today's messages.
- **The reader's guard holds.** As for any game, the reader compares the
  game's real start-up call with K-UI's record before any lease.
- **The identities are exact.** A row applies only when the disc's boot
  sectors have the reviewed CRC, the boot file's SHA-256 is the reviewed
  launcher's, and the game file has the reviewed size and SHA-256. Every
  other disc goes on as today.
- **What a direct start can get wrong is one thing:** something the
  launcher does for the game that K-UI's start does not. A row's review
  reads for that ([6](#6-more-rows)). Only a console run settles it.

### 4.4 What UT's launcher does, and what a direct start gives

| The launcher | A direct start |
|---|---|
| Reads `GINSU.INI`. Its first program is `UTDC`, whose command is `\UTDC.BIN` [count: `tables.txt` D5] | The row names `UTDC.BIN` |
| Stages the game at `8CD60000`. The transfer program copies it to `8C010000`, resets the vector base and the stack (`8C00F400`), and starts it at `AC010000` [record: [UT diagnosis](cdda-unreal-diagnosis.md)] | K-UI's stage loads the boot program to `8C010000`, runs the disc's own second bootstrap on the stack at `8C00F400`, and enters the program at `AC010000`, as a cold boot enters a boot file [code: `src/loader/retail_stage.S`, `.Lbootstack` and `.Lgame`] |
| Writes `0x20` at `8C0080FC`. The game reads `8C0080F0..8C0080FF` once at start, and acts only on the value 1 [record: [UT study](cdda-unreal-study.md), 1] | The stage puts the disc's boot sectors there. Their bytes `0xF0..0xFF` are sixteen spaces, `0x20` [count: the US `IP.BIN`] |
| Runs on the SDK it started, and masks interrupts before the transfer [record] | Nothing to match. The game starts the SDK itself, as the PAL disc's boot file does: that file is the same game [record] |

`Ginsu.FirstGDDA = 4` is not passed to the game at start. The game's own
Ginsu code writes it when the game hands over to the web browser [record:
UT study, 1].

### 4.5 The US game program on the host

Run in this study on the owner's `UTDC.BIN`, read in place [count:
`tables.txt` D]:

- **K-UI's production launch check** admits it for the CD music reader: a
  record, the pool `8C312CC0..8CFDD000`, no pool refusal, exit family 9.
- **K-UI's reader-admission check** takes that record for the installed
  reader's packaged bytes.
- **The reader's stage checks**, built on the host from its source, pass
  on that record: the replay, the release head, the placement, the
  coherence check and the budget plan.
- The reviewed heap rows for a level change already hold the US program,
  in K-UI (`src/core/vmu_native_heap.c`, about line 938) and in the
  reader (`include/kui/native_heap_restart.h`, line 49) [code]. The
  installed reader's packaged bytes hold that row's SHA-256 [count:
  `tables.txt` D7].

So the row needs nothing new from the reader. The PAL game plays with CD
music after the three UT rounds [console]. The US rows were made beside
the PAL ones and have run on the host only [record].

## 5. Direct start, round 1: the spec

For Opus at high effort. K-UI only. One row: Unreal Tournament (US).

### 5.1 The row

| | |
|---|---|
| Disc (`IP.BIN`) | Product `T15125N`, version `V1.000`, area `U` |
| Boot sectors: the first 32,768 bytes of the data session | CRC32 `FE2B9B73` |
| Launcher: the disc's boot file | `1ST_READ.BIN`, 170,208 bytes, CRC32 `14F8AA93`, SHA-256 `3bc993b6b480feebbc83d1d6c928758cd6ee0db829f552dd0eb658c02aa86c90` |
| Game: the program to start | `UTDC.BIN`, in the root directory, 2,609,020 bytes, CRC32 `46509B88`, SHA-256 `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` |

The row holds no sector number. K-UI finds the game file in the disc's
root directory at each launch.

The owner's card image is this disc [console]: its launch record of
6 December reads `IPCRC FE2B9B73`, `BOOTCRC 14F8AA93` and
`BOOTBYTES 000298E0` (170,208)
(`docs/evidence/cdda-data-word-round-2/console-2026-12-06/reports.txt`).
The bundle's files give the same values [count: `tables.txt` D6].

### 5.2 The table (new shared code, K-UI's builds only)

`include/kui/native_direct_start.h` and `src/core/native_direct_start.c`,
after `include/kui/smash_native_child.h` and
`src/core/smash_native_child.c`:

```c
#ifndef KUI_NATIVE_DIRECT_START
#define KUI_NATIVE_DIRECT_START 0
#endif
struct kui_native_direct_start {
    const char *product,*version,*region;   /* IP.BIN fields, exact */
    uint32_t ip_crc32;                      /* the boot sectors, as map->ip_crc32 */
    uint32_t launcher_bytes;
    uint8_t launcher_sha256[32];
    const char *target;                     /* a root file name, at most 16 characters */
    uint32_t target_bytes;
    uint8_t target_sha256[32];
};
const struct kui_native_direct_start *kui_native_direct_start_candidate(
    const struct kui_game_metadata *metadata);
bool kui_native_direct_start_launcher(const struct kui_native_direct_start *row,
    uint32_t ip_crc32,const uint8_t sha256[32]);
bool kui_native_direct_start_target(const struct kui_native_direct_start *row,
    uint32_t bytes,const uint8_t sha256[32]);
```

- **`..._candidate`** reads no file. It is true, as
  `kui_smash_native_child_candidate` is, for a valid native GD-ROM `IP.BIN`
  that is not Windows CE, whose boot file is named `1ST_READ.BIN`, and
  whose product, version, area and boot file size are a row's.
- **`..._launcher`** compares the boot sectors' CRC and the boot file's
  SHA-256 with the row, as `kui_smash_native_child_menu_owner` does.
- **`..._target`** compares the game file's size and SHA-256 with the
  row.
- A row's target size lies within K-UI's limits for a boot program
  (`KUI_RETAIL_TRAMPOLINE_BYTES`, `KUI_RETAIL_EXEC_MAX_BYTES`,
  `KUI_RETAIL_IMAGE_BOOT_MAX`), and its name fits
  `kui_game_metadata.bootfile`. Check both when the file is compiled.
- The file goes to K-UI's objects in `Makefile.dc` (beside
  `build/dc/src/core/smash_native_child.o`, line 132) and to the host
  tests' `GAMES_RETAIL` list in `Makefile` (line 1015). It goes into no
  reader's recipe.

### 5.3 The route

`src/apps/games_retail.c`, `prepare_source`, and `Makefile.dc`:

- **The switch.** `KUI_NATIVE_DIRECT_START`, default 0 in the header, and
  `build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_DIRECT_START=1`
  in `Makefile.dc`, as for the data-word proof (line 287). K-UI withdraws
  the route by 0, with no new reader.
- **Where it is allowed:** `KUI_NATIVE_DIRECT_START && cdda_reader &&
  !smash_native`. `cdda_reader` (set about line 1289) already means: CD
  music On, Background loading New (X), Virtual VMU Off, a native GDI on
  an SCI card, and no exact adapter.
  - With CD music Off the launcher starts as today. That route works for
    this disc [console] and is not touched.
- **Where it goes:** straight after the Smash Pack block (after its
  `#endif`, line 1681) and before
  `kui_game_image_check(image,map->boot_lba,…)` (line 1682). From there
  on, the boot CRC, the record, the launch check and the launch map all
  see the game program.
- **The steps**, where it is allowed and
  `kui_native_direct_start_candidate(&metadata)` gives a row:
  1. Hash the boot file: `extent_sha_crc(image,metadata.boot_lba,
     metadata.boot_bytes,sha,NULL)`. A read failure ends the launch as the
     boot CRC's does today. This is one more read of 170,208 bytes, on
     this disc only.
  2. If `kui_native_direct_start_launcher(row,map->ip_crc32,sha)` is
     false: log "CD music: this launcher is not the reviewed one; it
     starts as it is" and go on as today. Nothing else changes.
     (`map->ip_crc32` is set at line 1559, on every such launch.)
  3. If RAM patches are on (`patched`): refuse, text A below. The patch
     plan (line 1507) was made for the launcher.
     *Note, 11 December 2026 (the owner's decision): this step cannot
     run. K-UI already refuses RAM patches with CD music On for every
     disc, before any disc read ("RAM patches require a native game with
     CD music Off", `src/apps/games_retail.c` about line 1144), so text A
     never shows. That refusal is accepted in its place
     ([delivery](cdda-f1-f2-round-1-delivery.md)).*
  4. Find the game: `kui_game_metadata_find(&metadata_ops,&metadata,
     row->target,row->target_bytes,&lba,&bytes)`. If it is not found, or
     `bytes` is not the row's, or `lba` is before `map->session_lba+16`
     (the rule line 1501 holds the boot file to): log which, and refuse,
     text B.
  5. Make it the boot program, as `smash_native_boot_target` does:
     `boot_lba` and `boot_bytes` in `metadata` and `map`, and `bootfile`
     in both, cleared first so every byte after the name is zero.
  6. Log "CD music: this disc's launcher is skipped; starting UTDC.BIN"
     (the row's name).
- **The game's hash**, after `native_cache_prepare_repeat` (beside the
  Smash Pack engine check, about line 1980). It costs no further read:
  the record's read of the program fills `source_proof`:
  - if `source_proof.complete` and
    `kui_native_direct_start_target(row,map->boot_bytes,
    source_proof.sha256)` is false: refuse, text B, before any other
    refusal;
  - then today's CD music refusals run as they are, on the game program;
  - if the launch would go on and `source_proof.complete` is false:
    refuse, text B. A direct start never goes on without the game's
    hash.
- **The texts** [design]:
  - A: "CD music starts this disc's game program in place of its
    launcher; RAM patches cannot follow. Turn the RAM patches off, or set
    CD music Off".
  - B: "This disc's game program is not the reviewed one, so CD music
    cannot start it. Set CD music Off".
- **The stored record** needs no change. Its key already holds the
  program's size and SHA-256 (`native_repeat_key`,
  `src/apps/games_native_repeat.inc`), so the game program has its own
  key. A K-UI without the route never asks for it for this disc.
- **The records of a launch** need no change. Both take the boot file's
  name, size and CRC from the launch map [code]:
  - the CD music reader's launch record in `KUI/SURVEY/STREAM.TXT`
    (`src/loader/toy_survey_stage.inc`, read by `tools/toy_survey.py`).
    With a direct start it reads `BOOT UTDC.BIN`, `BOOTCRC 46509B88`
    and `BOOTBYTES 0027CF7C`, beside the unchanged `IPCRC FE2B9B73`.
    **That is the console's witness that the direct start happened**;
  - K-UI's launch report, where the owner has it on
    (`src/apps/games_retail.c`, about line 2189).

### 5.4 What does not change

- No reader, no stage, no worker: the CD music reader stays
  `2169b7ca8619`, byte for byte.
- No menu, no option, no Diagnostics line, no start-up or updater code.
  The change is in the Games loading path only.
- No other disc. The table has one row, and a row applies to one exact
  pair of files.
- The reader's start-up code does not test the boot file's name. It
  copies the name into its launch record. Only the Smash Pack stages
  name a boot file [code: `src/loader`].
- No VGA or TV 60 Hz catalog entry names this disc [code], so nothing
  keyed on the launcher is lost.

### 5.5 Commits

1. **The direct start** (one behaviour change): the table, the route and
   the switch, with their host tests.
2. **The distribution's record of reader inputs**, only if the build's
   comparison shows it must move, with no source change.
3. Then the evidence and the delivery record: documentation only.

### 5.6 Checks (these and no more)

Authored fixtures with one refusal per check. No mutation testing (the
owner's word of 8 December).

1. **The table** (a new host test on `src/core/native_direct_start.c`):
   - the row is found for its product, version, area, boot file name and
     size, and not found when any one of them differs;
   - `..._launcher` is true for the row's values, and false for another
     boot sector CRC and for one changed hash byte;
   - `..._target` is true for the row's values, and false for another
     size and for one changed hash byte;
   - a script of the build's evidence compares the compiled row with
     [5.1](#51-the-row), and with the owner's two files in place.
2. **The route on a card image** (`tests/test_games_native_cdda_route.py`
   with `tests/test_games_native_cdda_route.c`, target
   `make test-games-native-cdda-route`). The test builds K-UI's real
   Games launch code on a card image. Its program is authored, so the
   test supplies the SDK check's answer. In the same way, give its disc
   a second root file and give the test its own row for that authored
   pair:
   - CD music On, New (X), Virtual VMU Off: the game file is the program
     that is read, checked and named in the launch map and the launch
     report; the log has the new line;
   - CD music Off, Virtual VMU On, and Background loading other than
     New (X): today's reads and today's result, with no hash of the boot
     file;
   - the switch at 0: the same as today;
   - a boot file with one changed byte, and other boot sectors: the
     launcher starts as today, with the log line of step 2;
   - the game file absent, and of another size: refused with text B, and
     the card is left byte for byte;
   - the game file with one changed byte: refused with text B after the
     launch check's read, and nothing is started. A stored record for
     that other program may remain on the card, as on the Smash Pack
     route;
   - RAM patches on: refused with text A;
     *Note, 11 December 2026: by the owner's decision (5.3 step 3's
     note), refused by the earlier rule "RAM patches require a native
     game with CD music Off", with today's reads and result at switch 1
     and 0; text A is not reached;*
   - a disc that is no candidate makes exactly today's card reads.
3. **K-UI's launch check tests** (`tests/test_games_native_cache.c`) and
   `make test-native-exit-rules` pass unchanged.
4. **The owner's `UTDC.BIN` in place**, with the production code of the
   build: [4.5](#45-the-us-game-program-on-the-host)'s four results
   again, with the tools the evidence names.
5. **The 426 programs in place** with round 3's harness
   (`docs/evidence/cdda-groups-b-d-after-e1/run_all.py REPO BUNDLE
   HARNESS OUT.json 1ff 8ced3728`): every program as the stored
   baseline. The route does not touch the launch check itself.
6. **Other readers keep their bytes.** Rebuilt before and after: the CD
   music reader by round 3's recipe
   (`docs/evidence/cdda-bd-round/build.sh`) gives `2169b7ca8619`,
   SHA-256 `a53928f7…8b35b8da`; the installed dual `f8807cb16561`, the
   Test 84 dual, the physical root and the 24 Windows CE recipes are the
   same bytes, as round 3's record lists them.
7. **K-UI.** `python3 tools/check_gui_lines.py` from the clean checkout;
   production admission against the exact packaged bytes (`--verify-gui`,
   and the CD music route test with reader `2169b7ca8619`); K-UI
   `1ea24df141e9` rebuilt from its commit gives its delivered bytes.
8. **One independent read** of the code commit against this section.

### 5.7 Delivery

As [F-1's round 1](cdda-f1-pool-table.md#77-delivery): a manual-copy ZIP,
named with the America/Chicago date and time (CST) and the K-UI build.

- `KUI/boot.kui` and `KUI/runtime.kui`, identical: the new K-UI.
- `KUI/SURVEY/STREAM.TXT`, blank (`tools/toy_survey.py blank`).
- `CONTROL/KUI/boot.kui` and `CONTROL/KUI/runtime.kui`: K-UI
  `1ea24df141e9` (kept as
  `docs/evidence/cdda-bd-round/kui-runtime-1ea24df141e9.kui`).
- No reader, no KUP, no bank, no selection record, no settings, no saves.
- The README's first step: confirm the Diagnostics first line names
  `1ea24df141e9` before the copy and the new build after it (no photo),
  and that the CD music reader on the card is `2169b7ca8619`.
- Record the K-UI as `installed` in `docs/gui-lines.json` when the owner
  has copied it.

**With F-1's round 1 or alone** [design]. The two changes touch
different discs: F-1's six programs by hash, and this one disc by hash.
- Together: two commits in one K-UI build, and one console session.
- Alone: a build and a session each.

AGENTS.md asks for a console comparison before the next behaviour change
is stacked. Earlier rounds carried several rule commits in one K-UI
build where each rule touched other discs [record]. This would be the
same case. One build saves a session; two keep each result fully apart.
The owner chooses. This document leans to one build.

### 5.8 The console round

Settings: Background loading New (X), CD music On, Virtual VMU Off. Cold
boot from the copied card.

| Order | Disc | Why |
|---|---|---|
| 1 | The King of Fighters Dream Match 1999 (US) | Control: plays today. Shows the new K-UI changed nothing for an ordinary game. Shared with F-1's round if they go together |
| 2 | Unreal Tournament (PAL) | Control for the game under the reader: plays with CD music today |
| 3 | Unreal Tournament (US) | The row. Start a match, hear the music, change level at least once |
| 4 | Unreal Tournament (US) with CD music Off | The launcher's route is untouched: it plays as on 6 December |

For run 3:
- its launch record in `KUI/SURVEY/STREAM.TXT` must read `BOOT UTDC.BIN`
  and `BOOTBYTES 0027CF7C` (2,609,020). A record that reads
  `BOOT 1ST_READ.BIN` and `BOOTBYTES 000298E0` (170,208) means the row
  did not apply. Run 4 is on the other New reader and shows the
  launcher's own start, as on 6 December;
- play a few minutes past the first level change. PAL's faults showed
  there [record];
- do not choose the web browser in the game's menu. By the record that
  hand-over is not hooked and would restart the console, on the PAL disc
  too [record: [UT study](cdda-unreal-study.md)];
- to end the run, switch the console off. On the PAL disc
  A+B+X+Y+Start went back to the game's own main menu, not to the
  reader's page [console, 7 December].

Send back `KUI/SURVEY/STREAM.TXT` after the round, as in round 3.

### 5.9 Reading a stop

| What the screen shows, on run 3 | What it means | Then |
|---|---|---|
| K-UI refuses with text B | The disc's `UTDC.BIN` is not the row's file | Compare the file's size and hash with [5.1](#51-the-row) |
| K-UI refuses with another CD music text | The launch check refused the game program on the console's copy | K-UI's log names the line; compare with [4.5](#45-the-us-game-program-on-the-host) |
| The launch record names `1ST_READ.BIN` | The row did not apply: the boot file's hash, or the settings | K-UI's log has step 2's line, or CD music was not on the CD music reader |
| A hang, a black screen or a restart at start, with no page | The direct start itself: the game needs something the launcher gave it | Run 4 still plays. A diagnosis for Fable at max (ask first), or withdraw the row with the switch |
| A stop page with only the build line, before the game | The reader's guard at the start-up call: the real call differs from K-UI's record | Compare with PAL's run 2. The same diagnosis |
| The reader's page with a code, in play | The game's own fault class under the reader, as PAL's rounds showed them | Read it as for PAL: [UT round 3](cdda-unreal-round-3-delivery.md) |
| The reader's RETURN page on leaving the game | The exit stop. Expected | — |
| No music, the game plays | The sound driver or the tracks, not the route | Compare with PAL's run 2 |

### 5.10 What the round decides

- **UT (US) plays with its music:** the direct start works. Later rows
  go through [6](#6-more-rows)'s review, one K-UI commit each.
- **It fails at start with no page:** the launcher gives this game
  something that a cold start does not. Nothing else changed, and the
  disc still plays with CD music Off. Withdraw the row or diagnose.
- **It fails in play:** it is the game's own fault class under the
  reader, read as PAL's was.

## 6. More rows

Two more of the twelve are launcher discs of UT's kind [count: file
lists, `tables.txt` A]:

| Disc | Launcher | Game program | Audio tracks | Also needs |
|---|---|---|---:|---|
| Looney Tunes Space Race (PAL) | 108,344 bytes | `SPACERACE.BIN`, 2,217,196 bytes | 13 | — |
| Rogue Spear (PAL) | 169,120 bytes | `RELEASE.BIN`, 3,215,524 bytes | 94 | The larger track map (the roadmap's row 11): the disc has 98 tracks [count], more than the reader's map holds [record] |

Neither game program is on hand. The bundle of 20 November holds each
disc's boot file only. For a row the owner would send, per disc, the
game program and `GINSU.INI`, made with the bundle helper
([startup samples](cdda-startup-samples.md)), for example
`--include SPACERACE.BIN --include GINSU.INI`.

**A row's review** [design]. One reading per disc, on the host:

1. **The launcher's identity**: its size and SHA-256 from the corpus
   record.
2. **`GINSU.INI`**: its first program's command names the game file, and
   its path is the root.
3. **The game file**: in the root directory, a name of at most 16
   characters, a plain program for `8C010000`, within K-UI's size limits.
4. **K-UI's launch check** on the game file admits it for the CD music
   reader, and the installed reader's checks pass on its record:
   [4.5](#45-the-us-game-program-on-the-host)'s results, with the same
   tools.
5. **What the launcher passes.** Read the game's start for reads of
   fixed addresses, as the UT study did for `8C0080F0..8C0080FF`. Each
   must get the same value from a cold start.
6. **PAL screens.** A launcher that asks for 50 or 60 Hz and passes the
   answer on would lose that choice. No such text was seen in the three
   launchers [program: a string search only].
7. **Its heap in play.** Count the game's own heap starts, as the
   [stops study](cdda-d1-stops-study.md) did. A game that starts its heap
   again in play stops on the reader's page, as UT did at a level change.
   It then needs a restart row in the reader. That is a reader round,
   not a K-UI row.
8. **Its sound driver**: one the reader plays beside (MANATEE, NAMIHEI or
   AUDIO64).
9. **Further hand-overs** in play (a browser, a second program): a known
   limit to write down, not a blocker.
   *Corrected 25 December 2026:* for Rogue Spear they are the blocker. It
   restarts itself from the disc before every mission
   ([study](cdda-rogue-spear-study.md)).

A disc that passes 1 to 6 and 8 gets a row: one K-UI commit and one
console run. Where 7 finds a restart, the row waits for the reader's
row.

**Quake III Arena ×2** are outside the twelve. The roadmap counts them
out, because they fail with CD music Off too [console]. Their launcher is
of the same kind, and UT's transfer program is byte for byte theirs
[record]. A direct start might bring them back [inference]. Not designed
here, for three reasons:
- their game programs are in a subdirectory (`QUAKE3/Q3_USA.BIN`,
  `QUAKE3/Q3_EUR.BIN`), so the launcher may also set a directory for the
  game;
- they have not been reviewed as above;
- their failure with CD music Off is on another reader. A direct start
  there is a second route, with its own checks.

## 7. An option: name the reason before launch

Not part of round 1. An option for the owner [design].

Today a hand-over disc that K-UI admits fails after launch: a restart
(UT US before its row; Looney Tunes [inference]) or the reader's page
(Sengoku Turb). K-UI could refuse such a disc first, with the reason and
the setting. This is the UT diagnosis's first fix, and the authorized
"show the reason where it cannot". The text would be on the lines of:

> "This disc starts other programs, which the CD music reader cannot
> follow. Set CD music Off"

It would be a refusal, not a quiet change to the other reader. That is
what the owner's accepted plan says: CD music On where no player can
run "is refused with the reason and the setting"
([plan](cdda-normal-use-plan.md)).

Two forms:

| Form | Covers | Risk |
|---|---|---|
| **A list**, by disc identity | Sengoku Turb; Looney Tunes until its row; Quake III ×2 | None beyond the list. Each entry has a console result or a reviewed launcher |
| **A general test**: `GINSU.INI` in the root and a small boot file | The fifteen discs of `tables.txt` A.2, less the rows | It works by inference. It could block a disc that plays today |

This document's lean: **not now.** Its value is small: a message in
place of a restart, for three or four discs. Decide after round 1's
console result. If it is built, build the list, as a K-UI commit of its
own beside a later row.

One caution: whether Sengoku Turb runs with CD music Off was not tried
([11](#11-not-established)). The message should not promise that it
does.

## 8. The menu and demo discs

Nine of the twelve: Sengoku Turb F.I.D, DreamOn 1, DreamOn HW2, Dreamcast
Express Extra, Dreamcast Generator (J), Dreamcast Magazine GD Vol 3, 5
and 8, and Visual Park.

**A direct start does not fit them.** There is no one game behind the
boot file. The menu is the product, and the player's choice is made
while it runs.

**They stay with CD music Off** [design]. Inside the reader nothing can
be done, for [3](#3-why-the-reader-cannot-stand-down-while-a-game-runs)'s
reasons. Two ways outside the reader were seen. Neither is in scope:

| Way | What it needs | Why it is out |
|---|---|---|
| **K-UI lists the disc's parts** and starts the chosen one directly | A part list per disc, a review per part as in [6](#6-more-rows), and a new choice in K-UI's Games menu | AGENTS.md: no menu redesign. Each part is also a review of a program that is not on hand: Sengoku has 28 program-like files [count] |
| **A chain**: at the hand-over the reader returns to K-UI, which starts the chosen part | The reader must know the part from the file being read, return to K-UI from a running game, and K-UI must take a "start this next" request at start-up | AGENTS.md: no start-up change. A part may also need what the menu passes to it [inference] |

Both would need the owner's own decision to open the menu or the
start-up code, and then a study of their own. The gain is uncertain:
whether these menus and their parts play the disc's audio tracks at all
was not established.

## 9. Reach

Of the brief's twelve soundtrack discs [count, estimate]:

| Discs | Count | Way | State |
|---|---:|---|---|
| Unreal Tournament (US) | 1 | Direct start, round 1 | Spec ready. The host checks pass. Likely to play, about 4 in 5 [estimate] |
| Looney Tunes Space Race (PAL) | 1 | A row | Waits for the owner's files and a review |
| Rogue Spear (PAL) | 1 | A row, and the larger track map | The same, and the map is a change of its own |
| Menu and demo discs | 9 | None in scope | CD music Off |

- Outside the twelve: Quake III Arena ×2 might return by the same way
  [inference].
- The exit rules for group B's seven discs and the layout rule for
  DreamOn 1 are not worth building for CD music: their menus would be
  admitted and then stop at the first part.
- The roadmap's "if F-2 makes disc menus work, the three menu discs may
  come back" does not hold: F-2 found no way for disc menus.

## 10. Worker and stage bytes

| | Bytes |
|---|---:|
| The reader's worker | 0 |
| The reader's stage and low reader | 0 |
| K-UI | One small table file and about forty lines in `prepare_source` [estimate] |

The reader is not rebuilt. The worker's 4 free bytes and the low
readers' room are untouched [record: [F-1](cdda-f1-pool-table.md);
count: `tables.txt` C].

## 11. Not established

- **Nothing ran on a console.** No build was made. No independent
  review was run.
- **What the US game needs from its launcher beyond what was read**: a
  register value or a hardware state at entry. The UT study said the
  same: only a console run settles it.
- **The boot sectors in memory still name `1ST_READ.BIN`** after a
  direct start. Whether the game reads that name was not checked.
- **What the launcher does with `Ginsu.Path`** was not read. For `UTDC`
  it is the root (`\`) [count].
- **The US game's stack at its start-up call.** The host stage check
  was given the boot stack `8C00F400`, not a modelled one. The PAL
  game's console runs cover the same reader code.
- **The reader's US rows** (the level-change restart and the free
  check) are host-tested only. The PAL rows ran on the console.
- **The US game's sound driver file.** The game loads its driver by a
  setting whose default is an AUDIO64 file, and neither disc's file list
  has that file [record: UT study]. The corpus row says MANATEE, from
  the launcher's and the browser's files. The PAL game plays with CD
  music [console].
- **The third exit entry of the US program** (`8C044CFE`) was not read
  again here.
- **`SPACERACE.BIN`, `RELEASE.BIN`, the Quake III game programs and
  their `GINSU.INI` files** are not on hand. Nothing in
  [6](#6-more-rows) was checked on them.
- **Looney Tunes with CD music On** was not tried. Its restart is an
  inference from its launcher.
- **Sengoku Turb with CD music Off** was not tried.
- **DreamOn 1, DreamOn HW2 and the magazine discs with CD music Off**
  were not tried.
- **Whether the menus or their parts play the disc's audio tracks** was
  not established.
- **Which of the two low readers each of these discs gets** was not
  checked. The finding holds for both: neither has the room.
- **The second programs' use of the boot area** could not be reviewed.
- **That the DreamOn menus hand over by the transfer program** is from
  their file lists only.
- **The route test's fixture** (`tests/test_games_native_cdda_route`) was
  read, not run.
- **A general launcher test** ([7](#7-an-option-name-the-reason-before-launch))
  was not measured against the discs that play.

## 12. Running the study's checks again

The evidence folder's [README](evidence/cdda-f2-study-2026-12-11/README.md)
gives the commands. In short:

- the file-list counts and today's launch-check groups come from three
  scripts in that folder, over the bundle of 20 November and the stored
  production run of the F-1 evidence;
- the US game program's four results come from the F-1 evidence's tools
  (`rerun.sh` builds them), run on the owner's `UTDC.BIN`;
- the low readers' room comes from `sh-elf-size -A` on the installed
  reader's two linked low readers.

`tables.txt` holds the outputs. No game bytes are in the folder.

## 13. Model and effort for each next step

Ultracode off for all of them.

| Step | Model | Effort | Notes |
|---|---|---|---|
| Direct start, round 1: the build ([5](#5-direct-start-round-1-the-spec)) | Opus | High | From this spec. It can be one build with F-1's round 1 |
| Its package and delivery record | Opus | Medium | |
| Reading its console result | Opus | Medium | Fable at max only for a failure at start with no page, or a stop at the reader's guard. Ask first |
| A row's review, per disc, when the owner has sent the files ([6](#6-more-rows)) | Opus | High | Then the row: a small K-UI commit |
| Rogue Spear's larger track map | Opus | High | The roadmap's row 11, with its own spec |
| The reason before launch ([7](#7-an-option-name-the-reason-before-launch)), if wanted | Opus | Medium | A list and a text |
| Menu discs ([8](#8-the-menu-and-demo-discs)), only if the owner opens the menu or start-up code | Fable | Max | A study first. Ask first |
| Quake III by direct start, if wanted | Opus | High | A review of both programs and of the CD music Off route |
