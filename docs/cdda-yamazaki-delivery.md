<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music in Yamazaki (Japan): the build and its ZIP

Written 24 December 2026 (CST). The build of [cdda-yamazaki-study.md](cdda-yamazaki-study.md), section 7, which the
owner approved the same day ("Build Yamazaki"). Host work only: nothing here has run on a console.

Tags: [code]; [count] a host run; [console]; [record] an earlier document; [inference]; [estimate].

## In short

- **What was wrong:** the music played, but the picture was a repeated tile. The game asks for a 4 MiB block for its 3D
  work. Beside the reader there was no room for it, and the game drew from address 0 instead.
- **The fix:** the reader changes one number in the game before it starts, so that it asks for 3.75 MiB. Its 3D library
  uses at most the first 2 MiB of the block [record: the study, section 3].
- **What changes on the card:** K-UI, and one new reader file that only Yamazaki uses. Every other game keeps its reader
  file and its route [count].
- **Odds:** about 0.7 that it plays with a right picture and music at its first run [estimate].

## The files

| File | Build | Size | Payload CRC-32 |
|---|---|---:|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | K-UI `805766aa1783` | 4,040,904 | `78CAA5BD` |
| `KUI/apps/games/retail-native-cdda-y.kui` | reader `091554d03891` | 375,472 | `0FCF14DC` |
| `KUI/apps/games/retail-native-cdda-b1.kui` | reader `9b45e89e94cc`, the file of the [six-game ZIP](cdda-b1-delivery.md) | 375,692 | `75B6A64F` |

The six-game reader is in the ZIP because this K-UI follows that ZIP's K-UI and sends the six games to that file. So this
ZIP can stand in for it. SHA-256s are in the [inventory](evidence/cdda-yamazaki-delivery/package-INVENTORY.json).

## The source

| Commit | What it changes |
|---|---|
| `0849b06e` | Reader: Yamazaki's row in the memory-fit table, behind `TOY_YAMAZAKI_FIT` (off unless set) |
| `091554d0` | The recipe: the everyday CD music reader's, with the 224-slot map and that switch. It names the reader's build |
| `56dcaa41` | K-UI: Yamazaki goes to the new file, known by build, size and CRC-32. Rogue Spear (E) keeps kit D's reader |
| `805766aa` | The reader-inputs hash, now `c0267822…`, after every accepted reader was shown to rebuild to its bytes |

The K-UI was built from `805766aa1783`, which changes the hash only.

## Host checks

The numbers are section 7.4 of the study. Results, one file each: [evidence](evidence/cdda-yamazaki-build/README.md).

| # | Check | Result |
|---|---|---|
| 1 | Accepted readers rebuild to their bytes | Pass: 30 readers, all the same bytes. 12 with runs, 15 delivered before runs, round B1's, and the two that round B1's own check had left out: the everyday New reader `8ba142e721b5` and Deep Fighter's `f6419bb24044`. None of the 24 Windows CE readers uses a changed file; they were not rebuilt |
| 2 | Reader Y against a build with the long map alone | Pass: the five resident parts are equal. Only the start-up stage differs |
| 3 | The row on the owner's program | Pass: one byte changes. Each of the nine rows takes its own program and refuses the other eight |
| 4 | The game's start-up in the model | Pass: all four memory requests are met. It is a host model with no interrupts and no drive |
| 5 | All 426 programs, before and after | Pass: only Yamazaki's answer differs, and only by its reader file |
| 6 | K-UI's launch path | Pass, with authored programs: Yamazaki takes Y. A missing or wrong file is refused with its text. Rogue Spear still takes kit D's reader |
| 7 | The 224-slot map | Pass on the host: 206 slots, the owner's count, and 224 read back right; 225 is refused. The layout on the card is an invented one with the owner's count |
| 8 | VGA, and the stage's size and stack | VGA and size pass. **The deepest stack use is not proved:** the repository's tool for it refuses the standard reader too. Every stage function's own stack use equals the long-map build's |
| 9 | The K-UI | Pass: every line contained, `boot.kui` = `runtime.kui`, launch and witness tests |

Three more, because the owner may still run the three other ZIPs of 24 December on this K-UI: it admits Deep Fighter's
reader `f6419bb24044`, Looney Tunes takes `5708ddc599b8`, and the six games of round B1 take `9b45e89e94cc`.

## The independent read

By a second reader, on `56dcaa41`, before the K-UI was built. **Nothing blocks, and nothing was changed after it.** It
checked the row, the one load of the number, the room left and the map itself, on the owner's program. It read the
results of the readers' rebuilds and did not repeat them. It did not check the start-up model, the 426 programs, the
Windows CE recipes or the K-UI build.

- One gap it named: no committed test ties K-UI's row to the built reader file, as round B1's test does for its file.
  The launch-path check in the evidence covers it for this file. A later wrong value there would make K-UI refuse the
  game, not start it wrongly.

## The console round

- **One launch:** Yamazaki (J). CD music On, Background loading New (X), RAM patches Off, Virtual VMU Off.
- **No control.** The change reaches one named disc, and the host checks cover the rest. That is the owner's rule of
  13 December.
- Do not press A+B+X+Y+Start: it leaves the game for the console's menu, and that was not checked beside this reader.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the page 2/2 photo, one line.

The table that reads the result is in the [study](cdda-yamazaki-study.md), section 7.5.

## Delivery

- **ZIP:** `KUI-CD-Music-Yamazaki-24DEC2026-1927-CST-805766aa1783.zip`, 12,333,488 bytes, SHA-256
  `0f6a066e9f3e27691130d8b3ec07fa53832ececd28f09de49628f4ab3b4a64ad`. The archive is not in the repository; its
  README, inventory and hashes are [here](evidence/cdda-yamazaki-delivery/).
- **Inside:** `1-NEW/` with the K-UI, reader Y and the six games' reader; `2-BACK/` with K-UI `9697e21d4a05`, the last
  one the owner's console has run.
- **Status:** sent to the owner on 24 December 2026. Not run yet.

## Not established

- Anything on a console. The 224-slot map has not run there with SCI3 and runs.
- Whether kit D's 16 dry rings in 42 seconds came from the game reading address 0, or from the longer map.
- The rest of section 8 of the study.
