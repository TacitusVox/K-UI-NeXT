<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Which games start with CD music, and which may use a virtual VMU

The owner's rules of 27 December 2026, in K-UI since `d245d546e405`. Checked on a PC; [the record](evidence/cdda-default-on/README.md).
The exception for Mr. Driller (Japan) is in K-UI since `e6383b4df9b7`, and the six discs of CD music reader `sm2` are on the list since `d1fc94b852bd`. NBA
Showtime (US and Europe) has been on it since `a70a9d79a899`. Hydro Thunder's later US pressing, V1.020, has been on it since `6c99cbb0ce0a`.

## CD music

"Every game we have marked as working, I want the DEFAULT to be CD Music on. I didn't do all this work for people to not
listen to the music."

- **The list** is [`src/apps/games_cdda_works.inc`](../src/apps/games_cdda_works.inc): 176 regular discs and 10 Windows CE discs, by
  product number, version and program size. [`table.py`](evidence/cdda-default-on/table.py) makes it from the records.
  To add a disc, change that script or the triage it reads, run it, and never edit the list by hand.
- **What it does:** such a disc opens with Background loading On - New (X) and CD music On.
- **A saved choice wins.** K-UI saves all options of a game together, so a game whose options were saved with CD music Off stays
  Off. "Restore defaults" (Options, Advanced) turns the music on.
- **When it stays Off:** a disc that is not listed, an image that is not a GDI in the SCI card slot, a card without
  `KUI/apps/games/retail-native-cdda.kui` (regular discs only), and the temporary baseline.
- 16 of the 176 are other versions of games that were heard, and were not run themselves: [12 on the test list](cdda-few-tracks-tests.md#stragglers),
  NFL Blitz 2000 (US V2.000 and Europe), NBA Showtime (Europe) and Hydro Thunder US V1.020, which has the program of the European disc that
  played its music on 26 December. Four more, all US, ran on 1 January 2027 and play ([the runs](evidence/cdda-default-on/console-2027-01-01/README.md)).
- Six never ask for a CD track, Record of Lodoss War (Japan) among them.
- **The six of reader `sm2`** are NFL Blitz 2000 (US V2.000 and V1.002, Europe), NFL Blitz 2001 (US), Arabian Nights (US) and Record of Lodoss War
  (Japan). Only `sm2` starts them, and only `sm3` NBA Showtime. Since `4c01e6aa9a88` they take that reader with CD music Off too, and play without their CD track
  ([why](cdda-music-off.md)). In older K-UIs they stop at their start with CD music Off, Lodoss War only with Background loading On.
- **Off for its memory:** Mr. Driller (Japan, V1.002) starts with Background loading Off, and so with CD music Off. Its one block of 14.5 MB
  does not fit beside any reader with Background loading ([why](cdda-few-tracks-failures.md)). It is in a second list in the same file, which the same
  script writes. Both options can still be turned on by hand, and a saved choice wins here too. The US version keeps both On.
- **Windows CE:** Armada, Bust-A-Move 4, Worms Armageddon, Worms World Party, Railroad Tycoon II, 4x4 Evolution (US), Ducati World
  (US; music in its first race only), Puzzle Bobble 4 and Virtua Cop 2 (Japan), and since 1 January 2027 Resident Evil 2 (US), whose
  movies can stand still with the music Off. Its European discs use the same reader but have not run on a console: they start Off.

## Virtual VMU

"Virtual VMU is wholly unfinished. Unless it's one of the games we've tested as working (there was like 20?) I want Virtual VMU
disabled until we fully flesh that out."

- **The list** is [`include/kui/game_vmu_tested.h`](../include/kui/game_vmu_tested.h), by product number, from
  [the console results](evidence/library-console-results.json). A game goes in only with a recorded console pass.
- **The 21:** Code: Veronica, Crazy Taxi 2, Jet Grind Radio, Phantasy Star Online, The House of the Dead 2, Time Stalkers, Elemental
  Gimmick Gear, Sonic Adventure, Sonic Adventure 2, Silver, Dead or Alive 2, Power Stone 2, Sword of the Berserk, Sega Smash Pack,
  Toy Commander, Evolution, Evolution 2, Rayman 2, Record of Lodoss War, Skies of Arcadia and Grandia II, all US. The weakest
  records: Phantasy Star Online (its saves are not stated) and The House of the Dead 2 (one freeze at the first boss).
- **Every other regular game** starts as if "Use virtual VMU" were Off, from the card or from a disc, whatever the setting says. Its
  options read "Physical VMUs". A European or Japanese version of a listed game counts as another game.
- **Nothing is deleted.** A virtual card that belongs to a game off the list stays on the SD card; the game does not see it.
- **Windows CE** is as before: only Armada (US) has a virtual VMU, with its own reader.
- So a listed music disc no longer needs "Use virtual VMU" turned Off first. Toy Commander (US), on both lists, keeps its own reader with
  the setting On.
