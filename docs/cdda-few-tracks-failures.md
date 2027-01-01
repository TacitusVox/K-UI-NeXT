<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why NFL Blitz 2000 and Arabian Nights failed

1 January 2027. Two games from [the quick test list](cdda-few-tracks-tests.md) failed on the console. The causes below come from
the owner's photos, launch files and report, and from running the games' own programs on the PC
([record](evidence/cdda-few-tracks-failures-2027-01-01/README.md)). Nothing was built.

## In short

- **NFL Blitz 2000 loads its sounds from the disc straight into the sound chip's memory.** Our readers can only put disc data
  into main memory, so they refuse the read and show the blue page. Hydro Thunder, Centipede and Roadsters had the same stop,
  and a small change for each game fixed it on the console.
- **Arabian Nights stops for another reason first.** It asks for an 8 MB block of memory. Beside our reader that block is 5 KB
  too big, the game gets nothing, and the screen stays black. Past that point it would meet the sound problem too.
- **NFL Blitz 2001 has the sound problem as well.** That most likely explains its stop on 11 December.
- **It was my mistake to list them first.** I checked that the games ask for the music, not that they get past their start.

## NFL Blitz 2000

- **The page** [photos]: the same on both discs. Code `100`, AT `A05F6C18`, value 0, expected `FFFFFFFF`, stack `8C007F7C`.
- **What it says** [code]: `100` means that the controller part of the reader has no error of its own. `A05F6C18` is the controller
  bus's DMA start register, and it reads 0, idle. That is the last thing that part looked at, not the cause. `FFFFFFFF` only
  means "not recorded". The stack address belongs to the disc part, which stops when it refuses a request.
- **The refused read** [PC]: V2.000 asks for `PLAYERS.KAT`, 264 sectors, into `00810000`. V1.002 first asks for its sound driver,
  `AUDIO64.DRV`, into `00900000`, and then the same sound files. Both addresses are sound memory. The European V1.006 does the same.
- **The page does not print the request.** So the match between the page and this read is a conclusion, a strong one: it is the
  first read in each program's own start that the reader must refuse.
- **The reader** `39945c20773a` is the everyday CD music reader, for every regular game without a file of its own. K-UI picked the
  file it is meant to pick. It is not made for Toy Commander, and it cannot run this game.

## Arabian Nights

- **The report** [console]: every counter is 0. No disc data was read and no music was asked for, while the game still read the
  controller.
- **On the PC** the program asks for 8 MB (`800000`) before its first disc read. Without the reader it gets it. With the reader's
  290,816 bytes taken from the same pool, the request is 5,280 bytes too large and returns 0. The game does not check. It builds
  its own memory list at address 0 and ends up in its error path, which waits for ever with a black screen.
- This fits the report exactly. Jet Coaster Dream 2 had the same kind of black screen
  ([note](lease-starves-pool.md)). The failed request itself was not seen on the console.
- **Then the sounds** [PC]: with the memory solved, the next stop is `COMMON.KAT` into `00820080`.

## Which other games would fail

| Game | Expected | Why |
| --- | --- | --- |
| NFL Blitz 2000 (Europe) | Blue page at the start | The same read [PC] |
| NFL Blitz 2001 (US) | Blue page at the start | The same kind of read in its loader [PC]. It showed the same page on 11 December |
| NBA Showtime (US, Europe) | Stops at the start | The same kind of read [PC], beside the driver problem already known |
| Record of Lodoss War (Japan, V1.001) | Black screen | Its drawing lists get no memory: 290,208 bytes are missing [PC] |
| Soldier of Fortune (US, Europe) | Stops at the start | Its second program is loaded over the reader's memory [program] |

- **No such problem found:** Memories Off Complete and Prismaticallization run through their first screens beside the reader, with
  7.4 and 4.9 MB to spare [PC].
- **Not settled:** Magic: The Gathering and Pro Yakyu Team o Tsukurou V1.007. The PC run stops too early. Nothing bad was seen.
- **Windows CE games** use other readers and were not part of this check.
- CD music Off does not help with the sound reads: every reader refuses them [code].

## What a fix would take

Three kinds of change, all in the reader's list of per-game number changes. The games' files on the card stay as they are.

| Game | Change | Size of the job |
| --- | --- | --- |
| NFL Blitz 2000 (3 programs) | Send the sound reads through main memory, as for Hydro Thunder. K-UI must also pick the special reader for these discs | One build. The method is proven on the console; the rows must be written for each program |
| NFL Blitz 2001 | The same idea, but this loader is written differently, so it needs its own version | In the same build, with more work |
| Arabian Nights | Its 8 MB block 64 KB smaller (one number), and the loader version from NFL Blitz 2001 | In the same build. Whether the game ever needs those 64 KB is not known |
| Record of Lodoss War | Its main block 288 KB smaller (one number) | In the same build. Whether the game needs that memory is not known |
| NBA Showtime | The sound change and a fix for its controller driver | Leave out for now |
| Soldier of Fortune | A reader that survives a second program | A separate project |

- On the PC the two memory changes work: both programs then get every block and run on as they do without the reader.
- **Recommended:** one reader build for NFL Blitz 2000, NFL Blitz 2001, Arabian Nights and Lodoss War, with the stop page that
  prints the refused request. Test NFL Blitz 2000 first. One launch for each game.
- No further photo or file is needed for this.
