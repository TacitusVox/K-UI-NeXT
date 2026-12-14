# SCI2 read-only driver and console comparison

The [adaptive gap test](https://github.com/TacitusVox/K-UI-NeXT/commit/410352f32096f6a22aa07e49e9976d9cce9279d5)
uses the 72-pass schedule from the
[memory benchmark](https://github.com/TacitusVox/K-UI-NeXT/commit/85a6c5b5798c965485e644c83177ed71511684d2).
It targets the seven-byte gaps seen on the FAT32 test card. The driver
selects the transfer size from the card's behavior, independently of the
filesystem. K-UI's synchronous reader from `2a1679b417c5` is the reference.

## Run the gap test

1. Use the **original spare FAT32 card**. Replace only `KUI/boot.kui` and
   `KUI/runtime.kui`. Keep the original contiguous 1 MiB
   `KUI/SCI2/SAMPLE.BIN` and earlier reports. For an empty spare card,
   extract the entire ZIP to its root. Keep the regular games card aside
   because the benchmark occupies both GUI filenames.
2. With power off, put the test card in the SCI adapter, disconnect other
   storage adapters and cold boot from the existing K-UI CD. Check for
   **Gap test** and build `410352f32096`. No buttons are needed.
3. Let all 72 passes run. Wait for **Saved** and the filename. Power off
   before removing the card. Send the one named report, normally
   `KUI/SCI2/FAT32-0002.TXT` if the first report is still there.
   The program skips existing TXT and TMP files. Ignore TMP files.

If the test stops early, the report can still contain the completed readings
and the reason it stopped. If you see **No TXT**, type that message and any
**STOP** line. No photo is needed.

## How the gap test works

The first run on this card verified the data but reread 12,288 sectors
through programmed I/O. A 128-block slot clocks 66,336 bytes. With seven
fill bytes between adjacent sectors, 128 frames need 66,808 bytes after
the first token. The last sector cannot fit.

SCI2 starts each card session with the original transfer sizes. On seeing
four to seven fill bytes, it allows seven for later frames. Both DMA slots
keep their original sizes. To stay within the slot and one reserved sector
even if the gaps disappear, the **EndCap** limits are 64, 29, 14, 13 and
6 blocks for configured caps 128, 30, 15, 14 and 6. The card is initialized
for each pass. All adaptation takes place during the timed reads.

If only the last frame is incomplete, the driver can reuse the completed
slot to reread the final two blocks once by DMA. Both CRCs must pass.
**DMA_retry** counts these transfers within **Bursts**. The pipeline can
already have started the next capture before the first gap is detected.
Two early DMA retries can therefore be normal. For the seven-byte case,
look for zero **Recovery_PIO** blocks, verified data and an improvement over
the prior 395.6 KiB/s sequential result. **Planned_PIO** is separate.

## What fits

The [CD music layout](cdda-small-lease.md#what-the-lease-holds-today)
uses a 284 KiB reservation. Its 180 KiB data arena includes 62 read-ahead
sectors, stream state and a shared 32 KiB ring. The [background DMA
segment limit](../src/loader/toy_wire_stream.h) is 8,192 wire bytes. The
ring is already in use. These measurements explore potential replacements
within that space.

| Cap in SD blocks | One DMA slot | Reader with two slots | Within 8,192 bytes per DMA |
| ---: | ---: | ---: | :--- |
| 128 | 66,336 B | 133,472 B | No, full control |
| 30 | 15,584 B | 31,968 B | No, ring size comparison only |
| 15 | 7,808 B | 16,416 B | Yes |
| 14 | 7,296 B | 15,392 B | Yes |
| 6 | 3,168 B | 7,136 B | Yes |

Each pass binds two adjacent, aligned slots at the selected stride in one
reusable pool. The footprint includes 800 bytes of reader state. Card and
port sizes are reported separately. The standalone program also needs code,
stack, instrumentation, the largest pool and a separate 1 MiB destination
for checking every read. These measurements cannot establish in-game fit.

## Reading the memory report

Each of 12 phases runs six profiles. Cap 0 is K-UI. The order reverses each
phase. The first and last two phases repeat the sequential and scattered
controls in opposite orders. **Hold** divides each profile's pooled sequential
throughput by the full 128-block SCI2 throughput measured in this run.

- **Req 2048** reads 1 MiB sequentially. **Req 64** scatters 32 calls of
  32 KiB each, visiting chunks with a stride of 13 modulo 32.
- **Req 2, 4, 5, 6, 8, 15, 16** each use 128 independent reads in the same
  permuted 8 KiB slots. Five and six blocks cover a 2,352-byte sector at
  different alignments. A one-block remainder is read through programmed
  I/O and counted under **Tail**. **Recovery** counts only PIO re-reads
  caused by incomplete framing in a completed DMA capture.
- **Req 0** alternates 6 KiB of game data with 1 KiB of audio from a separate
  part of the sample for 128 cycles. The main row measures the full cycle.
  **Over** counts cycles longer than 1,024 bytes at 176,400 bytes/s, about
  5.805 ms. The **Mix** line gives game throughput, effective audio bytes/s
  and latency for just the audio requests. A buffered player can absorb some
  long cycles. This synthetic test does not play audio or run a scheduler.

All other latency rows measure individual call completion intervals in
microseconds. **P95** uses nearest rank. **Over** counts intervals longer
than 3 ms, the [soft CDDA work window](../include/kui/toy_cdda_card.h).
An [audio visit](../include/kui/toy_cdda_mail.h) can deliver up to 1 KiB
and several visits can occur in one window. A long synchronous call cannot
by itself predict an asynchronous deadline miss.

The timer includes command setup, token waits, DMA, decoding, CRC16, output,
stop and loop instrumentation. Card setup, screen drawing, sample mapping,
timestamp conversion, sorting and final word checks occur outside timing.
Every requested word is checked against its absolute offset. Unrequested
gaps between short reads are excluded. The reference must receive exactly
the scheduled number of blocks by DMA. SCI2 remaps the sample after each
pass. **All 72 passes verified** describes data integrity only.

## How capture works

The benchmark records results in RAM between timed reads. SCI2 remains
read-only. After timing ends, the program reopens the card with K-UI's
existing SCI driver, checks the capacity and reconfirms the sample location
if known. It skips writing if the port is still active or quarantined.
FatFs writes a new temporary file on the selected FAT volume. The benchmark
closes it, reads it back and compares every byte before renaming it to TXT.

The TXT includes filesystem, cluster size, capacity, build, sample LBA
and timer frequency. Compare profiles on one card. The timed work uses
raw sectors, so results do not isolate filesystem overhead.

## Console memory test on the exFAT card

Build `85a6c5b5798c` verified all 72 passes. Recovery PIO was zero. Rates
below use the measured microseconds, pooling both sequential and both
scattered passes. Game throughput is just the data share in the mixed test.

| Cap | Sequential KiB/s | Scattered KiB/s | Mixed game KiB/s | Mixed audio B/s |
| ---: | ---: | ---: | ---: | ---: |
| K-UI | 1,183.6 | 1,160.8 | 814.3 | 138,981 |
| 128 | 1,452.8 | 1,320.7 | 923.1 | 157,543 |
| 30 | 1,367.2 | 1,325.5 | 923.1 | 157,550 |
| 15 | 1,259.5 | 1,225.4 | 922.8 | 157,488 |
| 14 | 1,238.5 | 1,218.6 | 923.2 | 157,560 |
| 6 | 1,010.4 | 999.6 | 808.8 | 138,031 |

Cap 15 retained 86.7% of the sequential control while fitting the DMA
segment limit. Its mixed audio reads took at most 2.336 ms. All 128 full
cycles exceeded 5.805 ms and averaged 6.502 ms. The 6 KiB to 1 KiB schedule
therefore delivered 10.7% less audio than sustained CDDA needs. Even cap
128 fell short. The existing asynchronous game reader uses a different
schedule. Playback and in-game memory fit remain unmeasured here.

## Earlier 12-pass comparison

The [automatic capture build](https://github.com/TacitusVox/K-UI-NeXT/commit/8b9490144b9461d7d1ea2317b78c4421ed37f16a)
added TXT output to the [first diagnostic](https://github.com/TacitusVox/K-UI-NeXT/commit/51330186da1ca49207ab942d75e080274804aefd).
On the exFAT card all 12 console passes verified, with zero timed SCI2
PIO blocks. Sequential throughput was 1,455.9 versus 1,175.8 KiB/s and
scattered throughput was 1,320.0 versus 1,154.6 KiB/s, computed from total
bytes and total elapsed time. The separate FAT32 card also verified but
its longer gaps triggered recovery on all 12,288 SCI2 blocks.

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
  requires a valid token and CRC on each block. An incomplete frame in a
  completed capture can trigger the final two-block DMA retry or checked
  PIO recovery. A CRC, token or DMA failure stops the read. The last card
  sector uses exact-length PIO.
- `media.h` exposes 512-byte block reads to K-UI with no write or sync
  callback. The caller owns the lease and must discard all output on error.

The [earlier capture](evidence/sci-async-speed-cmd18-2026-10-02.md) found
one fill byte between sectors on the tested card. At that spacing the
nominal wire time is 330.24 microseconds per sector, leaving about 14.59
microseconds per sector for all other serial work at the target rate.
The new design amortizes the reset across a burst. Each 128-sector capture
clocks 66,336 bytes, including padding. The read deliberately stops inside
the following frame when necessary, so the last physical LBA is reserved.

SCI2 has not been installed into a game resident. A future game experiment must budget the actual RAM, preserve the VMU and CDDA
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

### Adaptive gap build

| Check | Result for `410352f32096` |
| --- | --- |
| Runtime payload | 155,864 bytes, CRC32 F19F12E8 |
| Runtime RAM including BSS | 1,382,172 bytes |
| ZIP SHA-256 | `b5bdd0609368af7d093b721bd3d8c576227d5b222e73081dcb4704696a7eab8f` |
| Host checks | Seven slot sizes, four to seven fill bytes, one-byte transfer sizes, gap disappearance at the card boundary and retry faults passed |
| Local simulation | 14 timing and capture scenarios passed, including early-stop reports |
| Console | Pending |

### Memory and latency build

| Check | Result for `85a6c5b5798c` |
| --- | --- |
| Toolchain | GCC 15.2.0, KOS fcfa7d869471 |
| Runtime payload | 155,752 bytes, CRC32 5FF072C4 |
| Runtime RAM including BSS | 1,382,076 bytes |
| ZIP SHA-256 | `5034977956cb185358232c22f147d96c9de5e5cd2e5752cb5620ca8472c55537` |
| Host tests | SH-4 registers, SD commands, SPI/DMA at seven slot sizes, request schedules, timing statistics and FatFs report tests passed |
| Local simulation | 14 scenarios passed including all 72 timing rows, summary math, timer rollover, sparse data corruption, mixed-read CRC failure and port quarantine |
| Console | All 72 exFAT passes verified. The mixed schedule fell short of continuous CDDA |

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
| Console | Both cards verified. The exFAT card cleared the throughput target |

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
