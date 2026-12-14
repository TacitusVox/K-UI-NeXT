# SCI2 read-only driver and console comparison

This experiment asks whether K-UI can sustain **1,450 KiB/s of verified SD
payload** at the stock Dreamcast SCI clock. The comparison uses the existing
K-UI synchronous SCI reader from `2a1679b417c5`. The current standalone diagnostic
[8b9490144b94](https://github.com/TacitusVox/K-UI-NeXT/commit/8b9490144b9461d7d1ea2317b78c4421ed37f16a)
adds automatic TXT capture to the
[first diagnostic](https://github.com/TacitusVox/K-UI-NeXT/commit/51330186da1ca49207ab942d75e080274804aefd).
No console results have been recorded yet.

## Run the comparison

1. Extract the same ZIP to the root of each **empty spare FAT32 or exFAT
   card**. Keep your regular K-UI and games card aside. The benchmark uses
   the GUI filenames `KUI/boot.kui` and `KUI/runtime.kui`. If upgrading a
   previous SCI2 test card, replace just those two files. Keep the existing
   contiguous 1 MiB `KUI/SCI2/SAMPLE.BIN` and any previous reports.
2. With the Dreamcast off, insert one test card in the SCI adapter and
   disconnect other storage adapters. Cold boot with the existing K-UI boot
   CD. Look for **Auto TXT** and build `8b9490144b94`. No buttons are needed.
3. Wait for **Saved** and the filename before powering off. Repeat with
   the second card, always switching cards with power off.
4. Send both TXT files. The first reports are `KUI/SCI2/FAT32-0001.TXT`
   and `KUI/SCI2/EXFAT-0001.TXT`. The program picks the first free number
   from 0001 to 9999, skipping existing TXT and TMP files. Ignore TMP files.

If the test stops early, a report can still contain the completed readings
and the reason it stopped. If you see **No TXT**, type that message and any
**STOP** line. No photo is needed.

## How capture works

The benchmark records results in RAM between timed reads. SCI2 remains
read-only. After timing ends, the program reopens the card with K-UI's
existing SCI driver, checks the capacity and reconfirms the sample location
if known. It skips writing if the port is still active or quarantined.
FatFs writes a new temporary file on the selected FAT volume. The benchmark
closes it, reads it back and compares every byte before renaming it to TXT.

The report identifies the filesystem, cluster size, card capacity, build,
sample LBA and timer frequency. It records the reader order, microseconds
and KiB/s for each verified pass, plus fallback counts, maximum fill gap and
the verdict. Compare SCI2 against K-UI **on each card**. Both readers use
raw sectors during timing, and different cards can have different speeds.
These results cannot isolate filesystem overhead.

## What the numbers mean

Each pair reads the same file in the same order on both drivers. First
reader alternates. Both enable CMD59, transmit command CRC7 and validate
SD data CRC16. Time includes CMD18 setup, token waits, DMA, decoding, CRC,
delivery to the output buffer and CMD12. Card initialization, sample lookup,
UI, and checking all 262,144 output words against the generated sequence
are outside the timed interval. Timing uses the actual TMU2 reload period
to avoid the [old whole-second error](evidence/sci-async-pause-hunt-2026-10-02.md).
After each SCI2 pass, the program uses its read-only K-UI media adapter to
map the sample again and checks that the starting sector agrees.

- **1MiB** rows each measure one 1 MiB sequential request. The rate is
  1,024,000,000 divided by elapsed microseconds, rounded down.
- **32K** rows each measure 32 independent 32 KiB requests, visiting all
  chunks with a stride of 13 modulo 32. Each call must finish decoding its
  last burst. These rows expose the cost of shorter, scattered reads.
- **PASS** requires all four sequential SCI2 reads to finish in at most
  706,206 microseconds each and beat the corresponding reference times.
  All 12 passes must verify with zero timed SCI2 PIO sectors. The reference
  must report all 2,048 sectors through DMA per pass. An error stops the
  test. Correct data below target is still a useful measurement.

The reference is the raw K-UI runtime transport, independent of the game's
background or CD music reader. SWAT's [reported figure](evidence/sci-throughput-next-2026-10-02.md)
motivated the target. The exact test conditions were unavailable. The old
[overlapped experiment](evidence/sci-async-cmd18-stream-2026-10-02.md)
measured 1,202 KiB/s with the diagnostic CRC32 included and estimated
1,323 KiB/s with it removed. Its corrected timer run measured 1,191 KiB/s
including that work. These are different tests.

## Driver design

The new [K-UI SCI2 sources](../src/experimental/sci2/) are credited to the
TacitusVox project. The legacy reference implementation retains the original
KallistiOS and Ruslan Rostovtsev credits and licensing. Only the comparison
program links the reference. The SCI2 transport, SD commands and frame
decoder can be compiled independently of KOS and the existing reader.

- `sh4.c` borrows an idle DMAC channel 1 and PA7, with SCI in synchronous
  mode. It preserves the peripheral clock settings. BRR is 31 during
  initialization and 0 for transfers. The foreground caller must own the
  bus and keep competing DMA quiescent. A partial or unconfirmed DMA
  quarantines the transport and buffers until reset.
- `card.c` initializes SDSC, SDHC and SDXC cards, decodes capacity from the
  CSD and handles CMD17, CMD18 and CMD12. No SD write command is provided.
- `reader.c` captures framed bytes in alternating dedicated buffers. One
  buffer receives up to 128 sectors while the CPU checks the previous one.
  No active DMA buffer is read. The parser counts actual fill bytes and
  requires a valid token and CRC on each block. If an otherwise complete
  capture runs out of space for a long gap, the driver rereads that run
  with checked PIO and reports it. CRC errors and DMA failures cannot take
  this path. The last card sector uses exact-length PIO.
- `media.h` exposes 512-byte block reads to K-UI with no write or sync
  callback. The caller owns the lease and must discard all output on error.

The [earlier capture](evidence/sci-async-speed-cmd18-2026-10-02.md) found
one fill byte between sectors on the tested card. At that spacing the
nominal wire time is 330.24 microseconds per sector, leaving about 14.59
microseconds per sector for all other serial work at the target rate.
The new design amortizes the reset across a burst. Each 128-sector capture
clocks 66,336 bytes, including padding. The read deliberately stops inside
the following frame when necessary, so the last physical LBA is reserved.

The default workspace is 133,472 bytes. The tested 16-sector build uses
17,440 bytes. Neither has been installed into a game resident. A future
game experiment must budget the actual RAM, preserve the VMU and CDDA
deadlines, support yielding and cancellation, and compare the same game,
reader options, card and image. Retain the existing Toy Commander recovery
and scheduling until that comparison passes. No image conversion, compression,
or 2,048-byte sector policy changes are part of this experiment.

Hardware references include Renesas SH7750 Hardware Manual
R01UH0456EJ0702, sections 9, 14, 15 and 19, and the SD Association Physical
Layer Simplified Specification sections 5 and 7. The SH-4 register model is
a way to test sequencing. Only real hardware can establish the timing and
receiver behavior.

## Reproduction and evidence

Run from the project root with the pinned Dreamcast toolchain restored.
The default K-UI build and its production routing are unchanged.

```sh
make -f Makefile.sci2 test
source .deps/kos/environ.sh
make -f Makefile.sci2 package
```

The package takes its displayed ID from the checked-out commit. To reproduce
a diagnostic, check out its source revision before building. The packer
validates the runtime header, CRC, both aliases and the SCI handoff marker
with the K-UI bootstrap code.

### Automatic TXT build

| Check | Result for `8b9490144b94` |
| --- | --- |
| Toolchain | GCC 15.2.0, KOS fcfa7d869471 |
| Runtime payload | 154,964 bytes, CRC32 6BA84D80 |
| Runtime RAM including BSS | 1,357,468 bytes |
| ZIP SHA-256 | `3f0a6bd3f61e70973230de6ef0d1aac49507354397aff0b299fae191bd07924d` |
| Host tests | Passed SH-4 register model, SD commands, 16- and 128-block SPI/DMA models and FatFs report tests |
| Report tests | FAT32 and exFAT disk images, partition selection beside Linux, previous TXT and TMP preservation, write, sync and readback failures |
| Additional local checks | 14 simulated benchmark scenarios, existing SCI storage and boot volume tests passed |
| Console | Pending |

### First diagnostic

| Check | First diagnostic |
| --- | --- |
| Toolchain | GCC 15.2.0, KOS fcfa7d869471 |
| Runtime payload | 127,500 bytes, CRC32 B0BD7832 |
| Runtime RAM including BSS | 1,325,724 bytes |
| ZIP SHA-256 | `1b7ab14894307b0d45ba1a4bf4f18b3dc699c55039088daaafb6e803e9906bfb` |
| New host tests | Passed SH-4 register model, SD commands, 16- and 128-block captures with ASan and UBSan |
| Additional local checks | 66 FAT32/exFAT sample tests and synthetic score, ordering, rollover and error cases passed |
| Existing compatibility checks | 11 existing SD, SCI, native CDDA, WinCE and VMU programs passed. Toy wire tests and the Test 105 integration recipe passed on the host |
| Console | Pending |

The existing integration test was run with its recorded switches. The
default target without that recipe fails on an unused variable in the
existing test harness. No production code or existing tests were edited.

```sh
make -f Makefile.vmu-native-toy-suite toy-wire-host-tests
make -f Makefile.vmu-native-toy-suite \
  $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 toy-wire-integration-host-test
```
