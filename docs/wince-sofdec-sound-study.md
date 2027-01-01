<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why Championship Surfer's movie sound runs short: study

31 December 2026. **Study only: no reader was built and nothing was run on the console.** The next step is in [the spec](wince-sofdec-window-spec.md).

It uses the saved counters of Surfer 3 and Surfer 4 ([handoff](https://github.com/TacitusVox/K-UI-NeXT/tree/codex/wince-reader-handoff/docs/wince-handoff)), the main programs of Championship Surfer,
Armada and Tomb Raider Chronicles (all US, kept private), and Flycast with a model of our card reader ([scripts and results](evidence/wince-sofdec-study/README.md)).

Tags: [console] the owner's Dreamcast; [code] read in the source or the program; [computed] from console numbers; [model] Flycast with the reader model; [estimate]; [inference].

## 1. In short

1. **The movie's data comes late, and our reader is why.** Mattel uses up 64 KiB every 101.2 ms and got it every 104.5 [computed]. What costs most is not the lost bytes but the slow spell after each one.
2. **Surfer 4 did not cause it, but made it worse:** its run lost 16% more bytes per block [console].
3. **Surfer and Tomb Raider carry the same movie player,** function for function. Armada's is older and partly different. All three can be found by their code. This fix does not need that.
4. **One reader setting helps every game:** after a lost byte, stay at half speed for 2 blocks instead of 16. In the model the untouched Surfer then plays its logos and the whole intro
   without one shortfall. No game edit, no new code.
5. **That setting was tried on 28 December, on a game it could not help.** Maximum Pool's movies are short of processor time, not of data [console], and no counts were saved.

## 2. Why the sound runs short

### What the console's counters say

| Surfer 4 [computed] | Mattel | Krome | Live intro |
|---|---|---|---|
| The movie uses up 64 KiB every | 101.2 ms | 101.0 ms | 104.9 ms |
| It got 64 KiB every | **104.5 ms** | 100.8 ms | **105.5 ms** |
| Shortfalls [console] | 43 in 10 s | 7 in 7 s | 212 in 88 s |
| Card time, the blocks alone | 5.3 s | 3.8 s | 43.9 s |
| added by blocks at half speed | **2.8 s** | 1.7 s | **19.3 s** |
| added by the lost bytes themselves | 1.1 s | 0.5 s | 5.4 s |
| Left between two reads | 15 ms | 19 ms | 25 ms |

- **There is no slack.** Two of the three movies got their data a little slower than they use it, the third just in time.
- **The slow spell costs about three times what the losses cost.** After a lost byte the reader goes on at half speed for 16 blocks, up to 64 when losses follow closely.
- **Half speed hardly protects.** It still lost 29 bytes per 1,000 blocks against 41 at full speed (Surfer 3), and 37 against 45 (Surfer 4).

### What the model adds

The model is Flycast with our reader's measured costs, its rule for slowing down, and losses set to the console's counts. Shortfalls in Mattel / Krome / the first 11 s of the intro:

| Surfer 3 [model] | Shortfalls |
|---|---|
| As it is, five runs | 0 to 22 / 19 to 29 / 50 to 65 |
| No byte is lost | 0 / 0 / 0 |
| Half speed costs no time | 0 / 0 / 8 |
| The reader takes no processor time | 0 / 0 / 6 |

- **In 95% of these shortfalls no coded sound was left:** the file had not come in.
- **The processor is busy too,** and that uses up the slack. Taking either load away all but ends the shortfalls.

### Surfer 4

- Surfer 3 has the same trouble on the console, and so have Surfer 2, the Intro build and the untouched game in the model.
- **Its extra sound service reads the sound chip's memory more often, so more bytes are lost:** 41.1 per 1,000 blocks against 35.5 [console], 39 against 34 in the modelled intro. Over the whole intro
  the model then has about a third more shortfalls (426 and 461 against 298, 323 and 353). The console's step from 83 to 212 is larger. The rest is chance or something the model lacks.
- **One run cannot rank two builds by Mattel.** The same build with other chance losses gave 0 to 22.

### Why plain Flycast was misleading

- In the handoff's Flycast tests the untouched game starved (343, 157 and 120 shortfalls). Surfer's player edits were made against that.
- **That came from the emulator's own disc drive.** It makes Windows CE's driver sleep to its next 25 ms tick after every read. Our reader tells the driver to wait for the drive's interrupt and raises it when
  the read is done (`src/core/retail_gd.c`, `KUI_RETAIL_CE`) [code].

| Untouched game, no byte lost [model] | Mattel | Krome | Intro |
|---|---|---|---|
| Waiting for the tick, as the emulator's drive does | 296 | 134 | 206 |
| Woken by the interrupt, as our reader does | 0 | 0 | 0 |

- **The console agrees with the interrupt.** Surfer 4's gaps between reads are 15, 19 and 25 ms [computed]. The model gives 12, 22 and 30 with the interrupt, and 31, 36 and 40 with the tick.
- So with its data on time the untouched player needs no help. Surfer 2 to 4 move the reads to a thread that runs only when nothing else wants to, which delays the next request.

## 3. The player in the three games

| | Championship Surfer | Tomb Raider Chronicles | Armada |
|---|---|---|---|
| The player's build date | 8 Dec 1999 | 8 Dec 1999 | 17 Aug 1999 |
| Against Surfer's 1,207 functions, 140 KB | | **all the same** | 825 the same or at least 95% alike, 40% of the bytes; 55 differ widely, 20% of the bytes |
| `DSOUND.DLL`, `SNDCORE.DLL` on the disc | | the same files | other builds |
| The sound driver's repeated read, where most bytes are lost | yes | yes | yes |

- "The same" leaves out only the addresses the linker filled in. Five more functions lie in that stretch in both programs; they belong to the C library and to the games.
- **It can be found by code.** Seven short runs of instructions, at the places the Surfer edits touch, occur exactly once in each of the three programs and nowhere else in the 254 programs and libraries on the discs.
- **Not known:** how many other games match. 64 of 131 Windows CE images have Sofdec files. No other disc was searched.
- An edit found this way would fit Surfer and Tomb Raider once its addresses are adjusted. Armada would need its own check. None is proposed, because section 4 does not need one.

## 4. What one change could help all of them

Shortfalls in Mattel / Krome / the first 11 s of the intro [model]:

| Change | Surfer 3 | Untouched game | Reaches | Price |
|---|---|---|---|---|
| Today | 13 / 29 / 65 | 85 / 40 / 11 | | |
| **Half speed for 2 blocks, up to 16** | 0 / 6 / 22 | **0 / 0 / 0** | every Windows CE reader | two constants |
| Half speed for 1 block, never more | 0 / 3 / 12 | 0 / 0 / 0, with other losses | the same | the same, and no guard for games that lose far more |
| The faster check of 29 December | 0 / 8 / 51 | not run | not the CD music readers, no room | built |
| The card stream | 0 / 0 / 0 | 0 / 0 / 0 | every reader | large, [on hold](wince-card-stream-spec.md) |
| The sound driver no longer costs a byte | 0 / 1 / 2 | not run | a patch for each driver build | not proposed |

- **Whole intro, 87 s:** Surfer 3 falls from 491 to 159, or from 353 to 56 with losses set to its own run. The untouched game has none in either case.
- **Three other ways to spread the losses** that fit the console about as well give the same order.
- **Without the emulator:** from the console's two loss rates alone, a 64 KiB read takes 78 ms now and would take 64 [estimate]. The share of blocks at half speed would fall from 44% to about 12%. The same sum gives 41% for
  today's setting, where the console counted 43.7%.
- **The price:** about 15% more lost bytes, or 0.7 ms more processor time a read [estimate].
- **It would be slower only** if full speed lost over 314 bytes per 1,000 blocks more than half speed does. The worst measured is Super Runabout with 92 more (152 against 60).

**The other Sofdec games**

- **Tomb Raider and Armada:** no shortfall in the model with either setting, over the first 35 and 39 s of their movies, which need less data (about 485 KiB/s against 610 to 634). No gain and no harm expected.
- **Maximum Pool:** not helped. Its decoder is short of processor time.
- **Precedent:** the step from 64 blocks to 16 "seemed to fully fix Super Producers" [console, [21 November](wince-slow-window-test.md)]. Its movie needs 625 KiB/s.

## 5. How far to trust the model

- **It matches:** late pictures (34 to 51%, 61 to 66% and 51 to 52% of the requests, against 49, 63 and 52% on the console), the gaps between reads, and the length of each movie.
- **It does not match:** Mattel's shortfalls (0 to 22 against 42) and the whole intro's (298 to 491 against 83). So only the order of the cases is used, never the counts.
- The losses are set to the console's totals. Which events cause them, beside the sound driver's read, is [inference].
- **Reading ahead could not be judged.** Windows CE hangs in the model when a read ends inside the call that started it. 4x4 Evolution crashed with read-ahead [in November](wince-pool-readahead-test.md).

## 6. Not known

- What the console does with the shorter spell. Only a run with counters can tell.
- How Tomb Raider's and Armada's movies do on the console with today's reader. No counts exist.
- How much an untouched Surfer would gain in pictures. In the model its late requests fall from about half to 1 to 14%, and in Krome to about a third.
