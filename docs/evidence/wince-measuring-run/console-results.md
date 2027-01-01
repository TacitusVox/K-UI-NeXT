<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE measuring run: console results (29 December 2026)

Module `053d44333548`. Four sessions, all saved and complete, sampling without gaps, no warnings: Maximum Pool twice (A: 114 s with
play, B: 50 s of movies), Sno-Cross (124 s), Bust-A-Move 4 (127 s). KISS was not reported.
**The owner saw:** Maximum Pool's intro was "pretty bad and the audio clipped"; Sno-Cross's frame rate seemed to "chug by pretty bad too".
The watchdog, the save and the end page worked on the console. `[console]` unless tagged.

## Where the time goes

| Part | Pictures/s | Idle | Game and its movie code | Reader (interrupts + calls) | Card |
|---|---|---|---|---|---|
| Maximum Pool, title movies | 60 | 0% | 70% + 15% Windows CE library | 14.3 + 2.2% | 607 KiB/s, 45 bytes lost a second |
| Maximum Pool, between movies and in menus | 43 to 50 | 1 to 12% | 10 to 25%; window manager 21 to 34%, kernel 26 to 37% | 0 | mostly nothing read |
| Maximum Pool, play | 60 | 17% | even | 0 | nothing read |
| Sno-Cross, movie | 23.6, uneven | 1% | 84% + 7% library | 5.0 + 0.6% | 230 KiB/s, 12 bytes lost a second |
| Bust-A-Move 4 | 60 | 78 to 81% | 13% | about 3% | 0 bytes lost |

- **Maximum Pool's movies are short of processor time, not of data.** Each 64 KiB read is followed by 19 to 30 ms without one. The busy addresses are in the
  program's sections `SFD_I`, `SFD_P` and `SFD_B`: CRI Sofdec 1.21, decoding. The reader takes 16.5% of the processor there. A disc drive's own
  DMA takes next to nothing [inference], so this is the difference from the original disc.
- **The menus are not the reader's doing.** Nothing is read while they run below 60. The time goes to Windows CE's window manager (`gwes.exe`, by its address range)
  and the kernel's calls. No change to the reader can help there.
- **Sno-Cross's movie** is also at the limit of the processor, but the reader's part is only 5.6%. For about 8 s, 90 to 98 s before the end, it showed
  no new picture and read nothing, while the controller drivers were busy. The cause is not known.

## Why bytes are lost: found

| Interrupted instruction | Maximum Pool A | B | Sno-Cross |
|---|---|---|---|
| `sndcore.dll`, the sound driver | 457 of 469 | 1,258 of 1,300 | 875 of 1,256 |
| of these right after one load instruction | 363 | 923 | 668 |
| the game's own code | 12 | 42 | 379 |

The routine reads one word of the sound chip's memory, waits, and reads it again until both agree (`sndcore` + `0x29d4` from its code's start [code]). Such a read holds the
bus until the sound side answers. A card byte lasts 0.64 us. It comes in bursts about 16 ms apart. This replaces the study's guess that the game's program does it in general.
Bust-A-Move 4 lost none. Samples were near a loss in 9 of 3,025 cases, so the measuring did not cause them.

## What a lost byte costs (663 reads of 64 KiB, fitted)

The images store 2,352 bytes a sector, so such a read is 147 card blocks.
**Corrected on 29 December:** this section first divided by 128 and said 97 us a block.

| | Time of the read | Reader's processor time |
|---|---|---|
| 64 KiB without a loss | 51.7 ms: 352 us a block | 11.3 ms in interrupts: 77 us a block. About 1.1 ms in calls |
| Each lost byte | + 1.05 ms | + 0.44 ms in interrupts, 0.46 ms in calls |
| Each block at half speed | + 0.33 ms | |

In Maximum Pool's movies the losses are about 4 of the 16.5%. **The larger part is the ordinary 77 us a block.**

## What follows

- **Build the card stream in `ce-boot.kui`** (design A of [the study](../../wince-performance-study.md)). The table's first row applies: no idle time, short of processor.
- **Its goal is the processor time per block**, not only the losses. Its spec must first say where the 77 us go and what the stream leaves of them. [Written the same day](../../wince-card-stream-spec.md).
- **Reading on between requests is not needed for these movies.** It can still shorten loading: there the processor idles 50 to 85% with a read open, at 0.7 to 1.0 MiB/s.
- **Not proposed now:** changing the sound driver's routine. With the stream a loss costs about 14 us, and the driver differs between games.

Idle: Windows CE has no sleep here, it runs round its scheduler. Its share is taken from 34 addresses of that loop hit equally often, scaled by Bust-A-Move 4's session
(1.57). Real thread switches pass some of them, so a few percent are uncertain.
