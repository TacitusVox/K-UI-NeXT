<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The boot disc measuring program

Written 25 December 2026 (CST). Step 1 of the [boot disc study](boot-disc-study.md): "Measure, change nothing." The
owner approved it that morning ("Menus plus measuring"). **Run on the owner's console the same day**, see
[the result](#the-result-25-december-2026).

Tags: [console]; [code]; [count] a host run or a calculation; [record] an earlier document; [estimate].

## In short

- **What it is:** a special build of Card tools, one file, `KUI/tools.kui`. Started from the card, it runs by itself,
  times what the version 4 boot disc does at every start, saves its log twice and ends on one page. About a minute
  [estimate].
- **What it changes:** nothing but its own two report folders under `KUI/probes`.
- **It does not hold the new menus.** They are in the CD music line's ZIP of the same day
  ([record](cdda-fixes-delivery.md)), K-UI `e842d183f6c4`, which had merged them. A second K-UI from the same source
  would only have been another build name, so none was built. The two ZIPs have no file in common.
- **What it decides:** which rows of the study's list are worth a new disc, above all row 8 (a quicker jump, a tidier
  load) and row 6 (K-UI on the disc). It also shows for the first time whether a program started from the card can read
  the boot CD, which row 6 needs.

## The result, 25 December 2026

One run of `41dda8ed342f`, [the report as received](evidence/boot-disc-measure/console-2026-12-25/diagnostics.txt).
K-UI on the card was `9697e21d4a05` (4,039,868 bytes). Every load and every CD copy was read without an error.

| Measured [console] | Figure | What follows |
|---|---:|---|
| The way to `main` in a program's own start | 431 ms | 392 ms of it is the library: sound memory 278, a pause 10, video memory 103 |
| First picture, unpacked and drawn | 115 ms | unpacking alone 77 to 87 ms |
| Copy into place, 1 MiB: today, source cached, store queues | 135.2, 19.8, 7.0 ms | K-UI: 521, 76, 27 ms |
| Checksum, 1 MiB: K-UI's, the starter's | 41.4, 134.6 ms | K-UI 160 ms; the starter checks everything twice, 268 ms |
| Load of K-UI: today's pieces, whole pieces | 2,984 and 2,827 ms | whole pieces save 158 ms; the reading runs at 97 % of what the card's clock allows |
| Search for the card record after the load | 158 ms | nearly all of it can go |
| CD copies 1, 2, 3 of the boot program | 608, 623, 679 KiB/s, no errors | **a program started from the card can read the boot disc** (row 6 of the list) |
| Drive: ready from rest, stop, stop at rest | 160, 10, 6 to 10 ms | moving the drive stop is worth nothing |

**The hand-over to K-UI**, never timed before, comes to 903 ms: 521 for the copy and 382 because the library clears the
sound and video memory on the way out [code; count]. K-UI's own start then clears both again. In one cold start that
happens three times, 1,145 ms in all. From the starter's first read to K-UI's first instruction it is about 9.85 s, the
3 s wait included. [The calculation](evidence/boot-disc-measure/console-2026-12-25/figures.txt).

**"WRONG" on the copy line and "incomplete" at the top are a fault of the measuring program**, not of the console's
memory. The pinned KallistiOS has a cache clearing call that does nothing for 39,936 bytes or more in code built for
small size: it writes 0 to `F4000008 + 32i`, and with that association bit only an entry of tag 0 would obey (the
[same address fault](smash-cache-retirement.md) was found in our own code before). So 16 KiB of old zeros stayed in the
cache and went over the finished copy while it was being compared. A
[model of the cache](evidence/boot-disc-measure/console-2026-12-25/cache_model.c) gives exactly that, for the first of
the three copies and for no other, at every placement tried [count]. The comparison comes after the timed part; the old
lines cost the other two copies about 1 % at most [estimate], so the times stand.

- Our own source is right since `e7152d22`, and the link check now refuses that call in every boot program. No new ZIP:
  the question is answered.
- Version 4 on the burned disc and K-UI `e842d183f6c4` do not use it. They hold only the library's write-back loops,
  which use the same address rightly, and the disc reader clears line by line [code].

## What it times

