<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Four US discs of the default list, on the console, 1 January 2027

The owner, at 23:07 Chicago time: "Okay I launched Sega GT (a small bit of lag), Soul Fighter, Xtreme Sports, and Kao the Kangaroo. Aside from the small
amount of lag in Sega GT, all games ran fine with music".

All four are on [the default list](../../../game-defaults.md) because another version of the game had been heard. None had run before. They ran on K-UI
`a70a9d79a899` with the everyday CD music reader `39945c20773a`, CD music On, Background loading New (X), and virtual VMU and RAM patches Off [console]. Programs, sizes
and checksums are those of [the count](../../cdda-per-game-triage/outputs/soundtrack.tsv). From the saved reports:

| | Sega GT | Soul Fighter | Xtreme Sports | Kao the Kangaroo |
| --- | ---: | ---: | ---: | ---: |
| Product, version | MK-51053 V1.003 | T41401N V1.000 | T15126N V1.000 | T22903N V1.002 |
| Program's CRC-32 | `F4119599` | `359C1E31` | `17B15660` | `BE7612A8` |
| Sound driver | MANATEE 2.00.09 | MANATEE 1.01.3b | AUDIO64 1.90f | AUDIO64 1.90f |
| Asked for a track | 4 times | 11 times | 5 times | 6 times |
| Music by the save | 53.5 s, paused | 185.7 s, playing | 127.2 s, playing | 110.3 s, playing |
| **Ran dry** | **0** | **0** | **0** | **0** |
| Stood aside for the game's own sounds | 0 | 0 | 5 times, 9.8 s in all | 0 |
| Key dropped by the sound driver, music begun again | 1 | 0 | 0 | 0 |
| Plays refused or lost, streams not begun | 0 | 0 | 0 | 0 |
| Blocks rebuilt from their CRC | 1,198 of 18,398 | 4,105 of 63,948 | 3,490 of 43,580 | 3,373 of 37,845 |
| Blocks read again | 17 | 40 | 225 | 159 |
| The reader's time for the music | 5.4% | 5.5% | 5.6% | 5.4% |
| K-UI's own time before the start | 6.7 s | 4.6 s | 8.2 s | 6.4 s |
| Report | [slot 047](STREAM-slot-047-sega-gt-us.txt) | [slot 048](STREAM-slot-048-soul-fighter-us.txt) | [slot 049](STREAM-slot-049-xtreme-sports-us.txt) | [slot 050](STREAM-slot-050-kao-the-kangaroo-us.txt) |

- **Xtreme Sports:** the game used the music's two sound channels for its own sounds five times. The reader gives them back and begins the music again where the track
  stands, after about two seconds each time. That is how it is built ([Test 95](../../../cdda-background-test-95.md)). The owner did not mention it.
- **Sega GT:** the run of 4 December had the same single music restart ([Test 102](../../../cdda-background-test-102.md)). **The lag is not explained by these numbers.** It
  has its own thread, "Find the lag in Vanishing Point".
- The files do not say whether CD music was On by the default or by a saved choice.
- **Left on the default list without a run of their own:** 16 versions. 12 are in [the test list](../../../cdda-few-tracks-tests.md#stragglers). The others are
  NFL Blitz 2000 (US V2.000 and Europe), NBA Showtime (Europe) and Hydro Thunder US V1.020.
