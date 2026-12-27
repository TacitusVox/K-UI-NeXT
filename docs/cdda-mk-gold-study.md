<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Mortal Kombat Gold

Study of 27 December 2026. **Built the same day and checked on a PC; not run on a console** ([the build](#as-built),
[its record](evidence/cdda-mk-gold-build/README.md)).
The programs of both US versions were read. **The European one came later the same day and has [its own reader](evidence/cdda-mk-gold-europe-build/README.md)**, not run on a console yet.
Tools and results: [the evidence](evidence/cdda-mk-gold-study/README.md).

## In short

- **Why it stops:** the game reads its sound files from the disc straight into sound memory. Our readers only deliver to main
  memory, so they refuse. It is the fault that Hydro Thunder, Centipede and Roadsters had, in the same Sega routine.
- **The answer:** the one those three play with. The game's own loading routine takes one sector at a time into its own buffer
  and copies it on. The changed routine was run on the PC beside the original, for every sound file: the same bytes arrive.
- **The reader's place needs no memory map.** This game has no memory manager. It lays out fixed blocks once, and the highest
  thing it uses ends at `8CCAAD80`. The reader goes to `8CDB9000`-`8CE00000`, where it already plays TrickStyle.
- **What remains is the launch rules** that [the seven games' study](cdda-b2-seven-games-study.md) worked out:
  one for the controllers, one for the way out.

| Disc | Program | Here? |
|---|---|---|
| US V1.006 ("Rev 1"), the one that stopped on 26 December | T-9701N, 6,326,337 bytes, `8FFA4F89` | yes |
| US V1.001 | T-9701N, 6,290,273 bytes, `556A02EF` | yes |
| Europe | T9701D, 6,327,873 bytes, `5E5E3C93` | yes, since 27 December: [its build](evidence/cdda-mk-gold-europe-build/README.md) |

## The read that is refused

Addresses of V1.006 [program].

- The page's PR `8C04C58E` is inside the SDK's own read call, right after the request with command `11` (hex), a read by DMA.
- The sound library reserves a block of sound memory for a bank (`8C060380`), then has the file read to that address through the
  game's file routine `8C061000`. All whole sectors go in one request; only the last piece goes through a buffer.
- 25 banks, 8,546,932 bytes: `FX`, `MENU` and one for each of 23 characters. The largest is `FX.KAT`, 1,016,312 bytes. Every size
  is a multiple of 4 [the disc list of V1.001; V1.006's was not compared].
- The sound driver `AUDIO64.DRV` goes to main memory first. That is the one page the map saw written, `8CC80000`. The first bank
  comes next [inference: the page does not print the address].
- **CD music Off does not help:** every reader has the same limit, so the game plays with none of ours today.

## The fix, part 1: the loading routine

| Version | Routine | Halfwords changed | At | SHA-256 of the new ones, first 16 |
|---|---|---:|---|---|
| V1.006 | `8C061000` | 34 | `8C061064`, `8C06116C` | `1d9d607946ee34a5` |
| V1.001 | `8C0600A0` | 29 | `8C060104` | `fdb320ff1bd1cf6b` |

- V1.006 copies into sound memory with the library's `acG2Write` (`8C1746DA`). V1.001's older library has none. The game's own copy
  does it there, as it already does for the last piece of every bank. Hydro Thunder (US) has the same form.
- **On the PC** [host]: 45 reads in each version, 32 of them into sound memory, every bank among them. The same bytes, nothing beside
  them changed, failed reads answered as before. No request names sound memory any more. Nothing else jumps into the changed code.
- Every bank is now read sector by sector. In [the model of the first five](cdda-sound-memory-games-study.md#62-what-ran-on-the-pc) that
  made a bank 6 to 9 percent slower at 1 ms for each copied sector; it was not repeated for this game.

## The fix, part 2: the reader's place

- The start-up routine `8C0619C0` adds fixed sizes to the end of the program. The last three blocks start at `8CA83860`, `8CB83A60`
  and `8CC83C60`. Only the last has no stated end: it is the scratch buffer, and only the sound driver uses it.
- The movie player takes one piece from `8CA83860` up. Its size comes from its own function, run on the PC: 2,258,208 bytes.

| V1.006 | Reaches |
|---|---|
| The largest file in either 1 MiB block | `8CC83AC0` |
| The sound driver in the scratch buffer | `8CC89C60` |
| A movie | **`8CCAAD80`** (V1.001: `8CCA20A0`) |
| The reader | `8CDB9000`-`8CE00000`, 1,080 KiB higher |

- The code loads three other constants from that range, all in library start-up code: `ACC00000`, `0CFF0000` and the end of RAM,
  `0CFFFFFF`. None is in the reader's place. Values inside the game's data were not judged one by one.
- **This rests on the code, not on a map.** The map of 26 December agrees as far as it goes: `8CCA0000`-`8CE00000` was unwritten.

## What else was checked

- **CD music player:** both versions' `AUDIO64.DRV` and the common `MANATEE.DRV` are among the drivers it was proved on
  ([record](evidence/cdda-background-test-90/survey-driver-check.log)).
- **Program size:** 6.3 MB. K-UI loaded V1.006 and started it on 26 December [console].
- **Tracks:** 53 on the disc. The map of its parts fits if the data is not badly split on the card.

## The build

On the readers and K-UI of [the last round](cdda-b2-build.md). One change per commit:

1. **Reader:** a switch of its own, off by default, with the two lists of rows (from `mk_rows.py`, never by hand) and two rows in
   `b1_arena_plans[]`: hook load `8C05D700` (V1.001 `8C05CFE0`), call `8C05D702` (`8C05CFE2`), literal `8C05D7B4` (`8C05D094`), target
   `8C046114` (`8C045B94`), place `8CDB9000`, `0x47000` bytes. **A new reader file,** `retail-native-cdda-mk.kui`: `TOY_B2_ARENA`,
   the memory-fit rows with their own size, and the page for a refused disc call.
2. **K-UI, controllers: rule D15,** pinned to these programs by size and SHA-256. The buffers must come out as `AC1806E0` / `AC18C700`
   (V1.001 `AC17E480` / `AC18A4A0`).
3. **K-UI, way out:** one reviewed load each, `8C05E460` (`8C05D8C0`), in the form South Park Rally has. The game takes it only if a
   flag in its own file is 0, and the file sets it to 1.
4. **K-UI, route:** the two discs to the new file. A missing or different file refuses the launch.

**Checks** (planned)**:** those of the last round. All accepted readers rebuild to their bytes, the linked reader writes exactly the wanted rows, K-UI's
launch check on both real programs, first and repeat, and no other answer moves. One independent read.

**Console:** one launch, V1.006. CD music On, New (X), RAM patches and virtual VMU Off. Menus with their sounds, two fights with different
characters, and a movie left to run. V1.001 only if the owner has that disc on the card. No control: only named programs change.

| What the owner sees | What it means |
|---|---|
| Sounds, voices and music | Accept it |
| K-UI refuses the disc | Rule 2 or 3, or the file: K-UI's text says which |
| A page for a refused disc call | Another kind of read; the page names the place |
| It hangs or a picture breaks, no page | The memory reading above missed something: a map is needed after all |
| Fights start late | The banks load slower than the model |

**Odds that it plays with music** [estimate]: 0.65. The two versions stand or fall together.
**Europe:** [done](evidence/cdda-mk-gold-europe-build/README.md). Its code lies where V1.006's does; one address in its rows differs.
**Model and effort:** Opus, high, for the build and the independent read; medium for the package and the records. No Fable, ultracode off.

## As built

- Reader `8ad13adec18f`, file `retail-native-cdda-mk.kui`; K-UI `bb1e4616e537`. The changed code is exactly the one of part 1, the place that
  of part 2.
- **One correction to step 2:** the controller library is the early kind (`EARLY_V1`), not the later one the study had assumed. K-UI and
  the reader now say so. The two buffer addresses came out as the study wants them, in both versions.
- **No stored launch record:** as with every rule of this kind, K-UI checks the whole program at each launch. It is 6.3 MB, so the start takes
  a little longer than a game of 1 or 2 MB, the first time and every time.
- **The same file carries [South Park Rally (US)'s fix](cdda-south-park-lock.md).** The two do not touch each other: every row asks for its own
  program's size and SHA-256.

- **Known and left:** V1.006 would drop the last piece of a sound bank whose size is not a multiple of 4, and quitting from the game's own menu may end
  in a page with code 46 or 47 ([the independent read](evidence/cdda-mk-gold-build/README.md#the-independent-read)).

## Console, 27 December 2026: not the fix yet

The owner sent two pages of V1.006, both from readers without the fix: the RAM-map reader `51494846b661` (GD STOP), and with CD music and
Background loading Off the Standard reader `9209cc9e1e42` (command `11`, reason `7`, PR `8C04C58E`). They repeat the two pages of 26 December.
The fix acts only with CD music On and Background loading New (X); that launch is still to come.

## Console, 27 December 2026: V1.006 plays, with short dropouts; V1.001 refused by K-UI

The owner, K-UI `bb1e4616e537`, reader `8ad13adec18f`: "One of the Mortal Kombat Gold games worked but audio would cut out occasionally.
South Park worked fine" ([reports](evidence/cdda-mk-gold-build/console-2026-12-27)).

**V1.006 (Rev 1): the fix works. The dropouts are the game taking the music's two sound channels.** [console]

| In the report | Mortal Kombat Gold | South Park Rally |
|---|---|---|
| Music | about 180 s | about 321 s |
| Music buffer ran dry | 0 | 0 |
| Channels taken by the game, given back | **14, 12** | 12, 12 |
| Silence before the music came back, sum | 7.4 s, 0.6 s a time | 8.7 s, 0.7 s a time |

- So this is not Fire Pro's fault (a dry buffer), and that fix would do nothing here.
- The reader marks the sound driver's channels 62 and 63 as playing, so that the driver passes them by. This game takes them all the same:
  it must choose its channels itself, as Toy Commander does. [inference]
- **What would fix it:** find the game's own channel table in both programs and keep the two channels out of it, as
  [Test 100](cdda-background-test-100.md) did for Toy Commander (7 takes before, 0 after). Not studied for this game, nothing built.
- South Park Rally has the same takes, and the owner heard nothing wrong. It stays as it is.

**V1.001 (the one without "Rev 1"): K-UI had too little free memory to hold the 6.3 MB program for its check.** Two launches, both ended "preparation
failed". The report has the program read once but no "executable" lines, which only a program held whole gets; read in
pieces it can only pass with a reviewed row, and this one has none. [console, code] The room is close to the limit: the same disc was held on
the same K-UI with the RAM-map reader, and the slightly larger V1.006 with this one. What had used the memory is not known.
- **To try now:** switch the console off and on and start this disc first, without browsing.
- **What would fix it:** a reviewed launch record for each of the two programs, as Stunt GP and Expendable have. K-UI only; the reader does not change.

## The fix of 27 December 2026: accepted on the console the same day

Reader `dfd2c53fd015`, K-UI `5ea69e1572cb` ([build](evidence/cdda-mk-gold-channels/README.md)). Both causes above have their fix.

**1. The game keeps off the music's two channels.** [code; run on the game's own routines]

| | How it picks a channel | Change |
|---|---|---|
| V1.006 | Each sound takes the next one, 0 to 63 and round again | The round ends at 61: `8840` to `883E` at `8C0606D4` and `8C060858` |
| V1.001 | Each sound takes the first free one | The search ends at 61: `60D3` to `E03E` at `8C172F9E` |

- 1,300 plays through each program's own routines: V1.006 took the two channels 34 times before, never after. V1.001 took them only with 62 sounds
  playing at once, and never after ([run](evidence/cdda-mk-gold-channels/results/channels.txt)).
- The cost: 62 sounds at once instead of 64.
- The movies have a sound driver of their own, which passes marked channels by. They are unchanged.

**2. K-UI knows both programs.** Each has a reviewed launch record, as Stunt GP and Expendable have, of a new kind for a game without a memory
allocator. K-UI reads the program in pieces of 33 KB and compares its size, CRC-32 and SHA-256; it needs no 6.3 MB of free memory, and no
longer works through the whole program at each launch. The reader still checks the record on its own copy of the program.

| Result | Meaning |
|---|---|
| No dropouts, `TK` 0 in the report | Fixed |
| A break only around a movie, `TK` a few | Fixed as far as this goes. The game's library closes all 64 channels when it shuts its sound down (`8C1727AA`; V1.001: `8C171688`); the edits do not touch that |
| Dropouts in fights with `TK` above 0 | Something else in the game takes the channels: another route than the two play routines |
| Dropouts with `TK` 0 | Another cause; the report's other counters say which |
| V1.001 refused again | Not the memory for the program; the page and `launch-timing.txt` say what |

**Console, 27 December 2026.** The owner: "Mortal Kombat worked." Both versions, K-UI `5ea69e1572cb`, reader `dfd2c53fd015`
([reports](evidence/cdda-mk-gold-channels/console-2026-12-27)):

| | V1.006, before | V1.006 | V1.001 |
|---|---|---|---|
| Music | about 180 s | about 226 s | about 146 s |
| Channels taken by the game (`TK`) | 14 | **0** | **0** |
| Music buffer ran dry | 0 | 0 | 0 |
| K-UI's preparation | 17.5 s | 13.1 s | 12.8 s (refused before) |

## Not established

- Anything on a console beyond the stop itself.
- That no later part of the game asks for something the reader refuses. The file routine and its callers were read, not every
  caller of theirs.
