<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: CD music reader sm2, for NFL Blitz 2000 and 2001, Arabian Nights and Lodoss War (Japan)

For [the diagnosis](../../cdda-few-tracks-failures.md), built on 1 January 2027 (Chicago time). **Checked on a PC, then run on the console the same evening:
[all four games work](#the-console-round-1-january-2027).**
The owner's programs are private: read in place, with no program bytes, listings or disc data here.

## What changes

The games' files on the card stay as they are. The reader's start-up part changes halfwords of the loaded program in memory, after
it has checked the whole program.

| Program | Change |
| --- | --- |
| NFL Blitz 2000 US V2.000, US V1.002, Europe V1.006 | 32, 32 and 31 halfwords: the body of the game's own routine that reads a sound file. Each sector goes through the routine's own buffer and is copied on with the sound library's writer. The code is the one that Hydro Thunder (Europe) runs on the console with reader `sm` |
| NFL Blitz 2001 US, Arabian Nights US | 38 and 37 halfwords: the same for the same routine from another compiler, which keeps the library's hold on the disc around its reads |
| Arabian Nights US | One more halfword: its opaque drawing list is 65,536 bytes smaller (all lists had 6,560,000), so that its 8 MB block fits beside the reader |
| Record of Lodoss War Japan V1.001 | Two halfwords: its main block is 294,912 bytes smaller (of 10,198,880), so that its drawing lists fit too |

## Files

| | |
| --- | --- |
| ZIP | `KUI-CD-Music-Blitz-Arabian-Lodoss-01JAN2027-1920-CST-e6383b4df9b7.zip`, 12,355,622 bytes, SHA-256 `79a4586dd46d1e674a0d8994bc9f842d918dce86a331b9be9d9f739abd1b8274`: [README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt) |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `e6383b4df9b7`, 4,145,196 bytes (+484 against `a7c675bbcd79`), SHA-256 `f86d91f41bbd3435a03d7db35b114d3d5a5afe639286ebf948e1a4a09c983332` |
| `KUI/apps/games/retail-native-cdda-sm2.kui` | build `9f5c2a7d1a29`, 378,228 bytes, payload 378,164, CRC-32 `BAEF57DD`, SHA-256 `359dd73b2c8fb6411e6a27b904dc7a8438c7dc0220f8ae30de1951874bbffc82`. Here as `retail-native-cdda-sm2-9f5c2a7d1a29.kui` |

- **Recipe:** the everyday reader's (`39945c20773a`) with `TOY_SOUND_ROWS2=1`, `TOY_MEMORY_FIT_OWN_SIZE=1` and the page that prints a refused
  disc request, `TOY_GD_STOP_PAGE=1`. `build.sh sm2 DIR` builds it. Two builds in new folders gave the same bytes.
- **Room:** the start-up part grew by 2,756 bytes, with 1,078,968 left. The worker grew by 992 bytes, with 864 left below its stack (1,856 in
  the everyday reader). The everyday recipe gives the delivered everyday reader byte for byte with the same compiler.

| Commit | What |
| --- | --- |
| `7dc4a510` | Reader: the rows of the five sound-memory programs |
| `b1562cd5` | Reader: Lodoss War's room |
| `9f5c2a7d` | The recipe, the reader's build ID |
| `1d66dacb` | K-UI: the six programs take this file |
| `f21ae6e0` | The problem report names the file |
| `3276c222` | K-UI: Mr. Driller (Japan) starts with Background loading and CD music Off |
| `e6383b4d` | The reader-inputs record; K-UI's build ID |

## The console round, 1 January 2027

The owner, at 19:57 Chicago time: "I just did the NFL Blitz games, POP, and Lodoss and all games worked well". All four ran on K-UI
`e6383b4df9b7` with this reader, CD music On, Background loading New (X) [console]. The numbers are from the saved reports:

| Game | Asked for its CD track | Music by the save | Ran dry | Blocks rebuilt from their CRC | K-UI's own time |
| --- | --- | ---: | ---: | ---: | ---: |
| NFL Blitz 2000 US **V1.002** ([slot 041](console-2027-01-01/STREAM-slot-041-nfl-blitz-2000.txt)) | once, one stretch | 2.1 s | 0 | 44 of 660 | 8.4 s |
| Arabian Nights US V1.001 ([slot 042](console-2027-01-01/STREAM-slot-042-arabian-nights.txt)) | twice, one pause | 203.8 s, still playing | 0 | 4,523 of 70,169 | 4.6 s |
| NFL Blitz 2001 US V1.001 ([slot 043](console-2027-01-01/STREAM-slot-043-nfl-blitz-2001.txt)) | eight times, short stretches | 18.4 s | 0 | 411 of 5,808 | 7.1 s |
| Record of Lodoss War Japan V1.001 ([slot 044](console-2027-01-01/STREAM-slot-044-lodoss-war.txt)) | **never** | 0 s | 0 | 0 | 15.4 s |

- **The fix holds:** all of them get past the place where they stopped. No report has a read error, and no music started again.
- **Lodoss War plays without its CD track, and that is the game's own doing** [program]: the routine that would start the track (`8C017C2E`) is
  named by no word, no branch and no jump in the program. So the music that was heard comes from the game's own files. Its one track is 84 s long.
- **Not run:** NFL Blitz 2000 US V2.000 and Europe V1.006. They have the same change.
- **Not said:** whether single wrong frames showed while screens loaded.

## Checks

| Result file | What ran | Answer |
| --- | --- | --- |
| `rows.txt`, `read-test.txt` | `rows.py`, `read_test.py`: each game's own routine before and after, on 33 to 77 reads of every size of its sound files, and 8 failing ones | The same bytes in the same place, registers, stack and answer the same. No read asks for a place in sound memory |
| `model-rows.txt` | `model_rows.py`: each program's own start for 400 screens (6.7 s), as it is, and with the rows beside the reader's memory | Reads outside main memory: 5, 6, 5, 3, 1 and 0 before, 0 after. Every memory request answered. Sound memory and drawing lists the same |
| `reader-checks.txt` | The two table tests, the VGA check, the page's offsets and the stack on the built file. Its last script prints "pd 2.02" for the second file, which is sm2 | Pass |
| `programs-check.txt`, `launch-check.jsonl` | The launch check, the start-up part's own check and the linked table on the owner's programs | Six times READY, with the everyday reader's launch records, and six times "the wanted program". One changed byte is refused |
| `other-readers.txt` | `other_readers.py`: every CD music reader by its recipe | 35 of 35 have the delivered bytes, and so has Quake III's `e87ba30e1b83`. The Windows CE files were not rebuilt: nothing that they use changed |
| `trial-routes.txt` | `trial_routes.py`: every game with a file of its own | 78 lines, 0 wrong: each keeps its file, the six take this one, a missing or wrong file is refused |
| `whole-launch.txt` | `whole_launch.py`: the six programs through the whole launcher, against K-UI `a7c675bbcd79` | CD music On: all ready with this file. CD music Off: nothing differs |
| `inspect-defaults.txt` | `inspect_defaults.py`: what the options show | Mr. Driller (Japan): both Off. The US version: both On, as before |
| `tests.txt`, `shared-launch.txt` | K-UI's tests | Pass, but for one test that is about the release (below) |

## Notes

- **The next K-UI, `de6b722b12a8`** (pack discs, step D), holds all of this, and its ZIP carries the same reader file. `whole_launch.py` gives the same 36 launches
  on it: every answer, report, log line and staged byte. So the console run may use either K-UI.
- **Mr. Driller (Japan)** needs Background loading Off too, not only CD music Off. Its one block leaves 115,552 bytes of its pool, and every reader with
  Background loading takes 290,816. With both Off the launcher starts it with the Standard reader, which takes nothing there.
- **`tests/test_stage_distribution.py` fails in 1 of 12:** K-UI names `q3` and `sm2`, which the release does not hold. A reader goes into the release when it
  is accepted.
- **A wrong word in the source:** the comment above the rows says that two halfwords make Arabian Nights' list smaller. It is one, at `059498`.

## Not done, not established

- No independent read. The whole of `make test` was not run.
- On the console, a longer session: the four runs are one launch each.
- **On the PC no game asked for its CD track** in the 400 screens.
- **Single wrong frames on loading screens** are open for Hydro Thunder with reader `sm`. The same could show here.
- Whether Arabian Nights ever fills its opaque list, or Lodoss War its main block, is not known.
