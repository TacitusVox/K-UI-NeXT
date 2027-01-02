<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music Off in the games that only their own CD music reader starts

For [the page](../../cdda-music-off.md), 1 January 2027, late evening (Chicago time). **Checked on a PC. No console has run it.**
The owner's programs are private: read in place, with no program bytes, listings or disc data here.

| Commit | What |
| --- | --- |
| `b7019276` | Before: the pack line with Smash Pack's menu music, and Main with pull request 48 |
| `d10ceaf5` | K-UI: with CD music Off the 14 discs take their own CD music reader, without the audio tracks' files |
| `92f61280` | The launcher's test for it |
| `b24aabbd` | The reader's own test of plays in a track without its file. No reader source changes |
| `ddb37f45` | Hydro Thunder's later US pressing opens with CD music On ([why](../../game-defaults.md#cd-music)). In K-UI since `6c99cbb0ce0a`, the stragglers' round 2; its row is in the delivered `boot.kui` |

**K-UI grows by 192 bytes:** 4,147,276 before, 4,147,468 after, both built with `GUI_PACK_ROUTE=1`. The release check of the new one against the
delivered readers passes (`tools/stage_distribution.py --verify-gui`, 1,556 checks). That build was not delivered. K-UI `4c01e6aa9a88`, the stragglers' round 1,
carries the change, and NBA Showtime with CD music Off is test 4 of its ZIP.

## Real programs through the launcher

[`every_launch.py`](every_launch.py) takes 52 of the owner's programs through the whole launcher, each on an authored disc image with the game's own
disc header, under five settings: CD music Off with Background loading New, Legacy and Off, and CD music On with New and Off. All delivered reader
files are on the card. Before and after the change ([list](results/every-launch.txt)):

- **237 of 260 launches are the same** in every answer, report, log line and staged byte: every launch of 44 programs, and every one with CD music On.
- **23 differ, and all 23 are wanted:** CD music Off in NBA Showtime (two discs), NFL Blitz 2000 (three), NFL Blitz 2001, Arabian Nights (three settings
  each) and Lodoss War (New and Legacy). Each now comes up ready on the game's own reader. NFL Blitz 2001 with Legacy was refused before.
- Each of these eight was also launched twice on one card, so that the second launch takes the first one's record: the same.
- **Left out:** 4 Wheel Thunder. The harness cannot hold its short start. K-UI does not choose anything for it here.

Hydro Thunder, Centipede and Roadsters were not on hand. The launcher's test below stands for them.

## The launcher's tests

[Results](results/launcher-tests.txt).

- **New:** [`tests/test_games_silent_reader_route.py`](../../../tests/test_games_silent_reader_route.py), 115 launches with an authored disc for each of the 14, which
  has the listed name, size and checksums, and the delivered readers. CD music Off under every Background setting, with K-UI's pack choice on and off, on
  FAT32 and exFAT; virtual VMU On; the reader's file missing, damaged or another one; another program, another size, no audio track, RAM patches; and a game
  whose own reader is not the only one that starts it.
- The map that the launch hands over is the one with CD music On, without the audio tracks' pieces. Everything else in the payload is the same.
- K-UI's other launcher tests pass as before, and so do the new ones on a merge with the stragglers' branch.

## The reader's side

[Results](results/reader-output.txt). `tests/test_toy_cdda_output.c` runs the reader's sound output on a model of the sound chip. The new check plays only inside a
track whose file the card does not hold: 20 pieces one after the other, one play for ever, and a pause, on three sound drivers.

- **Every frame is silence,** 3.7 million on each driver, and no sector is read.
- The drive is not held up: each play goes on within 0.3 s and is silent to its own end.
- It passes in all nine builds of the output. The four delivered readers are built with the last one's switches (`1111111`).
- The drive's answers come from the play's own addresses and time. That code never looks at a track's file [code].

## Repeat

```
GAMES=DIR[:DIR..] GUI_PACK_ROUTE=1 python3 -I every_launch.py TREE READERS OUT.json     # KOS's environ.sh sourced
python3 -I every_launch.py --compare NEW.json OLD.json
python3 tests/test_games_silent_reader_route.py
make -f Makefile.vmu-native-toy-suite-sci3-test toy-cdda-output-host-test BUILD=DIR
```
