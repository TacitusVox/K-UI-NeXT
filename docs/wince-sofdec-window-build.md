<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Championship Surfer with a shorter slow spell: build record

1 January 2027. **Run on the console the same day and accepted by ear: the repeated sound in Mattel is gone, and the slow share passes. SHORT and LATE were not captured ([result](#console-result-1-january-2027)).** Step 1 of [the spec](wince-sofdec-window-spec.md), from [the study of Surfer's movie sound](wince-sofdec-sound-study.md). Nothing went to Main.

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

## Console result, 1 January 2027

**Accepted by ear.** "I think that fixed the Surfer game. It ran pretty well." and "Repeated sound in Mattel logo was gone or unnoticeable." [owner]. `STREAM.TXT` came back, slot 21; no photo of the GAME RETURN screen.

**Everything the file can judge passes. SHORT and LATE were not captured:** they are only on that screen. So the drop in shortfalls is heard, not counted. No relaunch for the photo: the next step is the same either way.

| Counter | Surfer 3 | Expected | Pass | This run |
|---|---|---|---|---|
| Blocks at half speed | 43.7% | about 12% | at most 25% | **11.9%, passes** |
| Lost bytes per 1,000 blocks | 35.5 | 35 to 45 | recorded | 42.5 |
| Drive error, pending | 0 / 0 | 0 / 0 | 0 / 0 | **0 / 0, passes** |
| SHORT: live intro, Mattel, Krome | 83, 42, 5 | 15 to 30, 0 to 10, 0 to 5 | at most 40, 20, 10 | not captured |
| LATE, share of N | 49 / 63 / 52% | about the same | at most 10 points worse | not captured |
| By ear: the repeated sound in Mattel | there | gone or rarer | the owner's word | **"gone or unnoticeable", passes** |

- **The right reader:** the slot names build `0148eafcadc1`, T41403N, BOOTCRC `3196C7E7`.
- **A complete run, as far as the file shows:** 35,210 sectors read against Surfer 3's 35,156, and the same last sector, 506274. The three movies are 32,768 of them, so a skipped intro would show. The spec's own proof (SFD LIVE, RUN 3, EXIT 3, about 845 samples) is on the photo.
- **A 64 KiB read took about 64 ms of card time, where Surfer 3's took 78** [computed, the study's costs]. The study expected 64. The movies need one every 101 to 105 ms.
- **The price is as expected:** 20% more lost bytes per block. At full speed the rate is the same (39.7 against 40.8). At half speed it rose from 28.7 to 62.6: the slow blocks are now only those right after a loss [inference].
- Two CRC errors, as in Surfer 3's run; both blocks were read again.

[The slot](evidence/wince-sofdec-window/console-2027-01-01/slot-021.txt), [the counters of all three Surfer runs](evidence/wince-sofdec-window/console-2027-01-01/counters.txt), [the script](evidence/wince-sofdec-window/result.py).

**Why those counts were only on the screen, and what the next test build must do** [code]

- Surfer 3 writes its report first (`save()`, `armada_ce_stream_report.c`) and works out the movie rows afterwards, for the screen alone (`kui_sfd_result()`, `sfd_proof.inc`).
- Surfer 4 already saved them, in the rows `S4`, `SM`, `SK` and `SI`, and they fitted: slot 20 has them and its END REPORT line. This build kept Surfer 3's source unchanged, so it lost them.
- **The next Windows CE test build saves SHORT, LATE, N, RUN and EXIT in `STREAM.TXT`, and its README asks for no photo.** Take only the end-of-game export from Surfer 4 (`kui_sfd_export()` and its four rows). The values are in memory by then, so nothing is added while the game runs. Surfer 4's per-read additions are not needed for it. Check the room when it is built.

**Next, not started; each waits for the owner's go:** the untouched player (spec, step 2), and the setting in every Windows CE reader (step 3).

## Building it again

[build.sh](evidence/wince-sofdec-window/build.sh), [compare.py](evidence/wince-sofdec-window/compare.py), [selection.py](evidence/wince-sofdec-window/selection.py), [package.py](evidence/wince-sofdec-window/package.py).
KallistiOS `fcfa7d869471`, GCC 15.2.0, binutils 2.45.1 and Newlib 4.6.0, built from source for this.
