<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music reader sm3, for NBA Showtime (US and Europe)

For [the record](../../cdda-nba-showtime.md), built on 1 January 2027 (Chicago time). **Checked on a PC. The US disc ran on the console the same evening
and works, with its CD track** ([results](#the-console-run-1-january-2027)). The European disc was not run.
The owner's programs are private: read in place, with no program bytes, listings or disc data here.

## Files

| | |
| --- | --- |
| ZIP | `KUI-NBA-Showtime-01JAN2027-2131-CST-cd5c23ea5103.zip`, 12,363,843 bytes, SHA-256 `1c3e7cd214f8cc924638ff98339358748e2721d68ae95e00b63a6ebeaf8b7d75`: [README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt) |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `cd5c23ea5103`, 4,147,020 bytes (+324 against `d1fc94b852bd`), SHA-256 `fb29586a8b88279cd7b0bf79d5f73f645bc6477dca768aacbdaee66729b61415` |
| `KUI/apps/games/retail-native-cdda-sm3.kui` | build `23d4e4e0b050`, 378,728 bytes, payload 378,664, CRC-32 `E5442D78`, SHA-256 `eaed787fc1df10cb258280115cbb90c8b59e1ecd252c4e7e3f82f8e04b48eefd`. Here as `retail-native-cdda-sm3-23d4e4e0b050.kui` |

- **Reader:** reader `sm2`'s recipe with `TOY_NBA_SHOWTIME=1`. `build.sh sm3 DIR` builds it. Two builds in new folders gave the same bytes.
- **Room:** the start-up part grew by 500 bytes, with 1,078,456 left. The worker is `sm2`'s but for the build number (24 bytes), with the same 864 bytes left
  below its stack. The auxiliary part is the same.
- **K-UI** was built with `GUI_PACK_ROUTE=1`, as `d1fc94b852bd` was, and holds all of it. Its own code differs from that build in the trial table, the problem report's file
  list and two disc numbers of the pack list. `d1fc94b852bd` rebuilt here differs from the delivered file only in the compile date of KallistiOS and the checksums.

| Commit | What |
| --- | --- |
| `baaa16a4` | Reader: the sound files a sector at a time |
| `1b10d6d2` | Reader: the controller library's lock stays as in NFL Blitz 2000 |
| `23d4e4e0` | The recipe, the reader's build ID |
| `b0c09781` | K-UI: both discs take this file |
| `481ff6b0` | The problem report names the file |
| `41596efc` | The toy switch test's record, renewed for eight shared sources that the Windows CE line and Quake III had changed |
| `1e895632` | The reader-inputs record |
| `cd5c23ea` | The pack line merged; K-UI's build ID |

## The console run, 1 January 2027

The owner, at 21:57 Chicago time: "NBA seems to work just fine". One launch of the US disc on K-UI `cd5c23ea5103` with this reader, CD music On, Background
loading New (X) [console]. The launch file names the same build and CRC-32 as above. From the saved report ([slot 045](console-2027-01-01/STREAM-slot-045-nba-showtime.txt)):

| What | NBA Showtime US V1.003 |
| --- | ---: |
| Asked for its CD track | 35 times |
| Pieces that came to their own end | 34. The 35th was playing when the report was saved |
| Music by the save | 49.0 s, so 1.4 s a piece |
| Ran dry | 0 |
| Cut off by a disc read of the game's | 0 |
| Refused, lost, begun again, or dropped by the sound driver | 0 |
| Blocks rebuilt from their CRC | 978 of 14,383, and 10 read again |
| The reader's time for the music | 2.33 s for the 49.0 s (4.8%), at most 2.9 ms at once |
| K-UI's own time before the start | 13.4 s, with a program of 3.2 MB |

- **The change holds:** the game gets past both places where it stopped, the sound loading and the controller library.
- **Short pieces, one after another,** are what the sound scripts said: the announcer [program]. The songs are files of their own and are not in these numbers.
- **The game's wait for the drive works with the reader:** every piece that had ended did so by itself, and the next one was played.
- **Not run:** the European disc. It holds the same program.
- **Not said:** whether a word came late, the movies, and single wrong frames while screens load.

After this run CD music is On by default for both discs (`daa97b35`), and the reader is in the distribution (`891b6ff5`). A K-UI built from `832ee1b8`, the merge with the pack
line, has 4,147,192 bytes, 40 more than `3b35c985ca2e`: the two rows. It was built as a check and not delivered. At that commit these tests pass: the identity test (2,096 checks), the shared launch, the shell, the CD music
route, the `sm` route, the pack route, the trial text, the switches, the problem report, the two distribution tests, and the check of K-UI against the release's readers (1,556).

## Checks

| Result file | What ran | Answer |
| --- | --- | --- |
| `rows.txt` | `rows.py`: finds the routine and the store by their form and writes the 49 halfwords | The same 49 for both discs |
| `library.txt` | `library.py`: the controller library against the three NFL Blitz 2000 programs | Every instruction alike, addresses moved, nothing else |
| `read-test.txt` | `read_test.py`: the game's sound loading routine before and after, and the start-up up to its first call | 40 reads alike, 27 of them into sound memory; 8 failing reads answer 0; the lock's pointer stays cached |
| `first-submission.txt` | `first_submission.py`: the program on the PC model with the reader's memory until its controller library has started, then the reader's own check, compiled from the source | As it is: refused at the lock. With the rows: all 24 terms hold, as for NFL Blitz 2000 |
| `model-rows.txt` | `with_sm2.py model_rows.py`: the program's own start for 400 screens, as it is, and with the rows beside the reader's memory | Reads outside main memory: 5 before, 0 after. Every memory request answered, sound memory at the end the same |
| `long-run.txt` | `long_run.py`: 4,000 screens with a stand-in for `GEN_SEQ.ANI`; and 420 screens with three pieces of the CD track (`model-say.patch`) | Past the legal pages with and without the rows, 3,737 and 3,739 frames. The same three play commands (21, start, end, no repeat), then the position question every other screen |
| `reader-checks.txt` | The two table tests, the VGA and TV checks, the page's offsets and the stack on the built file. Its last script prints "pd 2.02" for the second file, which is sm3 | Pass |
| `programs-check.txt`, `launch-check.jsonl` | The launch check, the start-up part's own check and the linked table on the owner's programs | Twice READY, with the everyday reader's launch record, and twice "the wanted program". One changed byte is refused |
| `other-readers.txt` | Every CD music reader by its recipe | 35 of 35 have the delivered bytes, and so have `q3` and `sm2` |
| `trial-routes.txt` | `trial_routes.py`: every game with a file of its own | 80 lines, 0 wrong: each keeps its file, the two take this one, a missing or wrong file is refused |
| `whole-launch.txt` | `with_sm2.py whole_launch.py`: these two and sm2's six programs through the whole launcher, against K-UI `d1fc94b852bd` | CD music On: ready with this file. Everything else is the same in every answer, report, log line and staged byte |
| `tests.txt`, `shared-launch.txt` | K-UI's tests | Pass, but for one test that is about the release |

How to run them: `GAMES` and `RECORDS` name the private folders of the programs and of their launch records, `KUI_SH` the compiler's. Each script says the rest at its top.

## Notes

- **The CD track is the announcer's by all signs** [program], and the console's short pieces fit that. The sound scripts' command 6 (`8C0E7E90`) takes a start and a length, counted from track 4's start, and calls the
  player (`8C0E17E0`). The screen interrupt (`8C0E1920`) then sends the play command. The CD's loudness is set by `8C0E6492` alone, for the second of the three
  settings that `8C08A360` takes, and the menu draws that one as ANNOUNCER VOLUME. 312 of the 349 scripts have neither a `.KAT` nor a `.STR` of their name.
- **The next piece waits for the drive** (`8C0E63E0`): the counter `8C2D0974` holds the last piece's length in screens and 15 more, and its last step waits until `8C2D08F8`
  says that the drive does not play.
- **`ALLZEKE.KAT`** has 2,134,064 bytes, more than the sound memory. The program never names it.
- **The pack K-UI `3b35c985ca2e`** from "Get pack games working" has this branch in it and carries the same reader file.

## Not done, not established

- No independent read. The whole of `make test` was not run.
- The movies, the menus and a match were not run on the PC.
- The sound scripts themselves are not here, only their names and sizes. That the track holds the announcer is read from the program, and the owner has not said
  which voice or song was heard.
