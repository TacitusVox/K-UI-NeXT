<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Stragglers for 3.0: the study

1 January 2027. A study only: nothing is built, and no reader, K-UI or setting is changed. It answers which of the games that still fail,
misbehave or lack their CD music are realistic for 3.0 by Sunday 3 January, what each needs, and which wait.
The short version for the owner is the document "Straggler games: what can make 3.0". This file is for whoever builds.

Tags: [program] read in the game's program; [PC] run on a PC with K-UI's or the reader's own code; [code] K-UI's source; [console] the owner's
runs; [inference] a conclusion not shown directly.

Base for a build: the newest K-UI line, `claude/project-thread-cm51px` (it has the pack work and NBA Showtime's `cd5c23ea`), with `GUI_PACK_ROUTE=1`
as in the owner's test K-UI.

## 1. The answer

| Round | Games | Discs | Where the change is | Precedent | Odds at first launch |
|---|---|---:|---|---|---:|
| 1 | Ready 2 Rumble Boxing | 6 | Short-start rows in K-UI; one halfword per disc in a new reader file | 4 Wheel Thunder [console]; NBA Showtime (built, not run yet) | 0.75 |
| 1 | Sydney 2000 | 8 | One exit rule in K-UI | The other exit rules | 0.75 |
| 1 | Discs that begin with a launcher | 6 | Six names in `src/core/pack_route.c` | Dream On on the stand-alone New reader [console] | 0.9 |
| 2 | NBA Hoopz | 2 | Rows in K-UI and in a new arena reader file | Mortal Kombat Gold [console] | 0.6 |
| 2 | Sega Worldwide Soccer 2000, Euro Edition | 3 | Rows in both, and a short list in both for the controllers | UEFA Dream Soccer [console] | 0.6 |

The odds are estimates. All identities, sizes, hashes and changed halfwords: [rows.tsv](evidence/stragglers-for-3.0/rows.tsv), made by
[rows.py](evidence/stragglers-for-3.0/rows.py).

## 2. Ready 2 Rumble Boxing

Three tracks, 307 s; T9704D 50 and 05, HDR-0051, and two US pressings of T9704N. A sixth disc, T9704N with the area `JUE`, has one track of 32 s.

**What stops it.**
1. K-UI answers POOL_OVERLAP. The last 8,224 bytes of each program are zeros, and the game's memory pool begins 32 bytes into them [program].
2. Behind that, the reader's first controller check would stop it. The start-up stores an uncached lock pointer: halfword `2422`, 0x34 bytes before
   the heap call. The library is the one of NFL Blitz 2000, Hydro Thunder and NBA Showtime [program].

**What it needs.**
- K-UI: six rows in `src/core/native_short_start.c`, each with the program 8,224 bytes shorter. No other change there.
- Reader: six rows of one halfword (`2422` to `0009`) in `include/kui/game_memory_fit_catalog.inc`, behind a switch of their own, as
  `KUI_NATIVE_NBA_SHOWTIME` has. The recipe is sm3's without `TOY_NBA_SHOWTIME`; `TOY_SOUND_ROWS2` isn't needed.
- K-UI: a `trial` reader and six rows in `src/apps/games_cdda_trials.inc`, and the file's name in `src/apps/problem_report.c`.

**Mind this:** after a short start the launch map, the boot CRC and the record all see the short program (`src/apps/games_retail.c`, "Short start").
So the reader's rows carry the **short** size and CRC-32, and the short-start rows carry the long size beside the short one. K-UI's trial rows are mixed: K-UI
picks the reader by the file's **whole** size before the short start, and compares the CRC-32 and the SHA-256 of the **short** program after it. (Corrected while
building, 1 January 2027: this paragraph first asked for the short size there too, and K-UI would then have refused all six discs for their size.)

**Shown on the PC.**
- With the short program, all six are READY on the everyday reader `39945c20773a`, at the first and at the repeat launch.
- The reader's first controller check refuses all six without the halfword and accepts all six with it ([first-check.txt](evidence/stragglers-for-3.0/first-check.txt)).
- The game ends its CD stream if the drive's status isn't 3 after a PLAY by sector. The reader answers 3 (`src/loader/toy_cdda_player.c:433`) [code].
- Its sounds don't go straight to sound memory, so NFL Blitz's sound fix isn't needed [program].

