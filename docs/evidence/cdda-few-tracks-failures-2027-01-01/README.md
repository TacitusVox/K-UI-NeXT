<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why NFL Blitz 2000 and Arabian Nights failed: the checks

For [the diagnosis](../../cdda-few-tracks-failures.md), 1 January 2027. Everything here ran on a PC. Nothing was built.
No game bytes, listings or disc files are in this folder.

## The model

`../cdda-roadsters-drawing-buffer/make_emu_rd.py` with its `rd_hw.inc`, changed by `rd_hw-whole-disc.patch`:

- the disc holds every file name of the inventory, with directories; files not on hand read as zeros;
- it reports a read whose target is outside main memory (areas `0C`, `8C`, `AC`), which `guest()` in `src/core/retail_gd.c` refuses;
- the G1 revision register answers as on a retail console. Without that, programs with the later start-up code left at once.

`EMU_LEASE` takes the reader's 290,816 bytes from the game's pool, as the reader's stage does.
`sweep.py` runs every program K-UI accepts, with and without them.

## Reads into sound memory

| Program | First read outside main memory | How it was reached |
| --- | --- | --- |
| NFL Blitz 2000 US V2.000 (`8781A65E`) | `PLAYERS.KAT`, 264 sectors to `00810000` | its own start, 45 screens in; four more files follow |
| NFL Blitz 2000 US V1.002 (`3209E0DF`) | `AUDIO64.DRV`, 10 sectors to `00900000` | its own start, 36 screens in; the same five sound files follow |
| NFL Blitz 2000 Europe V1.006 (`F58D2338`) | `PLAYERS.KAT`, 264 sectors to `00810000` | its own start, 45 screens in |
| Arabian Nights (`2555B9C2`), with its 8 MB request made smaller | `COMMON.KAT`, 488 sectors to `00820080` | its own start, 86 screens in, with a stand-in index |
| NFL Blitz 2001 (`247C466E`) | `GENERIC.KAT`, 161 sectors to `00820080` | its loader called from the model, with a stand-in index |
| NBA Showtime (US and Europe, one program) | `PLAYERS.KAT`, 206 sectors to `00820080` | its loader called from the model, with a stand-in index |

The stand-in index is a `.BNK` of zeros with the flag "has a .KAT" and the bank's name. The real ones were not on hand.
For the last two the model stops earlier, at a font file that is not on hand, so their loader was called directly.

## Requests that fail beside the reader's memory

| Program | Pool | Requests | Without the reader | With it |
| --- | ---: | --- | --- | --- |
| Arabian Nights | 15,294,720 | `641900` and `AC00` for drawing, `4000`, then `800000` | all granted, 266,976 bytes left | the 8 MB request (`8C06A092`) gets 0 |
| Record of Lodoss War J V1.001 | 11,120,384 | `9B9F60`, then `E0CB0` | both granted, 672 bytes left | the second (`8C2AD046`) gets 0 |

- Arabian Nights: the 8 MB block alone misses by 5,280 bytes. With the 18,540 bytes its sound driver asks for next, 23,904
  are missing. The failure comes before the game's first disc request.
- Lodoss War takes the whole pool but the 920,452 bytes (`E0B84`, one word at `8C01073C`) that it leaves for the drawing
  lists, so 290,208 bytes are missing. In the model it then draws 0 frames instead of 111.
- Changed on private copies, in the model only: Arabian Nights with `7F0000` in place of `800000` (the word at `8C06A114`) and
  Lodoss War with `128B84` in place of `E0B84` get every request and run through the same screens as without the reader.

## The other accepted programs

All 32 accepted program files on hand, 250 to 313 screens each, or until the program stops. No other request failed, and nothing wrote into the
reader's range. Spare pool with the reader in place at the highest point seen:

| Program | Spare | How far it ran |
| --- | ---: | --- |
| Memories Off Complete V1.000 | 7,463,552 | 214 frames drawn |
| Prismaticallization V1.001 | 4,943,968 | sound driver loaded, 4 frames drawn |
| Magic: The Gathering V1.011 | 9,069,760 | stops at its card folders, which are not on hand |
| Pro Yakyu Team o Tsukurou V1.007 | not settled | leaves at the drive check, before it asks for memory |

Fighting Force 2 and Omikron fill their pool too, but they ask how much is free first, so they fit.

Soldier of Fortune: `SOF.BIN` is 1,836,044 bytes at `8C010000`, so it ends at `8C1D040C`. The reader's memory is at
`8C120940` to `8C167940`. The second program is loaded over it [program, by size and address; not run].
Its sound library refuses a file buffer outside main memory, so the sound-memory stop is not expected there.

## Limits

- Time is counted in instructions, and controllers do not answer.
- The run shows only what comes before the first missing file matters. A later request or read could still fail.
- The console's start-up ROM is not in the model. So what Arabian Nights does after the failed request is only known up to
  its own "stop here" loops.
