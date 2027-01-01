<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why NFL Blitz 2000 and Arabian Nights failed: the checks

For [the diagnosis](../../cdda-few-tracks-failures.md), 1 January 2027. Everything here ran on a PC. Nothing was built.
No game bytes, listings or disc files are in this folder. Tags: [console], [PC], [code], [program] read in the program.

## The model

`../cdda-roadsters-drawing-buffer/make_emu_rd.py` with its `rd_hw.inc`, changed in two steps:

1. `rd_hw-whole-disc.patch`, before the model is written out: the disc holds every file name of the inventory, with directories, and
   files not on hand read as zeros. It reports a read whose target is outside main memory (areas `0C`, `8C`, `AC`), which `guest()` in
   `src/core/retail_gd.c` refuses. The G1 revision register answers as on a retail console.
2. `model-later-changes.patch`, on the written model:
   - `8C00FC00` to `8C00FFFF` is cleared before the start, as every disc's own second bootstrap does;
   - the disc has a path table;
   - DMA into sound memory works, with its interrupts;
   - `EMU_SND` gives two words that the sound driver would answer, because the driver itself is not run;
   - `EMU_ROM=N` fills the start-up ROM with made-up words.

Without these, Pro Yakyu Team o Tsukurou V1.007, Tetris 4D, Magic: The Gathering and games with `MANATEE.DRV` stopped early in the
model, not in the game.

In an empty folder outside the repository, with `E` as `docs/evidence` and `H` as this folder:

    cp $E/cdda-roadsters-drawing-buffer/make_emu_rd.py $E/cdda-roadsters-drawing-buffer/rd_hw.inc . && patch -p1 < $H/rd_hw-whole-disc.patch
    python3 -I make_emu_rd.py $E/cdda-looney-tunes-l1-build/h8-rerun/model/emu.c emu_rd.c
    patch -p1 < $H/model-later-changes.patch && gcc -O2 -o emu_rd emu_rd.c -lm

`EMU_LEASE` takes the reader's 290,816 bytes from the game's pool, as the reader's stage does. `sweep.py` runs programs with and without
them. `standin.py` makes stand-ins for pictures and sound indexes that are not on hand.

## Reads into sound memory

The first read outside main memory, each in the program's own start:

| Program | The read | Screens in | Then |
| --- | --- | ---: | --- |
| NFL Blitz 2000 US V2.000 (`8781A65E`) | `PLAYERS.KAT`, 264 sectors to `00810000` | 45 | `GENERIC`, `TKPERM`, `CURSORS`, `INTRO` |
| NFL Blitz 2000 US V1.002 (`3209E0DF`) | `AUDIO64.DRV`, 10 sectors to `00900000` | 36 | `PLAYERS` and the same four |
| NFL Blitz 2000 Europe V1.006 (`F58D2338`) | `PLAYERS.KAT`, 264 sectors to `00810000` | 45 | the same four |
| NFL Blitz 2001 (`247C466E`), with stand-ins | `PLAYERS.KAT`, 272 sectors to `00820080` | 112 | `GENERIC`, `CURSORS` |
| NBA Showtime (US and Europe, one program), with stand-ins | `BALLETC.KAT`, 197 sectors to `00820080` | 102 | `CURSORS1`, `TUNTRAN5`, `PLAYERS`, `STARTUNE` |
| Arabian Nights (`2555B9C2`), its 8 MB request made smaller, with stand-ins | `COMMON.KAT`, 488 sectors to `00820080` | 86 | none in this run |

The other 32 programs made none in their run.

## How the console's pages fit