**Open.** `BOXING.RAT` (455 MB) isn't on hand, and without it the PC run ends after about 28 screens. The game takes whatever memory is free, and its movies
switch the sound driver.

## 3. Sydney 2000

Two tracks, 200 and 244 s, asked for from about twelve screens. Eight discs: T36808N, T36808D 03, 05, 06, 09, 13, 18, and T1237M.

**What stops it.** "SDK not recognized", from the exit check alone. At `8C01B4A4` the program carries a second start routine, the GNU compiler's,
with a load of the boot entry `8C008300` at `8C01B4C8`. `early_consumers()` in `src/core/vmu_native_exit.c` refuses every load of that entry which it
can't place. Nothing reaches this routine: there is no branch into it and no pointer to it, only two pointers to its halt loop at +48. The real start is
at `8C15BE2C` [program].

**What it needs.** One rule in K-UI, tried in a scratch copy: [sydney-2000-exit-rule.c](evidence/stragglers-for-3.0/sydney-2000-exit-rule.c). It wants
exactly one such routine, all its witness halfwords, and no way into it, and then runs today's check with that one load passed by. One trap is already in
it: `BED0` at `8C01B71A` looks like a branch into the routine, but it is half of the constant `BED00000`, which a PC-relative load names.
- Call it in `src/core/vmu_native_resolution_cache.c` where the checks with a rule bit stand, never for a deferred controller start-up.
- No reader changes. The reader takes the exit record from K-UI (`src/loader/vmu_native_passive_stage.inc:393`) and doesn't search again [code].
- It needs a rule bit, and only the CD music readers have one. So with CD music Off and Background loading New K-UI goes on refusing Sydney 2000 and asks for
  Background loading Off, as today [PC]. (Corrected while building: this line first said that the stand-alone New reader takes it at these settings.)

**Shown on the PC.** Over all 729 programs, nine answers change and 720 answers and records stay the same
([launch-check.txt](evidence/stragglers-for-3.0/launch-check.txt)). The nine are the eight discs and Dragon's Blood (T12503D 50), which has no CD music.
A run of 400 million steps, about 250 screens, read the same files with and without the reader, had no refused read, and wrote nothing into the reader's memory. The
game takes the largest free block of its 12.9 MB pool, so it adapts to the smaller one.

**Open.** The replay of the first controller check stops too early for this library version (pd 1.09). It says the same about Super Speed Racing,
which played with music on the console, so it counts neither for nor against.

## 4. Discs that begin with a launcher

At the default settings (Background loading New, CD music Off) K-UI gives a disc the reader that lies in the game's free memory, if its first program passes the launch check.
On these discs the first program is a small launcher. The real game is then loaded over the reader.

| Disc | Product | Name for the list |
|---|---|---|
| Rogue Spear (US) | T40402N | `T40402N` |
| ESPN NBA 2Night (US) | T9505N | `T9505N` |
| Striker Pro 2000 (US) | T15111N | `T15111N` |
| UEFA Striker (Europe) | T15102D 50 | `T15102D` |
| Quake III Arena (Europe) | MK-5106150 | `MK51061` |
| Resident Evil 3 (Europe, French and Spanish) | T7021D 72 | `T7021D72` (the other languages start with the game) |

- Quake III (Europe) restarted this way on 28 November 2026 and runs with Background loading Off ([record](cdda-background-test-89.md)) [console].
- For the other five it is [inference]: their first programs are READY on the default New reader [PC]. Rogue Spear, NBA 2Night and Rush 2049's demo have the same launcher,
  and the demo is on the list already ([library table](library-compat-world.md)).
- Three of them were on the pack list and were taken off on 1 January, because no console had run them (`091e2388`).
- The fix only works in a K-UI with `GUI_PACK_ROUTE=1`, which is 0 by default. The pack thread owns these files, so agree on it first.
- The stand-alone New reader lies below the game and plays no CD music. None of these six has a CD music reader today, so nothing is lost.
- Uncertain, not listed: Gundam Side Story 0079 (T13301N, T13302M, T13303M, 610-7160), JoJo's Bizarre Adventure (T1206N), Street Fighter III
  Double Impact (T7006D 50).

## 5. The games with their own memory manager