| Line on the last page | What is timed | For |
|---|---|---|
| Start | this program's own start: up to `main`, the first picture, the stop of a drive at rest, the VMU picture | rows 7, 9 |
| Copy 1 MiB | KallistiOS's copy loop with both caches off, as every hand-over runs it; the same loop with the source cached; the store queues | row 8 |
| Check 1 MiB | K-UI's checksum; the starter's, which reads round the cache | rows 8, 9 |
| Unpack a picture | each of the three pictures | row 9 |
| Clear | 2 MiB of sound memory, 8 MiB of video memory, 1 MiB of RAM | rows 8, 9 |
| Load K-UI | the card's `KUI/runtime.kui`, read and checked: twice as today, twice in whole 128 KiB pieces | row 8 |
| CD copy 1 to 3 | each copy of the boot program on the disc, through the starter's own loader: 16 sectors a command, every piece checked | row 6 |
| Drive | from rest until the disc is ready, both tables of contents read; the stop of a turning disc; a second stop | rows 6, 8 |

The log holds more: both passes of each memory figure, the card's start, finding and mounting the volume, the search
for the card record, the first command of every CD copy, and the card driver's own counters for every load.

## How to read the numbers

- Copy and check are for 1 MiB. K-UI is 3.9 times as large; the boot program is just under 1 MiB.
- "main" counts from KallistiOS's own clock. The clearing of the program's memory comes before it: for this program
  about 2.7 times the figure for 1 MiB of RAM.
- The real hand-over and the starter run without interrupts, these measurements with them. That costs a few percent at
  most [estimate]; the lower of two passes is taken. The CD check and the pictures are single runs.
- K-UI's checksum is timed on a cold cache. Today's load finds half of each piece still cached, so its checksum costs
  perhaps 10 % less [estimate].
- A boot start does not begin with a disc at rest, so "ready after" is not part of it. The starter's own drive set-up
  is not timed.
- Two times cannot be seen from inside: from the power button to the program's first instruction, and from the jump to
  K-UI's first screen. One video of a normal cold start shows both.

## Safety

The card part ends with a saved report before the drive is touched. A drive that does not let go of a command halts the
card as well, and by then the first half is already on the card. B stops at any moment. The drive is used through its
adapter's own deadlines and is left stopped. All buffers are the program's own; nothing jumps anywhere.

## The build and its checks

`make -f config/sci2-bootstrap.mk boot-measure`, source `41dda8ed`. `KUI_MEASURE_PROGRAM` exists only in this variant.

- The `ro`, `rw` and `v4` programs and K-UI's own objects rebuild to the same bytes with and without the change, and
  the reader inputs are unchanged [count].
- The timed copy loop is KallistiOS's instruction for instruction. The starter built here has the hash of the one on
  the burned disc, and the program links that starter's own object [count].
- The link check of the older read-only variant (`ro`) fails, and failed before this work as well: it finds
  `_sci2_sh4_tx_finish`. That variant is not built for any delivery; left as it is.
- `tests/test_boot_measure.py` runs the whole job on the rebuilt version 4 disc, with the real drive adapter, card
  loader, file system and pictures: two card formats, sixteen faults, eight missing buffers, B at sixty moments
  [count]. Only the console's own chips are played by stand-ins, so caches, store queues, sound and video are unproven.
- 43 Python tests that read the changed files, and the drive, boot menu, starter and boot card tests, pass [count].
- [One independent read](evidence/boot-disc-measure/independent-read.md): seven points about what a number means, all
  answered; no crash and no danger to the card found.

## The package

`KUI-Boot-Disc-Measure-25DEC2026-1206-CST-41dda8ed342f.zip`, 1,830,221 bytes, SHA-256
`b88a7d55696a46f72fcfe59ebc76d5bec66fb24df1561309facaaaabe652728f`.

| File | Build | Bytes | SHA-256 |
|---|---|---:|---|
| `1-NEW/KUI/tools.kui` | `41dda8ed342f`, payload CRC-32 `37238266` | 1,053,644 | `b243c9d8…5017d` |
| `2-BACK/KUI/tools.kui` | `f846ecf18e03`, version 4's Card tools, unchanged | 1,043,160 | `2d028f7a…bc67e` |

A clean checkout of `41dda8ed` and the working checkout built the same file [count]. Main was at `5bd21d3b`, which this
branch contains.

[README](evidence/boot-disc-measure/package-README.txt),
[inventory](evidence/boot-disc-measure/package-INVENTORY.json),
[hashes](evidence/boot-disc-measure/package-SHA256SUMS.txt).

## Next

The figures are in [the list](boot-disc-study.md). The owner picked rows 4 to 12 on 25 December;
[the plan](boot-disc-plan.md) is written, and nothing for a new disc is built yet.
Card tools on the owner's card is still the measuring program. `2-BACK/KUI/tools.kui` brings the usual one back.
