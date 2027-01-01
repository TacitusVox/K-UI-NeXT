<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE readers: a shorter slow spell after a lost byte (spec)

31 December 2026. **Step 1 is built: [build record](wince-sofdec-window-build.md), 1 January 2027. Run on the console that day: [result](wince-sofdec-window-build.md#console-result-1-january-2027).** **Step 2 passed on the console that day too: [record](wince-surfer-own-player.md#console-result-1-january-2027). [Step 3 waits](wince-surfer-own-player.md#step-3-waits-1-january-2027) for the cause of the KISS and Resident Evil 2 freezes: the files that froze already have its setting.** It follows from [the study of Surfer's movie sound](wince-sofdec-sound-study.md). One change against Surfer 3, with the same counters. No game edit is added, K-UI does not change, and there is no new code.

Tags: [console], [code], [computed] from console numbers, [model] Flycast with the reader model, [estimate].

## 1. The change

| After a lost byte the reader reads at half speed for | Today | New |
|---|---|---|
| this many blocks | 16 | **2** |
| at most, when losses follow within 8 blocks | 64 | **16** |
| Settings of the recipe | `KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2` | `KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3` |

- The rule itself is `slow_overrun()` in `src/experimental/sci3/sci3.c`. It stays as it is.
- **Every Windows CE reader has these two settings,** so the change belongs to no game. Surfer comes first because it has the counters and a saved run to compare with.
- All 50 Windows CE files were built with them once, on 28 December, and passed their host checks ([record](evidence/wince-slow-window-2/README.md)). That run saved no counts, and its one movie game was short of processor time.

**Why it should work**

- In Surfer's movies the slow spells cost 2.8 of Mattel's 10.7 s and 19.3 of the intro's 89.5 s [computed]. Half speed still loses 29 bytes per 1,000 blocks against 41 at full speed [computed].
- A 64 KiB read should take about 64 ms of card time instead of 78 [estimate]. The movies need one every 101 to 105 ms and the game takes 15 to 25 ms between two [computed].

## 2. Build

1. **Source: Surfer 3's, unchanged.** Commit `ab548f9f` on `codex/wince-reader-handoff`, or base `5b96ac29` with `reader.patch` of the kit `KUI-WinCE-CD256-Surfer3-Source-Checks-31DEC2026-1430-CST-a743badcc034.zip`.
   Not the branch's end, which is Surfer 4.
2. **First build Surfer 3 itself** with the kit's `build.sh`. It must be the delivered module, byte for byte: 174,316 bytes, CRC32 `3E5CC70C`. If not, stop: the toolchain differs.
   The kit names KallistiOS `fcfa7d869471`, GCC 15.2.0, Newlib 4.6.0 and binutils 2.45.1.
3. **Then the same command with the two settings added** to the `make` line. A dry run of the recipe shows that only the two window values change, in all 25 compile commands [code].
4. **Give it its own build ID.** The source is the same, so the kit's rule would give Surfer 3's again. Use the first 12 digits of the SHA-256 of `reader.patch` followed by the line `KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`.
5. **The ZIP:** one file, `KUI/apps/games/ce-cdda-28ed98cbb3b9.kui`, with Surfer 3's in `2-BACK/`. It needs K-UI `fd3df5a0f801` or `a41ab75b56b9` and `ce-boot.kui` `27923cdf4ae7`, as Surfer 3 did.

## 3. Checks before the ZIP

| Check | Pass |
|---|---|
| New module against Surfer 3's | differs only in the two constants (16 to 2, 1 to 2), the build ID and the checksums; same size, same addresses, the resident still ends at `0x8c00d7c0` |
| `make test-ce-slow-after-overrun` | passes; it has the 2 and 3 case already |
| `SCI3_CE_WINDOW=2 SCI3_CE_ADAPT=3 tests/run_sci3_ce.sh` | passes, same results as at 16 and 2 |
| The kit's `token/run.sh` and `transport/run.sh`, with their two window values changed | pass |
| The kit's launch selection for both K-UI builds | picks the new module for Championship Surfer (US) |
| One independent read of the difference and the README | nothing against it |

## 4. Console run

**One launch of Championship Surfer (US, T41403N V1.002). No control:** only its own reader file changes, so no other game can be affected.

Cold boot, CD music On, Background loading On - New (X), RAM patches Off, virtual VMU Off. Let Mattel, Krome and **the whole live intro** play, 1 min 45 s. At the title press A+B+X+Y+Start and photograph the GAME RETURN screen. Bring back the photo and `STREAM.TXT`.

| Counter | Surfer 3, saved | Expected | Pass |
|---|---|---|---|
| Blocks at half speed (`slow_blocks` of `blocks`) | 43.7% | about 12% [estimate] | at most 25% |
| SHORT, live intro | 83 | 15 to 30 | **at most 40** |
| SHORT, Mattel | 42 | 0 to 10 | at most 20 |
| SHORT, Krome | 5 | 0 to 5 | at most 10 |
| LATE, share of N | 49 / 63 / 52% | about the same | no movie more than 10 points worse |
| Lost bytes per 1,000 blocks (`overruns`) | 35.5 | 35 to 45 | recorded, not judged |
| Drive error, pending | 0 / 0 | 0 / 0 | 0 / 0 |
| By ear: the repeated sound in Mattel | there | gone or rarer | the owner's word decides |

- The run counts only if the screen says SFD LIVE, RUN 3 and EXIT 3, and the live intro has about 845 samples or more.
- **Judge by the half-speed share and the live intro first.** They vary little from run to run. Mattel alone can move by 20 by chance [model].
- LATE is not expected to improve here. In the model Surfer 2's loading thread keeps about half the requests late. Step 2 takes that up.

## 5. What the result means

| Result | Next |
|---|---|
| Half-speed share down, SHORT passes | Step 2 below |
| Half-speed share down, SHORT not | The data is no longer the limit, or Surfer 3's own edits are. Step 2 is still the next test, because it takes those edits out |
| Half-speed share hardly down | Losses come closer together than the counters suggest. Back to 16 and 2; the card stream is then the way |
| Anything worse by ear | Back to Surfer 3 from `2-BACK/` |

**Step 2, a run of its own: the same reader with the untouched player.** Take out every Surfer edit but the five that count (file offsets `0x84184`, `0x8421e`, `0x84d90`, `0x85842`, `0x85866`). In the model these five work
alone and count right, and with the new setting the untouched game has 0 / 0 / 0 shortfalls and far fewer late pictures. If the console agrees, no per-game edit is left.
The screen's SFD LIVE check looks for Surfer 3's clock and sound budget. For step 2 it must look for the game's own.

**Step 2 must also save the movie counts in `STREAM.TXT`** (SHORT, LATE, N, RUN, EXIT), so that no photo is needed: [how](wince-sofdec-window-build.md#console-result-1-january-2027). The same goes for any later Windows CE test build that counts movies.

**Step 3, also its own run: the two settings for every Windows CE reader.** New defaults in the recipes, all files rebuilt, at most two controls. Super Runabout (US) is one: it loses the most bytes, and with CD music.

## 6. Not in this step

- No edit of the movie player, by title or by code. The study found the player's code in all three games, should one ever be needed.
- Not the faster check: this module has 64 bytes free. Not the card stream: on hold.
- Maximum Pool will not get better from this. Its movies wait for the processor.

## 7. Order

| Step | Model and effort | Console |
|---|---|---|
| 1. This build, its checks, one independent read, ZIP | Opus, high; ultracode off | one launch |
| 2. The untouched player with the counters | Opus, high; ultracode off | one launch |
| 3. All Windows CE readers | Opus, high; ultracode off | at most two controls |

This spec had no second reader. The independent read belongs to the build.
