<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Championship Surfer with its own movie player: build record

1 January 2027. **Run on the console the same day and accepted by ear; every count passes ([result](#console-result-1-january-2027)).** Step 2 of [the spec](wince-sofdec-window-spec.md). Step 1 was [the shorter slow spell](wince-sofdec-window-build.md), accepted by ear the same day. Nothing went to Main.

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
| New module against `0148eafcadc1` | 264 bytes smaller: the loader with the edits' table lost 536 and the controller grew by 272. The part beside the game still ends at `0x8c00d7c0` and differs only in the build ID and one address, which moved with the controller ([list](evidence/wince-surfer-own-player/results/difference.txt)) |
| The counter on an SH-4 model | 514 reads of the count and 5,040 cursor cases; five launches act as the untouched code does |
| Admission, edits and putting back after a fault, on the model | pass; a wrong program, a stale one and a split read are refused |
| Replay of Mattel's first 17 reads, and of the program's load | pass, 9,637 and 16,473 checks |
| The samples with the original player's values | SFD LIVE at both sound rates, 146 checks. **On made-up memory images:** the kit's log has one Flycast capture of the untouched game, with selector 1 and 576 at 22,050 Hz; 1,152 at 44,100 Hz rests on the code alone |
| The rows, from the saved slot back through `result.py` | come back as written |
| `tests/test_ce_report.py` | passes |
| Launch selection on K-UI `3a1d5ff7043f`, `a41ab75b56b9` and `fd3df5a0f801` | picks the new file for Championship Surfer (US). The report differs from step 1's in one number, an offset 264 lower, as the file is smaller |

Output: [checks](evidence/wince-surfer-own-player/results/checks.txt). The driver's own suites were not run again: `sci3.c` and its two settings are step 1's.

One check of the kit had to change. It closes a movie twice, which was clean only with Surfer 3's own guard. Now it wants the edited and the untouched code to act alike there.

**Not done:** no Flycast run of this module. The study's model ran the untouched game with these five edits and this setting, and had no shortfall in any movie [model]. That model orders the cases right but not their size: for Surfer 3 it had 0 to 22 in Mattel where the console had 42.

**One independent read,** as the spec asks: nothing blocks the ZIP, and nothing against the edits, the observer's safety or the rows. Taken from it:

- The README says what to do if the launch screen finds no report file.
- The game's own clock and budget do not prove that the counter went in, because an unedited game has them too. The run counts only with state 1, and `result.py` says so when it does not.
- The table below has a row for a run that sounds right but misses a count.

## The console check

`KUI-Surfer-Own-Player-01JAN2027-1338-CST-abb301276619.zip`, 223,704 bytes, SHA-256 `7e9440c836c139faf63c7c4f1cfa7863bdf3969236963e8c35f4d6a02e5ddd26`, in the project files under `surfer-movie-sound/`.

**One launch of Championship Surfer (US, T41403N V1.002), no control:** only its own reader file changes. [The README](evidence/wince-surfer-own-player/package-README.txt) has the steps.

| Counter | Surfer 3 | Step 1 | Model, this setting | Pass |
|---|---|---|---|---|
| Blocks at half speed | 43.7% | 11.9% | | at most 25% |
| SHORT: live intro, Mattel, Krome | 83, 42, 5 | not captured | 0, 0, 0 | at most 40, 20, 10 |
| LATE, share of N: Mattel, Krome, live intro | 49 / 63 / 52% | not captured | 1 to 14%, Krome about a third | no movie more than 10 points worse than Surfer 3; expected far lower |
| Drive error, pending | 0 / 0 | 0 / 0 | | 0 / 0 |
| By ear and eye | repeated sound in Mattel | gone or unnoticeable | | no worse than step 1; the owner's word decides |

It counts only with state 1 (first value of row `T`), RUN 3, EXIT 3, about 845 samples in the live intro, and every sample with the game's own clock and budget.

| Result | Next |
|---|---|
| Passes | Step 3: the setting in every Windows CE reader, with the game's own player in Surfer too. It waits for the owner's go |
| Sounds right, but SHORT or LATE misses its limit | The limits come from Surfer 3's player, and a count is not always heard. The owner's word and the half-speed share decide, and the numbers go to the owner before step 3 |
| The run does not count | Nothing is decided; say why, and ask for one more launch only then |
| Repeated sound is back | The player edits do help. Back to `0148eafcadc1` from `2-BACK/`, and step 3 is weighed again |

## Console result, 1 January 2027

**Passes.** "Everything sounded good on Championship surfer" and "Movies looked good - can't tell if they looked the same or better than before" [owner]. `STREAM.TXT` came back, slot 28. One run.

| Counter | Surfer 3 | Step 1 | This run | Pass |
|---|---|---|---|---|
| Blocks at half speed | 43.7% | 11.9% | **13.8%** | at most 25%: yes |
| SHORT: live intro, Mattel, Krome | 83, 42, 5 | not captured | **1, 0, 1** | at most 40, 20, 10: yes |
| LATE, share of N: Mattel, Krome, live intro | 49 / 63 / 52% | not captured | **2 / 35 / 2%** (2 of 100, 27 of 78, 20 of 1,269) | yes |
| Drive error, pending | 0 / 0 | 0 / 0 | 0 / 0 | yes |
| Lost bytes per 1,000 blocks | 35.5 | 42.5 | 48.7 | recorded, not judged |
| Card time of a 64 KiB read [computed] | 78.4 ms | 64.1 ms | 65.9 ms | |

- **It counts:** reader `abb301276619`, T41403N, BOOTCRC `3196C7E7`, state 1, RUN 3, EXIT 3, and all 1,447 samples with the game's own clock and budget.
- **Never empty:** no request found the sound buffer with nothing ready.
- **The live intro has 1,269 samples, not 845.** The movie is no longer: 86.5 s from first to last request. The player asks more often for less when its data is on time. The model shows the same: 94 requests in the intro's first seconds at the old setting, 141 at the new one. So LATE's share has a larger base here; 20 of 845 would still be 2%.
- **LATE counts requests that met a late picture, not pictures.** The owner saw no clear difference from step 1, whose LATE is not known.
- **3,452 sectors beyond the three movies, step 1 had 2,442.** Surfer 4's run had 3,927. Not looked into; a longer stay at the title would do it [guess].
- **The model was right for Surfer** in order and nearly in size: 0 / 0 / 0 and 7 / 35 / 6%.

[The slot](evidence/wince-surfer-own-player/console-2027-01-01/slot-028.txt), [the counters](evidence/wince-surfer-own-player/console-2027-01-01/counters.txt).

**So Surfer needs no edit of its player.** Its final reader is the plain recipe with the new setting; the five counting edits and the observer go with the test build.

### Step 3 waits, 1 January 2027

KISS Psycho Circus (US) and Resident Evil 2 (US) froze in a movie today on reader `96caf34c4214` [owner].
**That build already is step 3 for these two games:** the [28 December files](evidence/wince-slow-window-2/README.md) have the 2 and 3 setting, in all but the two European discs.

- This does not show that the setting is the cause. Resident Evil 2's intro halted in [November's tests](wince-slow-window-test.md) too, with long slow spells. KISS (US) with CD music On has no saved good run at either setting. KISS (Europe), which black-screened, has the old setting.
- It does mean that the setting must be ruled out before it goes into every reader. If the cause is found elsewhere, its fix is likely to go into the same files, and one rebuild does for both.
- **From the freeze work, 1 January, 16:02 CST:** `KUI_CE_SOFDEC_CLOCK` (reader `5b054bec2fa4`) failed on the console in Resident Evil 2 and goes into no reader. That game's picture freezes because its own loop asks Windows CE for the screen without ever sleeping, so the player's picture thread gets no time; late data is not the cause. Of 86 discs looked at, only that game has the loop. Surfer waits properly and needs nothing. The correction will be a switch for that loop only, on `claude/project-thread-n1quic` (`docs/evidence/wince-movie-freezes/emulator/README.md`, commit `688dbde1`). KISS (US), whose file had 2 and 3, was unexplained at the last word. Step 3 still waits.
- **Order:** the cause first; the fix tried alone on the games that froze; then one rebuild with the fix and the setting, as two source commits.

## Building it again

[build.sh](evidence/wince-surfer-own-player/build.sh), [checks.py](evidence/wince-surfer-own-player/checks.py), [package.py](evidence/wince-surfer-own-player/package.py); launch selection with [step 1's selection.py](evidence/wince-sofdec-window/selection.py). Same toolchain as step 1. The checks need the Surfer 3 kit and the owner's disc; neither is in the repository.