Both start their own pool directly behind the program. The reader takes the first 0x47000 bytes of it, and one or two changed halfwords make the game begin
after them. That is V-Rally's, Quake III's and Mortal Kombat Gold's way. These games need a reader of the arena family (`TOY_B1_ARENA=1`,
`TOY_B2_ARENA=1`; recipe of [Mortal Kombat Gold](evidence/cdda-mk-gold-build/README.md)), so one new file for all five.

Rows for `b1_arena_plans[]` in `src/core/vmu_native_heap.c`, in its own column order:

| Program | load | call | literal | target | place |
|---|---|---|---|---|---|
| NBA Hoopz (US), 11,634,177 bytes | 8C058488 | 8C05848A | 8C05853C | 8C0348A4 | 8CB48600 |
| NBA Hoopz (Europe), 11,683,073 | 8C058488 | 8C05848A | 8C05853C | 8C0348A4 | 8CB54500 |
| Worldwide Soccer V1.200, 1,089,680 | 8C081E50 | 8C081E52 | 8C081F94 | 8C0F64C8 | 8C197600 |
| Worldwide Soccer V1.300, 1,089,744 | 8C081E50 | 8C081E52 | 8C081F94 | 8C0F6508 | 8C197640 |
| Euro Edition V1.030, 1,386,340 | 8C08A49A | 8C08A49C | 8C08A5DC | 8C10EDD8 | 8C1FD840 |

With these rows and the controller entries below, all five launch records are complete and replay to themselves
([arena-records.txt](evidence/stragglers-for-3.0/arena-records.txt)), no address in them lies in the reader's place, and the place stays clear of the start-up program
at 8CE00000. The reader's first controller check then accepts all five [PC].

### 5.1 NBA Hoopz

One track of 71 minutes.

- **Controllers:** the call at `8C0584A2` has the shape of layout rule D15 (Mortal Kombat Gold). It needs two entries in the rule's list and the place `0x48498` in
  `uniform_mk_gold_root()`. Buffers: US rx `AC0FA3E0`, tx `AC106400`; Europe rx `AC0FFD60`, tx `AC10BD80`.
- **Memory:** the manager (`8C064B60`) is started at `8C0587E0` from the program's end plus `00020000` (`8C0588C0`). That constant becomes `00067000`.
- **Size:** 11.6 MB is no obstacle. Large rows of kind ARENA hold a record made on a PC (`tools/native_large_rows.sh`, `src/apps/games_native_large_rows.inc`), as
  for Mortal Kombat Gold at 6.3 MB. K-UI has such rows for programs of 11.4 MB already.
- **Exits** by today's check (family 4). **Sound driver** `MIDIDA.DRV` is among the proven ones.
- **Sounds** go to main memory first, so no sound fix. The reader's two sound channels (62, 63) would only be met with about 62 sounds at once. Mortal
  Kombat Gold V1.001's one-halfword limit is the remedy if it happens.
- **Open:** how full its pool of 4.9 MB gets, and whether it plays by track or by sector. The reader answers both.

### 5.2 Sega Worldwide Soccer 2000 and Euro Edition

Tracks of 245 and 328 s; the Euro Edition has one of 291 s. European discs only, 50 Hz.

- **Controllers:** the buffers hang on register R14, as in UEFA Dream Soccer. Today that form is tied to this one game by `uefa_image()`, in discovery and in
  the reader's bind (`src/core/vmu_native_layout.c`). It becomes a list. Without the bind's part the reader would refuse the first controller transfer; with it, it accepts [PC].

| Program | R14 loaded at | R14 | rx, tx from R14 | size constant | words read back | driver family |
|---|---|---|---|---|---|---:|
| V1.200 | 8C081D9A | 8C11E1B8 | +0, +C020 | at 8C081E7C | 8C081E04, 8C081FB0 | 2 |
| V1.300 | 8C081D9A | 8C11E1F8 | +0, +C020 | at 8C081E7C | 8C081E04, 8C081FB0 | 2 |
| Euro Edition | 8C08A3A6 | 8C166B40 | +20, +C040 | at 8C08A4C8 | 8C08A408, 8C08A5FC | 1 |

