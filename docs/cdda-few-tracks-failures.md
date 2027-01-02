<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why NFL Blitz 2000 and Arabian Nights failed

1 January 2027. Two games from [the quick test list](cdda-few-tracks-tests.md) failed on the console. The causes below come from
the owner's photos, launch files and report, and from running the games' own programs on the PC
([record](evidence/cdda-few-tracks-failures-2027-01-01/README.md)).

**The fix was built the same evening** as the reader file `sm2` with K-UI `e6383b4df9b7`, for NFL Blitz 2000 and 2001, Arabian Nights and
Record of Lodoss War (Japan). **All four ran on the console the same evening and work:** [What was built](#what-was-built).

Tags: [console] seen there, [PC] the game's own program run on the PC, [code] read in K-UI, [program] read in the game's program.

## In short

- **NFL Blitz 2000 loads its sounds from the disc straight into the sound chip's memory.** Our readers can only put disc data
  into main memory, so they refuse the read and show the blue page. Hydro Thunder, Centipede and Roadsters had the same stop,
  and small number changes for each game fixed it on the console.
- **Arabian Nights stops for another reason first.** It asks for an 8 MB block of memory. Beside our reader that block is 5 KB
  too big. The game gets nothing and waits for ever with a black screen. Past that point it would meet the sound problem too.
- **NFL Blitz 2001 has the sound problem as well.** Its page of 11 December fits that exactly.
- **Mr. Driller (Japan) has the memory problem,** and K-UI turned CD music on for it by default, until `e6383b4df9b7`. It was never run.
- **It was my mistake to list the two games first.** I checked that they ask for the music, not that they get past their start.

## NFL Blitz 2000

- **The page** [console]: the same on both discs. Code `100`, AT `A05F6C18`, value 0, expected `FFFFFFFF`, stack `8C007F7C`.
- **What it says** [code]: `100` means that the controller part of the reader has no error of its own. `A05F6C18` is the controller
  bus's DMA start register, and it reads 0, idle. That is the last thing that part looked at, not the cause. `FFFFFFFF` only
  means "not recorded". The stack address belongs to the disc part, which stops when it refuses a request.
- **The refused read** [PC]: V2.000 asks for `PLAYERS.KAT`, 264 sectors, into `00810000`. V1.002 first asks for its sound driver,
  `AUDIO64.DRV`, into `00900000`, and then the same sound files. Both addresses are sound memory. The European V1.006 does the same as V2.000.
- **The page does not print the request.** So the match between the page and this read is a conclusion, a strong one: it is the
  first read in each program's own start that the reader must refuse.
- **The reader** `39945c20773a` is the everyday CD music reader, for every regular game without a file of its own. K-UI picked the
  file it is meant to pick. It is not made for Toy Commander, and it cannot run this game.

## Arabian Nights

- **The report** [console]: every counter is 0. The game had not even read its directory and had asked for no music, and it still read
  the controller.
- **On the PC** the program asks for 8 MB (`800000`) before its first disc read. Without the reader it gets it. With the reader's
  290,816 bytes taken from the same pool, the request is 5,280 bytes too large and returns 0. The game does not check.
- **Then** it cannot open its sound driver's file, and it has an endless loop for that case. No disc read, no picture, and the
  controllers still read: just what the console's report shows. The failed request itself was not seen on the console.
- Jet Coaster Dream 2 had the same kind of black screen ([note](lease-starves-pool.md)).
- **Then the sounds** [PC]: with the memory solved, the next stop is `COMMON.KAT`, 488 sectors, into `00820080`.

## NFL Blitz 2001, 11 December

- **The same fault.** Its first sound read is `PLAYERS.KAT`, 272 sectors, into `00820080` [PC].
- **The page fits exactly.** It had the same code and stack address, and it names the last block of memory the game had given back:
  `8CB2A840` [console]. On the PC the game gives back that very block, and no other, before this read. The next one comes after all its
  sound files. So the stop was in between.

## Which other games would fail

This is with the readers of that day. NFL Blitz 2000 (Europe), Lodoss War and NBA Showtime have a new file now.

| Game | Expected | Why |
| --- | --- | --- |
| NFL Blitz 2000 (Europe) | Blue page at the start | The same read [PC] |
| NBA Showtime (US, Europe) | Blue page at the start | The same kind of read, `BALLETC.KAT` into `00820080` [PC], beside the driver problem already known. **Has its own new file since 21:31**. The US disc ran on the console with it the same evening and works ([record](cdda-nba-showtime.md)) |
| Mr. Driller (Japan, V1.002) | Black screen or a crash | One block of 14.5 MB gets nothing: 175,328 bytes are missing [PC]. CD music was on for it by default |
| Record of Lodoss War (Japan, V1.001) | Black screen | Its drawing lists get no memory: 290,208 bytes are missing [PC] |
| Soldier of Fortune (US, Europe) | Stops at the start | Its second program is loaded over the reader's memory [program] |

- **The four regular games still on the test list start the same with our reader as without it** [PC]: Memories Off Complete,
  Prismaticallization, Magic: The Gathering, and Pro Yakyu Team o Tsukurou V1.007 as far as its logo part, which I do not have.
- **39 programs were run,** each with and without the reader. No other one fails like this, and none writes into the reader's memory.
- **Mr. Driller (Europe)** is also on by default and was never run. I do not have its program. The US version plays.
- **Windows CE games** use other readers and were not part of this check.

**Settings that helped before the new file** [code, not run]. Since then these games start with CD music On, and from the K-UI after `3b35c985ca2e` on with CD music Off
too ([how](cdda-music-off.md)):

- Mr. Driller and Lodoss War (Japan): CD music Off and Background loading Off. Background loading On takes memory from the game too.
  K-UI `e6383b4df9b7` offers Mr. Driller (Japan) that way.
- The sound problem: none without the new file. Every other reader refuses these reads, also with CD music Off. Hydro Thunder (Europe) showed that on the
  console on 11 December.

## What was built

One reader file, `KUI/apps/games/retail-native-cdda-sm2.kui`, build `9f5c2a7d1a29`, and K-UI `e6383b4df9b7`, which picks it for these discs only
([record](evidence/cdda-sound-memory-2-build/README.md)). The reader changes a short piece of the program in memory at its start. The games'
files on the card stay as they are. **Console-run the same evening**, one launch each: NFL Blitz 2000 (US V1.002), NFL Blitz 2001, Arabian Nights
and Lodoss War. The owner: "all games worked well". The first three played their CD track without a dropout. Lodoss War never asks for its
track, because nothing in its program uses the routine for it ([results](evidence/cdda-sound-memory-2-build/README.md#the-console-round-1-january-2027)).

| Game | Change | What stays open |
| --- | --- | --- |
| NFL Blitz 2000 (3 programs) | The sound reads go through main memory, one sector at a time, as in Hydro Thunder. All three have Hydro Thunder's loading routine, at other addresses | Single wrong frames while a screen loads, as Hydro Thunder shows |
| NFL Blitz 2001 | The same idea, in its own version, because another compiler made its loading routine | The same |
| Arabian Nights | The version made for NFL Blitz 2001. One of its drawing lists is 64 KB smaller, so that its 8 MB block fits | Whether a scene ever fills that list |
| Record of Lodoss War | Its main block is 288 KB smaller | Whether the game ever needs that memory |
| Mr. Driller (Japan) | In K-UI: it starts with Background loading Off and CD music Off | CD music would need a smaller block. Its block is divided into fixed parts, so what can shrink needs its own look |

- The reader's stop page now prints a request that it refuses, so a further stop of this kind names itself.
- On the PC all six programs load every file in the same order as without a reader, end with the same sound memory and draw the same. None
  asked for its CD track in the 6.7 seconds that were run.
- **Left out of this file:** NBA Showtime, which also needed a change for its controller library. It got [a file of its own](cdda-nba-showtime.md) the same night, and works. Soldier of Fortune needs a reader that survives a second program, which is
  a separate project.
