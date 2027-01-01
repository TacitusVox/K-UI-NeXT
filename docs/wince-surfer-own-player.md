<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Championship Surfer with its own movie player: build record

1 January 2027. **Built and checked on the PC. Not run on a console yet.** Step 2 of [the spec](wince-sofdec-window-spec.md). Step 1 was [the shorter slow spell](wince-sofdec-window-build.md), accepted by ear the same day. Nothing went to Main.

## What it is

- **Reader `abb301276619`, one file:** `ce-cdda-28ed98cbb3b9.kui`, 174,052 bytes, payload CRC32 `6A805703`.
- **The game's movie player is its own again.** Of Surfer 3's 15 edits of the program, the ten that changed the player are out. The five that only count stay: 144 bytes at file offsets `0x84184`, `0x8421e`, `0x84d90`, `0x85842` and `0x85866`.
- **The slow spell is step 1's:** `KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`.
- **The movie counts are saved in `STREAM.TXT`,** so no photo is needed.
- The screen's SFD LIVE now asks for the game's own clock (selector 1) and sound budget (576 at 22,050 Hz, 1,152 at 44,100 Hz), where it asked for Surfer 3's.

**What the run answers:** does the new slow spell alone keep the movies fed? If so, Surfer needs no edit of its player, and the setting can go into every Windows CE reader (step 3).

Source: Surfer 3 (`ab548f9f` on `codex/wince-reader-handoff`) and [from-surfer3.patch](evidence/wince-surfer-own-player/from-surfer3.patch). Three files change: `src/loader/qsk.c`, `src/loader/sfd_proof.inc`, `src/loader/armada_ce_stream_report.c`. The driver `sci3.c` does not.

## The saved rows

Hexadecimal, after the `R` and `RR` rows. They are worked out once, when the game has ended. Nothing is added while it runs. [result.py](evidence/wince-surfer-own-player/result.py) prints them as a table.

| Row | Values |
|---|---|
| `T` | state, samples, samples with the game's own clock and budget, count word (RUN and the three SHORT), launch number at the end (EXIT) |
| `TM`, `TK`, `TI` (Mattel, Krome, live intro) | N, MINPCM, MINDS, LOW10, LATE, first to last request in ms, samples with nothing ready, requests |

## Checks

| Check | Result |
|---|---|
| The program's edits in the module against the kit's five counter edits | the same, 144 bytes in three 2 KiB windows |
| New module against `0148eafcadc1` | 264 bytes smaller: the edits' table. The part beside the game still ends at `0x8c00d7c0` and differs only in the build ID and one address, as the controller before it grew by 272 bytes ([list](evidence/wince-surfer-own-player/results/difference.txt)) |
| The counter on an SH-4 model | 514 reads of the count and 5,040 cursor cases; five launches act as the untouched code does |
| Admission, edits and putting back after a fault, on the model | pass; a wrong program, a stale one and a split read are refused |
| Replay of Mattel's first 17 reads, and of the program's load | pass, 9,637 and 16,473 checks |
| The samples with the original player's values | SFD LIVE at both sound rates, 146 checks. **On made-up memory images:** no capture of the untouched player in the game was at hand |
| The rows, from the saved slot back through `result.py` | come back as written |
| `tests/test_ce_report.py` | passes |
| Launch selection on K-UI `3a1d5ff7043f`, `a41ab75b56b9` and `fd3df5a0f801` | picks the new file for Championship Surfer (US). The report differs from step 1's in one number, an offset 264 lower, as the file is smaller |

Output: [checks](evidence/wince-surfer-own-player/results/checks.txt). The driver's own suites were not run again: `sci3.c` and its two settings are step 1's.

One check of the kit had to change. It closes a movie twice, which was clean only with Surfer 3's own guard. Now it wants the edited and the untouched code to act alike there.

**Not done:** no Flycast run of this module. The study's model ran the untouched game with these five edits and this setting, and had no shortfall in any movie [model].

**One independent read,** as the spec asks: running.

## The console check

The ZIP follows the read.

**One launch of Championship Surfer (US, T41403N V1.002), no control:** only its own reader file changes. [The README](evidence/wince-surfer-own-player/package-README.txt) has the steps.

| Counter | Surfer 3 | Step 1 | Model, this setting | Pass |
|---|---|---|---|---|
| Blocks at half speed | 43.7% | 11.9% | | at most 25% |
| SHORT: live intro, Mattel, Krome | 83, 42, 5 | not captured | 0, 0, 0 | at most 40, 20, 10 |
| LATE, share of N: Mattel, Krome, live intro | 49 / 63 / 52% | not captured | 1 to 14%, Krome about a third | no movie more than 10 points worse than Surfer 3; expected far lower |
| Drive error, pending | 0 / 0 | 0 / 0 | | 0 / 0 |
| By ear and eye | repeated sound in Mattel | gone or unnoticeable | | no worse than step 1; the owner's word decides |

It counts only with RUN 3, EXIT 3, about 845 samples in the live intro, and every sample with the game's own clock and budget.

| Result | Next |
|---|---|
| Passes | Step 3: the setting in every Windows CE reader, with the game's own player in Surfer too. It waits for the owner's go |
| Repeated sound is back | The player edits do help. Back to `0148eafcadc1` from `2-BACK/`, and step 3 is weighed again |

## Building it again

[build.sh](evidence/wince-surfer-own-player/build.sh), [checks.py](evidence/wince-surfer-own-player/checks.py), [package.py](evidence/wince-surfer-own-player/package.py); launch selection with [step 1's selection.py](evidence/wince-sofdec-window/selection.py). Same toolchain as step 1. The checks need the Surfer 3 kit and the owner's disc; neither is in the repository.
