# SCI2 SD driver and console benchmarks

**K-UI SCI2 by Michael Goers (TacitusVox)**

The [Poll alignment benchmark](https://github.com/TacitusVox/K-UI-NeXT/commit/e88b70ad6929c26eac187c1107b3c893ebd0c057)
tests whether moving DMA setup into card busy time or changing request
boundaries can improve on Poll. The previous exFAT comparison measured
**1,356.8 KiB/s** for Poll. Every run measures it again on the same sectors
as five challengers, with the stock clock, CRC checks and pre-erase hints
off. This diagnostic performs real writes. The production ripper,
bootloader, game readers, VMU and CDDA paths are unchanged.

## Run the write test

1. Use a **spare exFAT test card with no irreplaceable data**. Allow 4 MiB
   free, including space for one contiguous 2.13 MiB file. Replace only
   `KUI/boot.kui` and `KUI/runtime.kui`. Keep `KUI/SCI2/SAMPLE.BIN` and
   prior reports. On an empty spare card, extract the entire ZIP to its root.
2. With power off, fit the card in the SCI adapter, disconnect other storage
   adapters and cold boot from the existing K-UI CD. Check for **Poll alignment**
   and build `e88b70ad6929`. No buttons are needed.
3. Keep power on through the initial check and 16 timed passes. Wait for
   **Saved** or **No TXT**, then power off before removing the card.
   Send the new report, normally `KUI/SCI2/EXFAT-0007.TXT` if the previous
   six reports are present. For **No TXT**, record the **STOP** message
   and the pass shown. No second card run is required.

The reference driver checks the entire 1 MiB sample and creates a new
numbered `TXnnnn.BIN` with exclusive creation. It allocates and fills
4,354 sectors, remounts, verifies every byte and checks the file's extent.
The write window excludes 256 prefix sectors and two suffix sectors.
Each session rechecks the card capacity and the two adjacent guard sectors
before and after writing. Only the reference driver manages files.

An initial one-block CMD24 and two-block CMD25 exercise both commands.
After each pass a fresh reference session remounts and verifies the full
file, including untouched bytes and guards. The last successful check
removes the temporary file. A failed run can leave it behind. A write,
sync, guard, verification or port failure prevents further test passes
and blocks saving a report on uncertain storage. Existing files are never
selected as scratch space.

## Reading Poll alignment

Each pass writes a new 2 MiB pattern to the same 4,096 blocks. One block
is 512 bytes. Poll uses a dedicated ready loop after the card responds to
each frame. In the two staged modes, the first busy byte allows the host
to preload the next frame's address and count while DMA remains disabled.
The writer still needs acceptance, readiness and a valid descriptor before
it can start the next transmission.

| Mode | Request sequence in blocks | What to compare |
| --- | --- | --- |
| Poll | 27 × 147, then 127 | The ripper's usual 32 raw disc sectors fit into 147 blocks |
| Stage | Same as Poll | Stage vs Poll measures DMA staging with the current chunk size |
| Split | 128, 128, then 15 × 256 | Compare with Shift for alignment and Wide for one extra command |
| Shift | 128, then 15 × 256, then 128 | Move each full request by 64 KiB and keep the same size distribution |
| Wide | 16 × 256 | Test 128 KiB requests with the ordinary Poll driver |
| WideS | Same as Wide | WideS vs Wide measures DMA staging at 128 KiB |

The report records full-request starting LBAs modulo 256. A zero means
the full requests begin on absolute 128 KiB boundaries. The starting LBA
depends on allocation. These addresses give no direct measurement of
the card's internal flash geometry. A gain confined to larger requests
would require the ripper to group output differently.

1. **Passes 1–12** run the table forward and backward. The pooled rate
   divides 4 MiB by the sum of two elapsed times per mode.
2. **Passes 13–14** repeat Poll and the challenger with the lowest sum.
   Exact ties favor the first challenger in the table. The rematch runs
   even if Poll won both rounds.
3. **Passes 15–16** time ready waits for those two modes. These
   instrumented passes stay out of all scores.

A 2 MiB pass must finish in at most 1,462,857 microseconds to exceed
1,400 KiB/s. The screen reports whether each finalist cleared that mark
in both rounds and the rematch. A second check compares the challenger
with Poll in each of those three pairs. Both use unrounded times.

**Requests_us** lists the pass number followed by each request time in
issue order. Their sum plus **Sync_us** equals **Time_us**. Compare full
requests of equal length before interpreting latency. **Staged** counts
verified preloads. The last block of each request has no successor, and
immediately ready blocks use ordinary setup. A zero count means there
were no successful preloads to measure.

The profiles report total ready time, the longest wait, and the count
and total duration of waits of at least 1 ms. All include host polling
overhead. Expect one ready check per block and three per request, excluding
the final sync. This gives 4,180 checks for Poll and Stage, 4,147 for
Split and Shift, and 4,144 for Wide and WideS.

## Hold 1400 results

The [Hold 1400 build](https://github.com/TacitusVox/K-UI-NeXT/commit/428afaf5f25842237f999027d321d9058fb8e1cb)
verified all 12 passes on exFAT with 128 KiB clusters in `EXFAT-0006.TXT`.
All modes used ripper-sized requests. The fastest challenger was Poll.

| Mode | Forward µs | Reverse µs | Pooled KiB/s | Rematch µs |
| --- | ---: | ---: | ---: | ---: |
| Hold | 1,526,856 | 1,519,921 | 1,344.4 | 1,515,078 |
| Poll | 1,502,459 | 1,516,332 | 1,356.8 | 1,506,738 |
| Reply | 1,520,600 | 1,507,400 | 1,352.7 | — |
| Poll plus Reply | 1,518,494 | 1,511,124 | 1,352.0 | — |

Poll beat Hold in all three pairs. Its pooled lead of 0.93% was smaller
than the change in Hold between captures. Neither finalist reached 1,400.
The separate profiles recorded 115,891 µs of ready waits for Hold and
113,462 µs for Poll. The next test keeps Poll and omits early replies.

## Previous write tuning results

The [write tuning build](https://github.com/TacitusVox/K-UI-NeXT/commit/406c7ba5c096359600f62f8c63e6f9714ddfe464)
verified all 12 passes on exFAT with 128 KiB clusters in `EXFAT-0005.TXT`.
All requests completed within 100 ms. The old **Both** mode used ACMD23
with Hold. The **Hold 1400** build used that label for Poll plus Reply.

| Previous mode | Forward µs | Reverse µs | Pooled KiB/s |
| --- | ---: | ---: | ---: |
| Pipe | 1,530,396 | 1,522,505 | 1,341.7 |
| Frame | 1,504,854 | 1,508,425 | 1,359.3 |
| Hold | 1,496,033 | 1,500,092 | 1,367.1 |
| Pipe with hints | 1,520,732 | 1,520,378 | 1,346.9 |
| Hold with hints | 1,501,678 | 1,499,411 | 1,364.8 |

Hold led Pipe by 1.9% on pooled throughput. The card accepted all hints,
but they gave no consistent gain over Hold. The probes recorded 108,483 µs
in ready waits for Pipe and 109,852 µs for Hold with hints. Hold alone
was uninstrumented in that build. Reaching 1,400 KiB/s from the two Hold
times requires saving about 8.6 µs per 512-byte sector.

## First write results

The [first write benchmark](https://github.com/TacitusVox/K-UI-NeXT/commit/baca00a058a76017bf801bf762800babfe975700)
verified all 12 passes on exFAT with 128 KiB clusters. These rates in
KiB/s use the elapsed microseconds in `EXFAT-0004.TXT` before rounding.

| Request | Existing K-UI | SCI2 serial preparation | SCI2 Pipe | Pipe gain over K-UI |
| --- | ---: | ---: | ---: | ---: |
| 128 blocks (64 KiB) | 1,271.4 | 1,052.0 | 1,297.8 | 2.1% |
| 147 blocks (ripper chunk) | 1,281.1 | 1,070.6 | 1,340.1 | 4.6% |

Pipe took 1,529,616 and 1,526,856 microseconds for the two ripper-sized
passes. Serial prepared each block before starting DMA. The result
supports overlapping preparation with transmission.

The write benchmarks time raw writes inside a preallocated file. Allocation,
remount, verification and reporting are outside timing. Actual ripping
includes FatFs request splitting, optical DMA, hashing and checkpoints.
The [historical 1,201 KiB/s result](evidence/sci-inline-crc-result-2026-10-01.md)
timed filesystem calls on a different volume geometry.

## Earlier stream benchmark

The [stream test](https://github.com/TacitusVox/K-UI-NeXT/commit/6ade1e321188bd34992f572382b872e30f51ec1e)
measures how much throughput the exFAT test card retains with two 7,808-byte
DMA slots. It compares the cost of reopening each multi-block command with
keeping it open across transfers, then tries three ways to batch audio reads.
The reference is K-UI's synchronous reader from `2a1679b417c5`. The benchmark
uses the stock clock and leaves the background and CDDA game readers alone.

## Run the stream test

1. On the **spare exFAT test card**, replace only `KUI/boot.kui` and
   `KUI/runtime.kui`. Keep the contiguous 1 MiB `KUI/SCI2/SAMPLE.BIN` and
   previous reports. For an empty spare card, extract the ZIP to its root.
   Keep the regular games card aside because this test replaces the GUI.
2. With power off, put the card in the SCI adapter, disconnect other storage
   adapters and cold boot from the existing K-UI CD. Check for **Stream test**
   and build `6ade1e321188`. Everything runs automatically.
3. Wait for **Saved** after 20 passes and an optional confirmation. Power
   off before removing the card. Send the one named TXT, normally
   `KUI/SCI2/EXFAT-0003.TXT` with both earlier reports present. The test
   skips existing TXT and TMP names. Ignore TMP files.

A stopped test can still save its completed readings and the reason it
stopped. If the screen says **No TXT**, record that message and the **STOP**
line. No photo or FAT32 run is needed.

## Reading the stream report

Each row starts with a fresh card initialization. Ten profiles run in order,
then in reverse. The benchmark times raw sectors after mapping the sample.
Card initialization, sample checks, display and report writes are outside
the timer. Learning the card's spacing, stopping the command, decoding and
checking each block's CRC16 are inside it. After timing, the benchmark
compares every requested word to the expected data at that exact offset.

| Profile | Work per call or cycle | Question |
| --- | --- | --- |
| KUI-1 | 6 KiB game + 1 KiB audio | How does the reference handle the original schedule? |
| Burst-1, Burst-2, Burst-4 | 6+1, 12+2, 24+4 KiB | What does batching save with a new command per burst? |
| Burst-S, Open-S | One 1 MiB read | How much does a continuous command save on a long read? |
| Burst-R, Open-R | 32 scattered reads of 32 KiB | How much survives shorter requests? |
| Open-2, Open-4 | 12+2, 24+4 KiB | Does a continuous command improve batched mixed reads? |

All mixes transfer the same 768 KiB of game data and 128 KiB of audio.
Both reads in the 6+1 KiB schedule fit individually in a single burst,
so an Open-1 profile would repeat Burst-1. **Over** counts mixed cycles
longer than the playback duration of one batch. For S and R it counts
calls over 3 ms. The Mix line also reports audio-only latency.

**Need** is the largest number of bytes consumed from an initially full
8,192-byte audio FIFO before a refill. The calculation preserves the
order of completion times, carries deficits forward, and discards surplus
when full. It rounds up once. A single late refill can fit, while a run
of late refills can empty the FIFO even at a good average rate.

A mixed SCI2 profile qualifies only if both rounds sustain at least 176,400
audio bytes/s, fit the modeled FIFO and avoid recovery PIO. An Open profile
must also use exact transfers without a spacing restart or disabled stream.
The lowest **slower** time wins, with ties going to the earlier profile in
the table of trials. A fresh pass reports **met target** or **missed target**.
If no profile qualifies the run ends at 20 passes. Data verification checks
correctness separately from that target. No settings are persisted.

The modeled FIFO, reader, two DMA slots, card and port fit within 32 KiB
by a compile-time check. The benchmark has separate output and diagnostic
memory. It does not play audio, enforce the game's work windows, contend
with VMU activity or prove that the live reader fits a game's memory budget.

## Continuous multi-block reads

The optional `sci2_read_stream` path trains on up to eight CRC-checked
blocks of the first eligible request. It accepts uniform gaps of one to
seven fill bytes. Small requests, blocks at the card boundary, unsupported
transports and irregular spacing use the existing bounded reads. The
choice depends on the observed card, independently of FAT32 or exFAT.

For each continuation, DMA stops one byte short of the final CRC. The SH-4
receive register supplies the last byte after DMA ownership and status
checks. The overrun uses the first idle byte. The driver verifies the next
token before rearming and decodes the previous slot while DMA fills the
other one. On a detected spacing change it stops CMD18 and rereads from
the affected transfer or next unverified sector using bounded reads.
The stream stays disabled until the next card initialization. CRC, invalid
token and transfer faults stop the request. An uncertain DMA state prevents
another driver from taking the port to write a report.

**Cmd** counts timed SCI2 CMD17 and CMD18 commands. **Arms** counts exact
DMA transfers and **Restart** counts spacing fallbacks. **Spacing** is the
learned gap in bytes, 0 before training and 255 when disabled. **EndCap**
is the final bounded burst limit. **Tail** and **Recovery** count planned
and recovery PIO blocks separately. **DMA_retry** counts the bounded
two-block repairs described below.

## Earlier adaptive gap test

The [gap test](https://github.com/TacitusVox/K-UI-NeXT/commit/410352f32096f6a22aa07e49e9976d9cce9279d5)
repeated the 72-pass [memory benchmark](https://github.com/TacitusVox/K-UI-NeXT/commit/85a6c5b5798c965485e644c83177ed71511684d2)
on the FAT32 card. All 72 passes verified with zero recovery PIO. At cap
128 the two sequential reads took 697,853 and 697,809 microseconds, giving
1,467.4 KiB/s pooled. This is a different physical card from the exFAT test.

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
the verified result improved on the prior 395.6 KiB/s sequential rate. **Planned_PIO** is separate.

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

Both benchmarks keep their reports in RAM while timing. The stream test
uses SCI2 only for reads. For TXT output the program reopens the card with K-UI's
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

Michael Goers (TacitusVox) leads development and hardware testing of the
[SCI2 driver](../src/experimental/sci2/) and its standalone benchmark.
The legacy reference implementation retains the original KallistiOS and
Ruslan Rostovtsev credits and licensing. Only the comparison program links
the reference. The SCI2 transport, SD commands and frame decoder can be
compiled independently of KOS and the existing reader.

- `sh4.c` borrows an idle DMAC channel 1 and PA7, with SCI in synchronous
  mode. It preserves the peripheral clock settings. BRR is 31 during
  initialization and 0 for transfers. The foreground caller must own the
  bus and keep competing DMA quiescent. A partial or unconfirmed DMA
  quarantines the transport and buffers until reset.
- `card.c` initializes SDSC, SDHC and SDXC cards, decodes capacity from the
  CSD and handles CMD17, CMD18 and CMD12. The optional writer adds CMD24
  and CMD25, per-block CRC16 and acceptance checks, bounded busy waits,
  stop handling and both bytes of CMD13 status. A failed transfer never
  resumes in the middle of the sector. `sci2_sync` waits for readiness and
  checks status. Pre-erase hints default to off. The earlier tuning test enabled
  them only for disposable data, with the exact next CMD25 count. An
  interrupted hinted write may change even the unsent part of that range.
- The SH-4 TX path checks DMA completion and the shift register before
  restoring duplex mode. Each aligned slot holds up to 515 wire bytes in
  544 bytes of dedicated cache lines. Only the next slot can be flushed
  during DMA. Setup reuse validates the disabled channel against the
  previous end address or the staged source and count before each rearm.
  It restores the saved channel at deselect. Two slots plus state use
  1,184 bytes on SH-4. The
  diagnostic has a separate 2 MiB source buffer.
- `reader.c` captures framed bytes in alternating dedicated buffers. One
  buffer receives up to 128 sectors while the CPU checks the previous one.
  No active DMA buffer is read. The parser counts actual fill bytes and
  requires a valid token and CRC on each block. An incomplete frame in a
  completed capture can trigger the final two-block DMA retry or checked
  PIO recovery. A CRC, token or DMA failure stops the read. The last card
  sector uses exact-length PIO.
- `media.h` retains the read-only adapter. A separate opt-in adapter takes
  a writer and provides write and sync callbacks. Discard read output on
  failure. Failed writes can leave a partial prefix on the medium.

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
make -f Makefile.sci2 package        # stream test
make -f Makefile.sci2 write-package  # separate write test
```

The package takes its displayed ID from the checked-out commit. To reproduce
a diagnostic, check out its source revision before building. The packer
validates the runtime header, CRC, both aliases and the SCI handoff marker
with the K-UI bootstrap code.

### Poll alignment build

| Check | Result for `e88b70ad6929` |
| --- | --- |
| Runtime payload | 173,420 bytes, CRC32 DEAAB3A9, identical GUI aliases |
| Runtime RAM including BSS | 2,378,524 bytes |
| ZIP SHA-256 | `2c228e6313c3beb733b3e929830310d9b8e7e1e7ce2b789de969457720eb3afd` |
| Host checks | Disabled DMA staging, descriptor ownership loss, timeouts, all six score rows, 27 benchmark fault cases, long waits, threshold edges, FAT32 and exFAT file handling passed |
| Simulated exFAT | All five challenger selections passed. Each run verified 65,539 written blocks including the initial check, guard reads, scratch cleanup and a new TXT while preserving six prior reports, sample and existing scratch file |
| Console | Hardware timing pending |

### Hold 1400 build

| Check | Result for `428afaf5f258` |
| --- | --- |
| Runtime payload | 173,352 bytes, CRC32 215FA737, identical GUI aliases |
| Runtime RAM including BSS | 2,378,428 bytes |
| ZIP SHA-256 | `3544e058474ce51b4fded86ce95892e3a156d02ba68b62e652667bdab0283441` |
| Host checks | Frame replies, busy polls, DMA handoff, faults, strict target edges, ties, rematch scoring and FAT32 and exFAT file handling passed |
| Simulated exFAT | All three challenger selections passed. Verified 49,155 blocks per run including the smoke test, a new TXT, cleanup and preservation of the sample, five prior reports and a preexisting scratch file |
| Console | All 12 passes verified. Poll led with 1,356.8 KiB/s and won the rematch |

### Write tuning build

| Check | Result for `406c7ba5c096` |
| --- | --- |
| Runtime payload | 164,836 bytes, CRC32 18398E1D, identical GUI aliases |
| Runtime RAM including BSS | 2,369,884 bytes |
| ZIP SHA-256 | `ebc7955271f0f31e7f0b2a789085749eba27c991588c7ddbe3a71fe59bc67bfa` |
| Host checks | Full-frame byte order, DMA ownership, early flush, clock wrap, command fallback, paired scoring, FAT32 and exFAT file handling passed |
| Register model | Four DMA register writes per subsequent frame with reuse, ten without. First-frame setup and final restoration are separate |
| Simulated exFAT | All 12 passes and the initial writes verified with hints accepted and declined. Both runs saved a new TXT and preserved the sample, four reports and an existing scratch file |
| Console | All 12 passes verified on exFAT. Hold led at 1,367.1 KiB/s |

### First write build

| Check | Result for `baca00a058a7` |
| --- | --- |
| Runtime payload | 164,424 bytes, CRC32 64FDECCF, identical GUI aliases |
| Runtime RAM including BSS | 2,369,372 bytes |
| ZIP SHA-256 | `c637879cf7455db6fca02ab0bf8a768c5ea2e692184c15534f108361146bbdd6` |
| Host checks | SH-4 register model, PIO and DMA protocol, single and multi-block writes, error handling, 17 injected benchmark failures, FAT32 and exFAT file reservation, cleanup and TXT checks passed |
| Local simulation | All 12 passes and initial commands verified on a simulated exFAT card with 128 KiB clusters. Three old reports and an existing scratch file survived. Hardware and timing were modeled |
| Console | All 12 passes verified on exFAT. Pipe delivered 1,340.1 KiB/s for ripper-sized requests |

### Stream build

| Check | Result for `6ade1e321188` |
| --- | --- |
| Runtime payload | 164,344 bytes, CRC32 8047C1EB, identical boot and runtime files |
| Runtime RAM including BSS | 1,273,532 bytes |
| ZIP SHA-256 | `e898b31c05df4b0fb999b904fff806642c8c78698d87efa76a7dd939d565b00e` |
| Host tests | SH-4 tail handling, SD commands, SPI/DMA at seven slot sizes, spacing changes, transfer faults, scheduling, FIFO limits and both FatFs formats passed |
| Local simulation | 38 scenarios passed with 445 checked timing rows, including qualification boundaries, confirmation misses and save failures |
| Console | All 21 read passes verified on exFAT. Open-S pooled 1,494.9 KiB/s. Open-4 confirmation delivered 1,160 KiB/s game data and 198,034 audio bytes/s in the synthetic workload |

### Adaptive gap build

| Check | Result for `410352f32096` |
| --- | --- |
| Runtime payload | 155,864 bytes, CRC32 F19F12E8 |
| Runtime RAM including BSS | 1,382,172 bytes |
| ZIP SHA-256 | `b5bdd0609368af7d093b721bd3d8c576227d5b222e73081dcb4704696a7eab8f` |
| Host checks | Seven slot sizes, four to seven fill bytes, one-byte transfer sizes, gap disappearance at the card boundary and retry faults passed |
| Local simulation | 14 timing and capture scenarios passed, including early-stop reports |
| Console | All 72 FAT32 passes verified with zero recovery PIO. Cap 128 reached 1,467.4 KiB/s sequentially |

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