The pages do not print the request. But each time a game gives a block of memory back, the reader notes its address (AT and VALUE, with
the reader's own block as EXPECT). Its full checks of the controllers, mostly at the start, leave the controller bus's start register there
instead [code: `kui_vmu_native_readonly_release_check`, `boundary_read`]. So the page tells how far the game had come:

| | On the page [console] | In the run [PC] |
| --- | --- | --- |
| NFL Blitz 2000, 1 January | AT `A05F6C18`: the register. No block came back after the last full check | No block comes back before the refused read. The first one comes right after the sound files |
| NFL Blitz 2001, 11 December | AT `8CB2A840`, EXPECT `8C494000` | `8CB2A840` is the only block that comes back before the refused read. The next comes after all three sound files. The reader's block is at `8C494000` |

So NFL Blitz 2001 stopped in the stretch that holds its first sound read. NFL Blitz 2000's page fits the same, less exactly.

## Requests that fail beside the reader

| Program | Pool | Requests | Without the reader | With it |
| --- | ---: | --- | --- | --- |
| Arabian Nights | 15,294,720 | `641900` and `AC00` for drawing, `4000`, then `800000` | all granted, 266,976 bytes left | the 8 MB request (`8C06A092`) gets 0 |
| Mr. Driller J V1.002 (T1402M, 936,608 bytes) | 14,644,032 | among them one block of `DD4410` | all granted, 115,552 bytes left | that block (`8C0C72E4`) gets 0 |
| Record of Lodoss War J V1.001 | 11,120,384 | `9B9F60`, then `E0CB0` | both granted, 672 bytes left | the second (`8C2AD046`) gets 0 |

- **Arabian Nights:** the 8 MB block alone misses by 5,280 bytes. With the 18,540 bytes its sound driver asks for next, 23,904 are
  missing. The failure comes before the game's first disc request.
  - Then it cannot open `audio64.drv`, and ends in a loop that it has for that case: `8C0A5F2E`, a branch to itself. In 250 screens it
    made no disc request and drew nothing, and still read the controllers 217 times. That is the console's report.
  - The same with eight made-up contents of the start-up ROM, four of them on the last model. With an empty ROM it prints "MAIN out of
    Handles." instead.
  - The report's counters are all 0, so it had not even read its directory: eleven sectors one after another, which would have opened a
    read-ahead window and counted.
- **Mr. Driller (Japan)** asks for its one large block by a fixed number (`8C04E768`) and does not check the answer. 175,328 bytes are
  missing. It then draws 0 frames instead of 206; with made-up ROM contents it crashes.
  - Any reader with a block in the game's pool meets this, so also Background loading New.
  - The US disc (T1402N) plays on the console with a block of the same size, so it must ask for less [inference]. It and the European
    disc (T7020D) were not on hand.
- **Lodoss War** takes the whole pool but the 920,452 bytes (`E0B84`, one word at `8C01073C`) that it leaves for the drawing lists, so
  290,208 bytes are missing. It then draws 0 frames instead of 111.
- **Changed on private copies, in the model only:** Arabian Nights with `7F0000` in place of `800000` (the word at `8C06A114`) and
  Lodoss War with `128B84` in place of `E0B84`. Both then get every request, nothing writes into the reader's memory, and they draw 3 and
  111 frames, as without the reader.

## All 39 programs

The 32 accepted programs of the study, and seven copies of games that already play. 250 screens each, or until the program stops.

- **Requests that got nothing:** only the three above.
- **Reads outside main memory:** only NFL Blitz 2000 without stand-ins; with them also NFL Blitz 2001 and NBA Showtime.
- **Writes into the reader's memory:** none, in all 39. The count works: without the reader the games write there themselves, for example
  from 20 places in Mr. Driller and 31 in F1 World Grand Prix II.
- Fighting Force 2, Omikron, F1 World Grand Prix II and Sega Extreme Sports (Japan) fill their pool too, but they first ask how much is
  free, so they fit.

| Regular games still on the test list | Left beside the reader | Frames with and without it | How far it ran |
| --- | ---: | --- | --- |
| Memories Off Complete V1.000 | 7,463,552 | 214, 214 | first screens |
| Prismaticallization V1.001 | 4,943,968 | 206, 206 | first screens; sound bank and pictures loaded |
| Magic: The Gathering V1.011 | 9,069,760 | 223, 223 | first screens |
| Pro Yakyu Team o Tsukurou V1.007 | 1,850,720 | 2, 2 | to `LOGO.BIN`, a part of the program that is not on hand |

Parts that these programs load later do not reach the reader either, which sits at the bottom of the pool [program]: Magic puts its
seven (`MODULE/*.BIN`, up to 1.29 MB) at `8C279A18` and gives them the memory up to `8C600000`, where its pool begins. Pro Yakyu puts
its first two at `8C660000` and `8C200000`; its pool begins at `8CC80000`. The discs of the other two hold no second part of the game,
only a web browser on Memories Off Complete.

| Copies of games that play | Frames with and without the reader |
| --- | --- |
| Bangai-O (Japan) | 208, 208 |
| Sega Extreme Sports (Japan) | 60, 60 |
| King of Fighters Dream Match 1999 (Japan) | 11, 11 |
| Sega GT trial version (Japan) | 3, 3 |
| F1 World Grand Prix II, ChuChu Rocket (Japan) | 0, 0; the same last place |
| **Mr. Driller (Japan)** | **0, 206** |

Soldier of Fortune: `SOF.BIN` is 1,836,044 bytes at `8C010000`, so it ends at `8C1D040C`. The reader's memory is at
`8C120940` to `8C167940`. The second program is loaded over it [program, by size and address; not run].
Its sound library refuses a file buffer outside main memory, so the sound-memory stop is not expected there.

## The routine that a fix would change

All these programs have the Sega sample routine that [the study of December](../../cdda-sound-memory-games-study.md) describes: all whole
sectors in one request, straight to the place the caller names, and only the last piece through a buffer of 2 KB in main memory. The
caller names sound memory as `A08…` or `A09…`, as that study's rows expect [program, PC].

| Program | The refused request returns to | The routine |
| --- | --- | --- |
| NFL Blitz 2000 V2.000, V1.002, Europe V1.006 | `8C0BA2DA`, `8C0BB7FA`, `8C0BA31A` | One routine, the same instructions in all three. The registers are those of Hydro Thunder (Europe) in `read_rows.py` |
| NFL Blitz 2001, Arabian Nights | `8C115B80`, `8C0A6482` | The same source from another compiler, with a fixed buffer. New rows are needed |
| NBA Showtime | `8C0F9F80` | Not optimised, like Centipede |

## Mistakes in the first version of this page

- It said that nothing wrote into the reader's memory. That had not been counted: `EMU_RANGE` needs physical addresses and got others, so
  the count was always 0. All 39 programs were run again with the right ones, and the answer is the same.
- It called Magic: The Gathering and Pro Yakyu "not settled". The model stopped there, not the games.
- It named `GENERIC.KAT` (NFL Blitz 2001) and `PLAYERS.KAT` (NBA Showtime) as the first refused reads. Their loader had been called
  directly. In their own start other files come first.

## Limits

- Time is counted in instructions, and nobody presses a button.
- Files not on hand are zeros or stand-ins. A later request or read could still fail.
- The sound driver and the real start-up ROM are not in the model.