- **Memory:** the manager starts on first use, at the word that holds the program's end. That word goes up by 0x47000 (two halfwords).
- **Exits** by today's check (families 10 and 9). MANATEE sound drivers, as in UEFA Dream Soccer.
- **Room:** 15,108,608 bytes (Euro Edition 14,690,240) before the reader takes 290,816. UEFA Dream Soccer plays with 14.4 MB less about 324 KB.
- **Open:** the commentary (`BIGSAMP.AI8`, 495 MB) is read during matches, beside the music.

## 6. What waits, and why

| Game | Reason |
|---|---|
| Input lag (Vigilante 8: Second Battle, Vanishing Point, Disney Magical Racing, Speed Devils Online) | No cause. The music's work is 5.1% (Vanishing Point) and 5.5% (Speed Devils Online, 0.92 ms a frame) of the time. One race with CD music Off is the first step ([shelved.md](shelved.md)) |
| UEFA Striker, Striker Pro 2000 (3 tracks, 16 min) | Menus and matches are separate programs which replace each other. `GAME.BIN` and `FRONT.BIN` are needed first |
| Pro Mahjong Kiwame D (T16801M, 1 track, 32 min) | Two new rules for one game: its controller call at `8C036778` has no known form, and its heap start is reached through a jump (`8C03984E` to `8C038868` to `8C062FC4`) with the pool taken from a system call |
| Super Euro Soccer 2000 (T15006M) | 118,354 bytes of real data lie inside the pool |
| Soldier of Fortune (T40212N, T17726D 50) | Two direct-start rows would do (`SOF.BIN` is READY), but only the menu tune is on the CD tracks (level music is ADX files), the three opening movies would be skipped, and the tune could be one track off, because the launcher passes the first track's number |
| Piacarrot 2.5, Konohana True Report, Aero Dancing i (2), Shenmue, the baseball games | Other library versions, or a pool of 512 KB. For most it isn't settled that they ask for CD audio |
| KISS Psycho Circus (US) | Needs 985 KB beside the music reader and has 844 KB |
| Ducati World (US) | Each race is a new process; the player stays bound to the first ([record](wince-cdda-ducati-repeat-test.md)). The owner chose to leave it |
| Wild Metal | Plays MIDI ports of `SNDCORE.DLL`, without DirectSound; needs another player |
| TrickStyle, Rogue Spear, KISS (Europe) | 50 Hz, the PAL thread |
| Panzer Front (T2102M) | Black screen on the New reader, CD music On and Off. Never recorded with Background loading Off |
| Hydro Thunder, Speed Devils | White flashes while loading; slow loading. Speed Devils' streams run without the reader's helper timer, which is a lead and not a cause ([record](cdda-speed-devils-pal-stop.md)) |

Nothing to fix: Deep Fighter (its first missions ask for no track), Nasubi no Heya (slow with every setting, parked), Sega Extreme Sports (Europe; one
stop, never again), Monaco (Europe; fails only with Background loading Off), Maken X, Kitahe Photo Memories and Seimataisen (never ask).

## 7. Building it

One change per source commit, docs and evidence apart.

**Round 1** (about an hour; NBA Showtime's reader took about 50 minutes):
1. K-UI: Sydney 2000's exit rule, with the 729-program comparison as its check.
2. Reader: Ready 2 Rumble's rows behind a switch, then the recipe. Prove that every other CD music reader keeps its bytes.
3. K-UI: the short-start rows, the trial reader and rows.
4. K-UI: the six launcher names, agreed with the pack thread.

Console, one disc per game: Ready 2 Rumble (US), one fight; Sydney 2000 (US), one event; Rogue Spear (US) or NBA 2Night (US) with CD music Off. No control:
host checks show the other programs unchanged.

**Round 2** (about an hour and a half): the arena reader with both games' rows, the soccer list in the reader's bind, then K-UI's rows, the large rows and the trial rows.
Console: NBA Hoopz (US), Worldwide Soccer V1.300.

K-UI grows by about 2 KB and then 3 KB (estimates; most of the 3 KB is NBA Hoopz's two stored records). Nothing goes on by default before its console run.

## 8. Limits

- Everything above is from the programs and from PC runs. Nothing ran on a console.
- The games' data files aren't on hand, so what a fight or a match needs in memory isn't known.
- The launch-check comparison covers the 729 programs on hand. The regular US library isn't among them.
- The trial code for sections 3 and 5, with its tools, is in the project files, `straggler-study/`. It is scratch work with trace output, not for merging.
