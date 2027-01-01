<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Championship Surfer with a shorter slow spell: build record

1 January 2027. **Built and checked on the PC. Not run on a console yet.** Step 1 of [the spec](wince-sofdec-window-spec.md), from [the study of Surfer's movie sound](wince-sofdec-sound-study.md). Nothing went to Main.

## What it is

- **Reader `0148eafcadc1`, one file:** `ce-cdda-28ed98cbb3b9.kui`, 174,316 bytes, payload CRC32 `EC9D674F`.
- **Surfer 3 (`a743badcc034`) with one setting changed.** After a lost byte it reads at half speed for 2 blocks, up to 16, where it was 16 and up to 64 (`KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`).
- No source changed. Surfer 3's source is commit `ab548f9f` on `codex/wince-reader-handoff`; the recipes' defaults stay 16 and 2.
- The build ID is made from Surfer 3's `reader.patch` and the line with the two settings, as the spec says.

## Checks

| Check | Result |
|---|---|
| Surfer 3 built first with the kit's command | the delivered file, byte for byte (SHA-256 `92e0099b…`) |
| New module against Surfer 3 | two bytes of code: the constant 16 is 2, the doubling's bound 1 is 2, both in `slow_overrun()`. Beside them only the build ID and the checksums. Same size and same symbols in all 8 linked parts ([list](evidence/wince-sofdec-window/results/difference.txt)) |
| Compile commands | 25 carry the two values; nothing else differs |
| `make test-ce-slow-after-overrun` | passes, the 2 and 3 case included |
| `tests/run_sci3_ce.sh` at 16 and 2, and at 2 and 3 | both pass. The counts of checks and of slow runs differ a little, as the rule does |
| The kit's replay of Mattel's first 17 reads, and of the program's load | pass, with the same output at both settings |
| Launch selection on K-UI `fd3df5a0f801` and `a41ab75b56b9` | picks the new file for Championship Surfer (US), same report as Surfer 3's |
| The same on `3a1d5ff7043f`, the pack games test's K-UI | the same. Not in the spec; added because the owner runs both tests on one card |

All of it is in [results](evidence/wince-sofdec-window/results/host-tests.txt). The kit's selection check holds Surfer 3's build ID in its fixture; [the copy used here](evidence/wince-sofdec-window/selection.py) puts the new one in its place.

**Not done:** no Flycast run of this module. The study's model ran the setting, not this file. The gain on the console is not known.

**One independent read,** as the spec asks: nothing against the change, the module or the ZIP. Its two points:

- Taken: the README now says what to do when `STREAM.TXT` is full. The half-speed share is only in that file, not on the photo.
- Noted: the window is shared, so the music's blocks can use up its 2 blocks before the game's lost block is read again, or the other way round. That costs time, never wrong data: every block is still CRC-checked and the retry limit is unchanged.

## The console check

`KUI-Surfer-Movie-Sound-01JAN2027-0115-CST-0148eafcadc1.zip`, 224,222 bytes, SHA-256 `5a1cc9a6006b6faaeabde6384b8a58a978b5ee709d96bde07f9544ac4b775980`, in the project files under `surfer-movie-sound/`.

One launch of Championship Surfer (US) and no control: only its own reader file changes. [The README](evidence/wince-sofdec-window/package-README.txt) has the steps; what counts as a pass is in [the spec, part 4](wince-sofdec-window-spec.md#4-console-run).

It shares a card with two other tests of this night. They replace different files. Order: Toy Commander's read fix, this one (the same settings), then the pack games, whose launch files must be copied right after their own last game.

## Building it again

[build.sh](evidence/wince-sofdec-window/build.sh), [compare.py](evidence/wince-sofdec-window/compare.py), [selection.py](evidence/wince-sofdec-window/selection.py), [package.py](evidence/wince-sofdec-window/package.py).
KallistiOS `fcfa7d869471`, GCC 15.2.0, binutils 2.45.1 and Newlib 4.6.0, built from source for this.
