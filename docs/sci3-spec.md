<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: SCI3, a small read-only SD driver for the SD game readers

Written 19 and 20 December 2026 (CST). **Not built. Not run on a console.** For a build at high effort.
The owner's answers of 20 December are in sections 2.2, 12.1, 17.2 and 20.
The evidence is in [`evidence/sci3-spec/`](evidence/sci3-spec/README.md): a reference sketch of the whole
driver, a host model that runs the sketch and today's driver through the same scenarios, 48 deliberate
faults, and the byte and stack counts of all six readers with the sketch linked in.
It follows the SCI3 design study of 19 December (a project document, not in this repository) and the SCI2
cleanup that Main carries at `fa29279`.

Tags: [code] this repository's source at `fa29279`; [record] a delivery or console record under `docs/`;
[console] run on a console; [host] host-checked: run on the host model in the evidence folder; [count] counted
from the compiler's or the linker's output; [estimate] arithmetic on counts and stated rates; [inference];
[design] a choice made here; [owner] the owner's words. Nothing of SCI3 has run on a console. A [console] tag
below always belongs to today's driver.

## In short

- **The owner's request** [owner, 19 Dec]: "Write the full spec for SCI3!" Then: "I don't want to save usage
  on this SCI3 driver. EVERYTHING hinges on this driver". The idea it comes from [owner]: "If we could
  somehow make it smaller than SCI and still functional, it's possible we could have better compatibility
  with games?"
- **What SCI3 is** [design]. One source file, `src/experimental/sci3/sci3.c`, headed "K-UI SCI3 by
  Michael Goers". It only reads. It is written for the six SD game readers and for nothing else. In a
  Background reader it takes the place of `sci_stream.c` and `sci_sd_bus.c`. In a Standard reader it takes
  the place of `sd_reader.c`, `retail_sd.c` and `sci_sd_bus.c`. It keeps today's function names and both
  state structures byte for byte, so the scheduler, the save lease, the launch stage and the read-ahead
  helper are not changed.
- **The rule it is designed by** [design]. The smallest driver that is no worse than today's. Where today's
  driver has a sequence that runs on the console, SCI3 repeats it step for step: the claim, the release, the
  stream's reception and hand-back, the Standard reader's capture. Every difference is in section 10
  (12 rows), each with its reason and the check that covers it. Hardening that would only act in faults the
  console has never shown is not in the base. It is listed in section 11.4 with its measured cost.
- **Measured on the reference sketch** [count; host]:
  - Each reader gets 800 to 1,356 bytes smaller. Background New goes from 15,076 to 13,748 bytes of code.
    Today the six readers have 0 to 96 bytes free. With the sketch they have 896 to 1,376.
  - No reader's own stack path gets deeper. Background New's worst path goes from 224 to 192 bytes.
  - Three functions that the save worker calls are deeper on the worker's stack: the claim by 24 to 32
    bytes, the release by 8 in the Background readers and the Standard reader's lent block read by 20.
    The record shows 2,160 bytes spare on that stack for the Standard reader (section 14.1).
  - On the host model, SCI3 and today's driver give identical transcripts in all eight comparisons: 35 to
    40 scenarios each, up to 4,069 lines. SCI3 also passes 5 to 8 checks of its own in each of ten builds.
  - 48 of 48 deliberate faults planted in the sketch are caught by a check.
- **What it does not do** [design]. The base does not shorten any wait, so by itself it does not change
  input lag. It frees the bytes in which sliced waits fit (276 to 324 bytes, section 11.1). That is a later
  step with its own console round.
- **What stays on the old driver** [design]: Windows CE, CD music, ZSO and LZO, Smash, the physical-disc
  modules, K-UI, every launch stage's card initialisation and the save worker's own card code.
- **The 15 December rule stands** [owner]. SCI3 sits behind `KUI_SCI3`, off in every recipe. With it off,
  every reader must rebuild to its delivered bytes. A delivered reader turns it on only by the owner's
  decision after that reader's console stage (section 17).
- **Commits** [design]: one source commit that adds the driver and its host tests and changes no reader,
  then one commit that adds the switch for the first reader family. The options come later, one commit
  each.
- **Console stages** [design]: the stand-alone New reader first (Dead or Alive 2, with the reader's own
  counters on its return screen and one control launch on today's driver), then the Standard readers
  (Skies of Arcadia, Virtual VMU On and Off), then the combined Background module, then Plain Background.
  One launch per game and module.
- **Effort** [AGENTS.md, 14 December table]: the build, high. The independent read, high.

## 1. Baseline, scope and rules

### 1.1 The base

Main at `fa29279` [code]. Every line number below is in that tree. The scratch build that gave the byte and
stack counts is Main at `187cea6`. Between the two, nothing under `src/loader/` and no reader recipe changed
(`git diff --stat 187cea6 fa29279`: `docs/gui-lines.json`, SCI2 sources and SCI2 tests) [code], so the six
readers it built are the readers of `fa29279`.

### 1.2 The six readers [code; count]

| Reader | Recipe | ELF | Driver files today | SCI3 profile |
|---|---|---|---|---|
| Background New, with the virtual VMU | `Makefile.vmu-native-background-compact` | `build/native-background-compact/resident-sci.elf` | `sci_stream.c`, `sci_sd_bus.c` | stream, lends its port |
| Background Legacy, with the virtual VMU | the same recipe | `build/native-background-compact/resident-legacy.elf` | the same | stream, lends its port |
| Background New, no virtual VMU (the stand-alone New reader) | `Makefile.native-standalone-general` | `build/native-standalone-general/resident-sci.elf` | the same | stream |
| Plain Background | `Makefile.dc` | `build/retail/resident-scia.elf` | the same | stream |
| Standard, Virtual VMU On | `Makefile.vmu-native-vmu-lite-paced` | `build/native-vmu-lite-paced-sci/resident-sci.elf` | `sd_reader.c`, `retail_sd.c`, `sci_sd_bus.c` | block, paced capture, lends its port |
| Standard, Virtual VMU Off | `Makefile.dc` | `build/retail/resident-sci.elf` | the same | block, unpaced capture |

The first two are one delivered module. The table's "driver files" are the objects that each reader's link
command names today and that the sketch replaced (`evidence/sci3-spec/outputs/sizes.txt` comes from those
link commands).

### 1.3 Not in scope: these stay on the old driver, byte for byte [design]

- The Windows CE readers. They are built from the same source lists (`Makefile.dc` L940 uses
  `RETAIL_SCI_SRC`) [code]. The 15 December rule gives Windows CE its own path: its own spec, a switch, the
  24 recipes compared, console runs.
- The CD music readers, the ZSO and LZO residents and stages (`Makefile.dc` L1015, L1066), Smash, the
  physical-disc modules, the IDE and SCIF readers.
- K-UI itself, which has SCI2.
- Every launch stage. The stage initialises the card with `sd_reader.c` and `sci_sd_bus.c` and hands the
  reader a prepared card (`retail_storage_impl.h` L82-88) [code]. SCI3 never initialises a card.
- The save worker. It is a separate program with its own copy of `sd_reader.c` and `vmu_backing.c`
  (`Makefile.vmu-toy` L86) [code]. In a reader that carries the virtual VMU it clocks its bytes through the
  table SCI3 lends it (section 8.4). It is not rebuilt.

### 1.4 Rules this spec works under

- **Which SD driver each thread uses** [AGENTS.md, 15 December]: "CD music and the other game readers stay
  on the old SCI driver." The owner has not lifted it [owner: "I'm not ready to lift that rule without
  testing and scrutiny"]. This spec treats SCI3 the way that rule treats SCI2: behind its own switch, off in
  every game reader recipe, and "if `config/distribution.json`'s reader-inputs hash moves", "show that
  every accepted reader rebuilds to its delivered bytes before going on". Turning the switch on in a
  delivered recipe is the owner's decision, one reader family at a time (section 20, question 1).
- **Console measurement checkpoint** [AGENTS.md]: the delivered native candidate `f8807cb16561` is not
  changed. The first source commit adds files that no reader links. The second changes recipes whose output
  with the switch off is proved unchanged. A console test of SCI3 is its own test package, never a
  replacement of that candidate.
- **One behaviour change per source commit; documents and evidence in separate commits; each claim tagged
  host-checked or console-run** [AGENTS.md].
- **Few controls, one launch per game** [AGENTS.md, 13 and 15 December].
- **Every SD block keeps its CRC check** [AGENTS.md]. SCI3 checks the card's CRC16 on every block in both
  profiles (sections 7.8 and 8.3).
- **Do only what the step names** [AGENTS.md]. What this spec leaves unmeasured is in section 18.

## 2. Why

### 2.1 What the old driver costs today [count]

Free bytes are the bytes between the end of a reader's data and the bottom of its hook stack
(`__retail_hook_stack_bottom - __retail_resident_bss_end`).

| Reader | Code and constants today | Free today |
|---|---|---|
| Background New | 15,076 | 32 |
| Background Legacy | 15,124 | 0 |
| Background New, no virtual VMU | 12,272 | 32 |
| Plain Background | 12,272 | 32 |
| Standard, Virtual VMU On | 12,104 | 96 |
| Standard, Virtual VMU Off | 11,144 | 12 |

The readers are full. A fix that needs a hundred bytes has nowhere to go.

Three things in the old driver are paid for and not used by a game reader [code]:

- **The slow rate.** The claim sets 390,625 Hz and waits (`sci_sd_bus.c` L199-202). The first byte then
  switches to 12.5 MHz and waits again (`prepare`, L318-328). No game reader clocks a byte at the slow
  rate: the stage has already initialised the card, and the save lease refuses a slow card
  (`vmu_sd_lease.inc` L61).
- **The repair of a lost byte.** After an overrun inside a block, today's engine resumes the block
  (`sci_stream.c` L957-970) and rebuilds the lost byte from the CRC (L1183-1192). Then it refuses the block
  anyway and reads it again (L1194-1200), which has been the rule since
  [`sci-damaged-block-reread.md`](sci-damaged-block-reread.md) [record]. The resumed bytes are wasted work
  and the code that does it is the largest single part of the engine.
- **Two layers.** The stream calls the bus through a table copy for every byte (`sci_stream.c` L165-166),
  and the bus waits for two flags with two loops per byte (`sci_sd_bus.c` L335-340).

### 2.2 What the owner wants from it [owner]

- **Room, for compatibility.** Section 14 gives the bytes per reader. What to spend them on is not decided
  here.
- **Less input lag.** The lag comes from waits that run with interrupts masked. The base keeps those waits
  as they are (section 9.3 gives their ceilings). It frees the room for sliced waits, which is the change
  that shortens them (section 11.1).
- **Code of the project's own.** `sci_sd_bus.c`, `sd_reader.c` and `retail_sd.c` are BSD-3-Clause
  adaptations of KallistiOS files and name their authors in their headers. `sci_stream.c` is the project's
  own (GPL-3.0-only), and so is SCI2. With SCI3 on, a reader's resident no longer contains code compiled
  from those three files. The stage and the save worker still do (section 1.3). The owner has settled how
  the new file credits its sources (section 20, question 2).
- **Speed** [owner, 20 Dec: "is this supposed to be faster than the original SCI driver?"]. Not in the
  base. On the console today's stream reads at about 1,323 KiB/s, 88% of what the wire allows
  ([`evidence/sci-async-cmd18-stream-2026-10-02.md`](evidence/sci-async-cmd18-stream-2026-10-02.md) L188,
  L195) [record]. SCI3 keeps that receive sequence, so the same speed is expected [inference]. It saves
  the wasted bytes after a lost byte (difference 6). Stage 1 times a load on both drivers (section 17.2).
- **SCI4** [owner, 20 Dec]: "SCI 3 will be the leanest we can make it. Hopefully SCI4 will be lean +
  speedy". SCI3 stays the leanest base. A step for speed (shorter gaps between blocks, mostly in the
  scheduler) is SCI4: SCI3 plus that step, with a spec and a console round of its own after stage 1.
  **Amended 20 December (afternoon).** For the Standard reader SCI4 is specified in
  [`sci4-spec.md`](sci4-spec.md). There the time is in the block itself, not in the scheduler, and the
  step is in the capture. Section 17 of that spec lists what it found about SCI3, this spec and the
  stage-1 record.

## 3. Hardware facts SCI3 relies on

Each fact is one that today's driver already relies on, with the place that shows it. SCI3 adds no hardware
fact of its own.

| Fact | Where today's driver shows it |
|---|---|
| The SH-4's SCI in clocked synchronous mode is the card's SPI port: SMR 0x80, BRR 0 gives 12.5 MHz, bits go least significant first. One byte takes 0.64 µs. | `sci_sd_bus.c` L199-200, L322 [code]; every read [console] |
| PA7 is the card's chip select: PCTRA bits 15:14 = 01 make it an output, PDTRA bit 7 is its level. | `sci_sd_bus.c` L187, L197-198 [code] |
| With SCR 0x30 (transmitter and receiver on), writing TDR and clearing TDRE clocks one byte out and one in. | `sci_sd_bus.c` L326, L335-340 [code] |
| A status flag may be written to 0 only after it was read as 1. | `sci_sd_bus.c` L337, L340 [code] |
| With SCR 0x50 (receiver and its interrupt on, transmitter off) the receiver clocks the card by itself. DMA channel 1 (CHCR 0x4911, source RDR at 0x1fe00014) takes each byte. After the 513th the receiver holds the 514th in RDR and stops on the next byte's overrun, which raises the SCI's error interrupt. | `sci_stream.c` L580-630 [code]; [`evidence/sci-async-cmd18-stream-2026-10-02.md`](evidence/sci-async-cmd18-stream-2026-10-02.md) [console] |
| While the transmitter is off, SPTR 0x83 holds the card's data-in line high. It must read back with `(SPTR & 0x8a) == 0x82`. | `sci_stream.c` L584-586 [code] |
| An overrun halts reception. Stopping and restarting the module's clock (MSTP0, STBCR bit 0) clears it and puts SCR 0, SMR 0, BRR 0xff, SCMR 0 and SSR 0x84. SPTR's control bits are not changed by it. | `sci_stream.c` L544-562, checked after every block [code; console] |
| Every block of a stream ends with that overrun and that reset. Stopping and restarting the module is the normal path, not a rare one. | `sci_stream.c` L565-571 [code] |
| The claim reads the port's settings before it wakes a module it finds stopped. Which state a launch finds is not recorded. SCI3 keeps today's order, so the question does not arise. | `sci_sd_bus.c` L171-187, then the wake at L189-195 [code]; [`evidence/sci-game-loading-review-2026-10-01.md`](evidence/sci-game-loading-review-2026-10-01.md) L50 [record] |
| With SCR 0x70 and channel 1 armed, the processor clocks 512 bytes by clearing TDRE and the channel stores each one. | `sci_sd_bus.c` L519-673 [code]; every Standard read [console] |
| Channel 1 is free when `(CHCR & 7) == 0` and `(DMAOR & 7) == 1`. | `sci_stream.c` L283 [code] |
| Every entry into the driver runs with interrupts masked. The GD hook entry sets SR's mask bits (`retail_resident.S` L200-204 with the constant at L553). The save lease refuses to run unless they are set (`vmu_sd_lease.inc` L41). The reader's own interrupt entry runs masked. | [code] |

The delivered code states a rule of its own: an SCI register of a stopped module is not to be used
(`sci_sd_bus.c` L151-152, L245-248) [code]. The host model holds the sketch to that rule and stops the run
if the sketch breaks it (section 15.1). It allows the two places where the sketch does exactly what today's
driver does: the claim's look at the settings before the wake, and the release that follows a reset from
which the module did not come back (section 9.2).

## 4. State and interfaces

SCI3 adds no state of its own and changes no structure. It includes `sci_stream.h` and `sci_sd_bus.h` as
they are.

### 4.1 The port state [code; design]

`struct kui_sci_sd_port` (`sci_sd_bus.h` L39-44), unchanged. A Background reader keeps it between its
interrupt vectors (`kui_retail_async_region.shared.port`). A Standard reader keeps it private to the driver
file, as today.

| Field | SCI3's use |
|---|---|
| `scr`, `smr`, `brr`, `ptr` (the saved SCMR), `standby`, `mode`, `data` | The settings found at the claim, put back at the release. As today. |
| `acquired` | The port is held. As today. |
| `fault` | Latched by any failed byte, capture, hand-back, claim check or release check. Cleared only by the next claim. While it is set nothing is clocked. |
| `work` | The byte-work clock of the lent table: 8 for each byte the save worker clocks. The driver's own bytes do not advance it. Only the lent `ticks` reads it. |
| `slow` | Always false. SCI3 has no slow rate. |

Other programs touch this state [code]: the scheduler (`retail_async.c` L409, L1276, L1302, L1350), the
launch stage's cold bind (`native_session_cold_bind.inc` L51), the read-ahead helper
(`native_readahead_aux.c` L307-308, L401-404), and the stand-alone reader's foreground teardown, which sets
`fault` itself (`native_standalone_foreground.inc` L24). All of them read `acquired` and `fault` with the
meaning above.

### 4.2 The stream state [code; design]

`struct kui_sci_stream_state` (`sci_stream.h` L141-207), unchanged, in
`kui_retail_async_region.shared.stream`.

| Field | SCI3's use |
|---|---|
| `card` | The prepared card. Only `high_capacity` is read. |
| `area[2]` | The two receive areas of 544 bytes, 32-byte aligned. |
| `state` | 0 closed, 1 paused (deselected mid-stream, the next block is `position`), 2 receiving by the channel, 3 lost (the card's state is unknown: the next fetch stops it first). 4 was the old mid-block resume and is never set. 5, 6 and 7 exist only with `KUI_SCI3_SLICE`. |
| `position` | The block the stream delivers next. |
| `fill` | The area the last reception went into. |
| `ready[2]`, `ready_lba[2]` | A block has arrived in that area and has not been taken. |
| `arrived` | 1 + the block last received, while no other reception has started since. 0: none. |
| `kept`, `kept_lba` | 1 + the area that holds the last block taken, and its number. |
| `rdr[2]` | The byte the receiver held when the reception ended: the CRC's second byte, in wire order. |
| `saved[4]` | Channel 1's four registers while the stream borrows it. |
| `sptr` | SPTR as found when the stream was opened. |
| `stats` | The counters of section 7.9. |
| `lost[2]`, `wire[2]`, `held[2]`, `hold[2]`, `unrepaired` | Left zero by the base. Section 11 says which option uses which. |

Other programs touch this state [code]:

- The cold bind admits a retained session only with `state` 0 or 1, and rewrites `card` and `area[]` when it
  moves the region (`native_session_cold_bind.inc` L50-57, L63-65).
- The read-ahead helper reads `state` and `position` (`native_readahead_aux.c` L419, L854), sets `state`
  to 3 when nothing is in flight (L356, L791), and tests for 4 (L367, L802). SCI3 never sets 4, so that
  branch is never taken.
- The scheduler tests `state` for zero (`retail_async.c` L427, L1276, L1302, L1350, L1450, L1474, L1652).
- The stand-alone reader's binder goes on only with `state` 0 or 1 (`native_standalone_reader.inc` L60),
  and so does a route check in the stage (`vmu_native_sdk_sci_route_stage.inc` L151). A gate plants 2
  and 3 there and expects the binder to refuse (`tools/check_native_standalone_reader.py` L278-279).
- A retained-session check compares `card` and `area[]` with the region's own
  (`retail_resident.c` L1537-1539).
- The worker's reports read the counters through the structure (`vmu_native_passive.c` L1359, L1390,
  L1604), and a test build of the worker asserts the offsets of `state` and of four counters
  (L1683-1688). The stream report's check reads the eleven counters as 44 contiguous bytes
  (`tools/check_native_stream_report.py` L67-68).

The numbering of `state` and the layout of the whole structure therefore stay as delivered. These uses
were found by search, and some are compiled only in test builds. The CD music, toy-suite and Windows CE
sources have more, and they keep the old driver.

### 4.3 The functions SCI3 provides [design; count]

SCI3 defines the delivered names, so no caller changes. The sketch linked into all six readers shows that
they call nothing else from the files SCI3 replaces [count].

| Profile | Functions |
|---|---|
| Both | `kui_sci_sd_acquire`, `kui_sci_sd_release`, `kui_sci_sd_healthy`, `kui_sci_sd_bus`; `kui_sci_sd_faulted` in a reader that lends its port |
| Stream | `kui_sci_stream_open`, `_fetch`, `_poll`, `_wait`, `_take`, `_discard`, `_busy`, `_ready`, `_stats`, `_stop` |
| Block | `kui_retail_sd_read_run`, `kui_loader_sd_stream_stop` |

Result codes are the delivered ones: `enum kui_sci_stream_result` (`sci_stream.h` L77-85) and
`enum kui_loader_sd_result`.

A profile is chosen by the flags the reader already gives its driver file [design]:

- `KUI_RETAIL_ASYNC` defined: the stream profile. Otherwise the block profile.
- `KUI_VMU_NATIVE_PERSISTENT_PROBE=1`: the reader lends its port (section 8.4) and the release checks
  itself.
- `KUI_NATIVE_VMU_SCI_RX_PACED=1`: the block capture is the paced one (section 8.1).

SCI3 must be compiled with the flags the reader gives `sci_sd_bus.c` today. Within each reader every
driver file gets the same flags [count, from the readers' compile commands].

## 5. The port

Register names: SMR `0xffe00000`, BRR `0xffe00004`, SCR `0xffe00008`, TDR `0xffe0000c`, SSR `0xffe00010`,
RDR `0xffe00014`, SCMR `0xffe00018`, SPTR `0xffe0001c`; STBCR `0xffc00004`; PCTRA `0xff80002c`, PDTRA
`0xff800030`; channel 1's SAR `0xffa00010`, DAR `0xffa00014`, TCR `0xffa00018`, CHCR `0xffa0001c`; DMAOR
`0xffa00040`. Flags in SSR: TDRE 0x80, RDRF 0x40, ORER 0x20, the three error flags 0x38, TEND 0x04.
"Settle n" is a counted loop of n turns.

### 5.1 The chip select

`select(selected)`: nothing unless the port is held. Read PDTRA and write it back with bit 7 clear
(selected) or set (deselected).

### 5.2 The fast setting: `configure(pins)` [design, from `sci_stream.c` L572-577]

1. SCR = 0. SCMR = 0. SMR = 0x80. BRR = 0.
2. Settle 64: more than one bit time at 12.5 MHz.
3. Stream profile, and only when `pins` is not negative: SPTR = `pins`.
4. SCR = 0x30.
5. Read SSR once.
6. Success when SCR reads 0x30, SMR reads 0x80, BRR reads 0 and `(SSR & 0xfc) == 0x84`: transmitter empty
   and ended, nothing received, no error.

That read of SSR is the witness of TDRE for the first byte sent afterwards. The claim calls
`configure(-1)`, which leaves SPTR alone. The stream's hand-back calls `configure(sptr)`.

### 5.3 One byte each way: `raw(out)` [design]

The only place a programmed byte is clocked. Bytes are in wire order: callers turn the bit order.

1. If the port is not held or the fault is latched: return 0xff and touch nothing.
2. TDR = `out`. SSR = 0x7c, which clears TDRE and clocks the byte.
3. Read SSR up to 16,384 times. If an error flag is set, fail. If TDRE, RDRF and TEND are all set, read
   RDR, write SSR = 0xbc to clear RDRF, and return the byte.
4. On an error flag or at the ceiling: latch the fault, SCR = 0, return 0xff.

On entry the port is idle and TDRE has been read as set: by `configure`, by the byte before, or by the
TEND read that ends a capture. A byte takes 0.64 µs, so the ceiling is never reached while a byte is moving
[estimate].

### 5.4 Emptying the receiver: `drain`

Read SSR. If RDRF is set, read RDR and keep the byte. Write SSR with RDRF and the error flags cleared and
every other bit as read. Return the status read.

### 5.5 The module reset: `reset_module()` [design, from `sci_stream.c` L544-562]

Stream profile only. It is the delivered sequence.

1. Refuse unless MSTP0 is clear, SCR reads 0, SSR shows no RDRF and no error, `(SPTR & 0x8a) == 0x82` and
   the card is deselected.
2. Set MSTP0. Read STBCR up to 8 times until it shows. Settle 64.
3. Clear MSTP0. Read STBCR up to 8 times until it shows. If either change did not show, fail.
4. Settle 64.
5. Success when SCR reads 0, SMR 0, BRR 0xff, SCMR 0, `(SSR & 0xfc) == 0x84` and `(SPTR & 0x8a) == 0x82`.
   Otherwise SCR = 0 and fail.

### 5.6 The claim: `kui_sci_sd_acquire()` [design, from `sci_sd_bus.c` L162-210]

Steps 1 to 6 are the delivered claim in the delivered order.

1. If the port is already held: `NOT_READY`. Nothing is read or written.
2. Read SCR, then SSR. If `SCR & 0xf4` or SSR shows RDRF or an error: `UNSUPPORTED`. Nothing has been
   written.
3. Save SCR, SMR, BRR, SCMR, MSTP0, PA7's mode bits and PA7's level.
4. If MSTP0 was set: clear it, and read STBCR once.
5. SCR = 0.
6. Deselect (PDTRA bit 7 set), then make PA7 an output (PCTRA bits 15:14 = 01).
7. `fault` = false, `acquired` = true.
8. `configure(-1)`. On success: `OK`. On failure: latch the fault, release the port (section 5.7), and
   return `TIMEOUT`.

Today's claim ends differently: it sets 390,625 Hz, waits, and returns `OK` unchecked (L199-209). Step 8 is
difference 1 of section 10.

The two refusals come before every write, as the save lease requires (`vmu_sd_lease.inc` L76-79) [code].
`TIMEOUT` is new from this function. Every caller already treats a result other than `OK`, `NOT_READY` and
`UNSUPPORTED` as a hard failure: the lease marks the card not ready and reports a fault (L78-81), and the
scheduler's `open_bus` fails the read (`retail_async.c` L417-419) [code].

### 5.7 The release: `kui_sci_sd_release()` [design, from `sci_sd_bus.c` L212-260]

The delivered release, in its order.

1. Nothing unless the port is held.
2. SCR = 0.
3. Deselect.
4. `drain`.
5. SMR, BRR and SCMR = the saved values.
6. PA7's mode bits, then PA7's level = the saved values.
7. SCR = the saved value.
8. In a reader that lends its port: read back SMR, BRR, SCMR, SCR, PA7's mode and level. Any mismatch
   latches the fault.
9. MSTP0 = the saved value.
10. In a reader that lends its port: read STBCR. A mismatch latches the fault.
11. `acquired` = false. `fault` stays as it is: the lease reads it after the release.

SPTR is never written by the claim or the release, as today. Today's release first waits for TEND unless
the fault is latched (L225) and clears the flags only when one was set (L229-231). In SCI3 the port is
already at TEND whenever a byte or a capture has returned, and the clearing write is unconditional
(differences 3 and 4).

`kui_sci_sd_healthy()` is `acquired && !fault`. `kui_sci_sd_faulted()` is `fault`.

## 6. Card bytes

`command(index, argument)` sends one command and returns R1 in wire order, or 0xff when none came.

1. Six bytes through `raw`, each with its bits turned: the index byte (CMD12 0x4c, CMD18 0x52), the four
   argument bytes most significant first, and `(crc7 << 1) | 1`. The CRC7 (polynomial 0x09) is computed
   while the bytes go out.
2. After CMD12, one stuff byte of 0xff.
3. Up to 20 bytes of 0xff until one arrives whose wire bit 0 (the response's top bit) is clear. That byte
   is R1.

The argument of CMD18 is the block number on a high-capacity card and the block number times 512 on a
standard one. In wire order the data token 0xfe reads 0x7f and R1's "illegal command" bit 0x04 reads 0x20.

In the block profile each byte is charged to the run's byte budget, and the wait for R1 also ends when
that budget is spent. The card's `last_command` and `last_response` are kept as `sd_reader.c` keeps them,
because the Standard reader's failure page shows them.

## 7. The stream (Background readers)

The wire sequence is the delivered one, proven on the console
([`evidence/sci-async-cmd18-stream-2026-10-02.md`](evidence/sci-async-cmd18-stream-2026-10-02.md)): one
CMD18 stream, each block received as 513 bytes by channel 1 with the 514th left in RDR, a module reset
after each block, the card left deselected mid-stream between requests. The stream never changes SR.
The line numbers in this section's headings are in `sci_stream.c`.

### 7.1 `kui_sci_stream_open(card, area0, area1, unknown)` [from `sci_stream.c` L285-324]

1. Store `card` and the two areas. `state` = 3 (lost) when `unknown`, else 0 (closed). Discard (7.8).
2. `sptr` = SPTR as it reads now.
3. Deselect and clock one idle byte, so the card sees whole bytes from the start.
4. `RESET` unless the port is healthy, `sptr & 0x0a` is zero, SCR reads 0x30 and BRR reads 0. Else `OK`.

### 7.2 `kui_sci_stream_fetch(lba, token_limit, polled)` [from L733-853]

1. `state` 2: `BUSY`.
2. If `state` is 1 and `position == lba`, the stream continues: select, then wait for the token (7.3). On
   failure `state` = 3 and the result is returned.
3. Otherwise the stream restarts. If `state` is not 0, stop the card (7.4); a result other than `OK` is
   returned. Then start at `lba` (7.5); a result other than `OK` is returned.
4. `position` = `lba`. Receive (7.6). If that is not `OK`, `state` = 3.

### 7.3 The token wait

Clock 0xff for at most `token_limit` bytes until a byte other than 0xff arrives. The scheduler passes
65,536 (`retail_async.c` L108). The token (wire 0x7f): `OK`. Any other byte, or the ceiling: count a token
error; `TOKEN` if the port is healthy, else `RESET`. A latched fault ends the wait at once.

### 7.4 Stopping the card [from L487-516]

1. Select. Send CMD12. If R1 has any bit set other than "illegal command": the result will be `COMMAND`.
2. Clock 0xff for at most 200,001 bytes until 0xff arrives (the card's busy time). At the ceiling: the
   result will be `COMMAND`.
3. Deselect. Clock one idle byte.
4. `state` = 0 when the result is `OK`, else 3. Return the result if the port is healthy, else `RESET`.

### 7.5 Starting at a block [from L517-543]

1. Select. Clock 0xff for at most 50,000 bytes until 0xff arrives. At the ceiling: `COMMAND`, with `state`
   and the chip select left as they are, as today.
2. `state` = 3: from here CMD18 may be running. Count a start.
3. Send CMD18. `RESET` if the port is no longer healthy. `COMMAND` if R1 is not zero.
4. Wait for the token (7.3).

### 7.6 Receiving a block [from L583-732]

The area: the one that does not hold the last reception (`fill ^ 1`). If that area holds the kept block
(`kept` = the area + 1), one of two things happens. When `arrived` is not 0, a received block still awaits
taking in the other area, so the kept block gives way: `kept` = 0. When `arrived` is 0, the other area is
used and the kept block stays.
Then `fill` = the area, `arrived` = 0, `ready[area]` = 0, and settle 64 for the token byte's last edge.

**By programmed bytes**, when `polled` is set or channel 1 is not free: 513 bytes through `raw` into the
area, one more byte as the tail, deselect. `RESET` if the port is not healthy. Count a programmed block and
go to "arrived" below. The card's gap byte is left for the next token wait.

**By channel 1** otherwise:

1. Purge the area's cache lines (`ocbp` on each of the 17 lines).
2. SPTR = 0x83. `RESET` unless `(SPTR & 0x8a) == 0x82`.
3. Save channel 1's SAR, DAR, TCR and CHCR in `saved[]`.
4. SCR = 0.
5. CHCR = 0. SAR = `0x1fe00014`. DAR = the area's physical address. TCR = 513. CHCR = `0x4911`.
6. SCR = 0x50. The receiver clocks the card from here.
7. `state` = 2. Return `OK`: the block is in flight.

**Arrived**: `rdr[area]` = the tail byte, `ready[area]` = 1, `ready_lba[area]` = `position`, then
`position` + 1, `arrived` = the new `position`, `state` = 1.

Either way the area holds the block's bytes in wire order. The bit order is turned when the block is taken.

### 7.7 The end of a reception: `kui_sci_stream_poll`, `finish`, `kui_sci_stream_wait` [from L856-1036]

`poll(interrupt)`: `OK` unless `state` is 2. Still receiving, so `PENDING`, when CHCR shows the channel
enabled and not ended, SSR shows no overrun and `(DMAOR & 7) == 1`. Otherwise finish. The `interrupt`
argument is not used: it only chose when today's engine resumed a damaged block.

`finish`:

1. `state` = 3.
2. If the channel has ended (CHCR bit 1), read SSR up to 512 times until the overrun shows.
3. SCR = 0.
4. Fence: one uncached read of the area, so that a transfer the channel had begun has landed.
5. The channel is still ours when SAR reads `0x1fe00014` and DAR is within the area's 513 bytes. If so:
   clear CHCR's enable and interrupt bits, read CHCR, fence again, read CHCR and TCR, and require DAR to
   equal the area's address + 513 - TCR. If that holds too: CHCR = 0 and put back the four saved
   registers. A channel that is not ours is left alone.
6. `drain`: the status, and the tail byte if the receiver held one.
7. Deselect.
8. Hand the port back: it must be healthy and the card deselected; after an overrun `reset_module()` must
   succeed; then `configure(sptr)` must succeed. If any of these fails: latch the fault and return
   `RESET` (difference 5).
9. If the channel was not ours: count a foreign event and return `BUSY`.
10. A whole block is one where TCR reads 0, the channel shows ended and the receiver held a byte. Anything
    else: count an overrun and return `OVERRUN`.
11. Count a block and go to "arrived" (7.6).

A whole block always ends with the overrun, so step 8 resets the module after every block, as today.

`wait()`: call `poll` up to 200,000 times while it returns `PENDING`. After that, finish: a receiver that
stalled ends as an overrun.

The scheduler learns that a block has ended from the SCI's error interrupt, which the overrun raises, or by
polling, exactly as today. SCI3 changes neither.

### 7.8 `kui_sci_stream_take(lba, &result)` and the others [from L1051-1227]

`take`: for the area whose `ready` is set with `ready_lba == lba`: clear `ready`; turn the bit order of the
512 data bytes in place, a word at a time, and compute their CRC16; compare with the two CRC bytes (byte
512 of the area and `rdr[area]`, bits turned). A mismatch: count a CRC error, `CRC`, no block. A match:
`kept` = area + 1, `kept_lba` = `lba`, `OK`, the area's address.
If no area is ready but `kept_lba == lba`: count a kept use, `OK`, the kept area. Otherwise `PENDING`.

`discard`: clear both `ready` flags, `kept` and `arrived`.
`busy`: `state == 2`. `ready(lba)`: `arrived == lba + 1`. `stats`: the counters' address.

`stop`: if `state` is 2, wait (7.7). `BUSY` and `RESET` are returned as they are. Otherwise discard, and
if `state` is not 0 stop the card (7.4).

### 7.9 Counters

The delivered `struct kui_sci_stream_stats`, shown by the stream report (`retail_resident.c` L791-793;
[`native-stream-control-README.md`](native-stream-control-README.md) L74-76):

| Row | Fields | In SCI3 |
|---|---|---|
| `SD DMA PIO CMD KEEP` | `blocks`, `polled`, `starts`, `kept` | As today. |
| `SD OVR CRC TOK FOR` | `overruns`, `crc_errors`, `token_errors`, `foreign` | As today, except for a lost byte (below). |
| `SD FIX AHEAD DEFER` | `repaired`, `ahead`, `deferred` | Always 0 in the base. |

A lost data byte is counted differently [code]. Today it counts as FIX (`sci_stream.c` L961), then as a DMA
block when the resumed reception ends (L1000), then as a CRC error when the block is refused (L1200). In
SCI3 it counts once, as OVR. So on the same reads SCI3's OVR is about today's OVR + FIX, and its DMA and CRC
are about today's less FIX.

## 8. The block reader (Standard readers)

A Standard reader reads inside the game's own GD call, one run of blocks at a time, with interrupts masked
by the hook entry. SCI3's block profile restates what `sd_reader.c`, `retail_sd.c` and the block part of
`sci_sd_bus.c` do for these two readers.

### 8.1 The capture: 512 bytes by channel 1 [from `sci_sd_bus.c` L519-673]

**Which buffers.** A buffer is captured into directly when it starts on a 32-byte boundary, its address is
in main RAM through P1 or P2 (top byte 0x8c or 0xac), and its 512 bytes end inside the console's 16 MiB.
Any other buffer gets programmed bytes. Nine buffer placements are compared with today's driver [host].

**The capture** returns 1 (the block is in the buffer), 0 (failed, the fault is latched) or -1 (channel 1
is in use and nothing was touched: programmed bytes instead).

1. Mask interrupts: SR's mask bits are set to 15 and the old SR is kept (`sci_sd_bus.c` L372-382).
2. If channel 1 is not free (section 3): put SR back and return -1.
3. Save the channel's four registers. Purge the buffer's 16 cache lines.
4. CHCR = 0. SAR = `0x1fe00014`. DAR = the buffer's physical address. TCR = 512. CHCR = `0x4911`.
5. SCR = 0x70.
6. Feed 512 bytes, in the form the reader has today (below).
7. Wait for the channel's end flag (CHCR bit 1), at most 10,000 polls. An error flag or `(DMAOR & 7) != 1`
   fails. Then require `(DMAOR & 7) == 1`, TCR = 0 and TEND (at most 10,000 reads; an error flag fails).
8. If all of that held: settle 32, because TEND can rise during the last bit.
9. SCR = 0. CHCR = 0, read CHCR, CHCR = 0. Put back the four saved registers.
10. If it all held: SCR = 0x30. Otherwise latch the fault.
11. Put SR back.

**The paced feed** (`KUI_NATIVE_VMU_SCI_RX_PACED=1`: Standard, Virtual VMU On) [from `sci_sd_bus.c`
L423-444]. TDR = 0xff once. Then for each byte: SSR = 0x7c, which clocks exactly one byte; wait until TCR
shows that the channel has stored it; then wait for TDRE. The wait for the store fails on an error flag,
on `(DMAOR & 7) != 1`, if TCR is anywhere but at this byte or the one before, or after 10,000 polls. The
TDRE wait is at most 10,000 reads and fails on an error flag. A byte is clocked only after the one before
it is stored, so a bus held by the game costs time and never a byte.

**The unpaced feed** (Standard, Virtual VMU Off) [from `sci_sd_bus.c` L446-509]. For each byte: wait for
TDRE (at most 10,000 reads; an error flag fails); for the first byte only, TDR = 0xff; SSR = 0x7c. The
next byte is put behind the one on the wire, so a channel kept off the bus for longer than a byte ends the
capture in an overrun. That is today's behaviour in this reader and SCI3 keeps it (section 11.4 lists
pacing here as hardening).

The hook entry already masks interrupts in these readers (section 3), so step 1 changes nothing there. It
is kept because today's capture has it. It costs 8 bytes in the Virtual VMU On reader and 20 in the other
[count, on the sketch's previous revision].

### 8.2 One block's data: `block512(out, &crc, programmed)`

- Captured (8.1 returned 1): turn the bit order of the 512 bytes in place, a word at a time, and compute
  their CRC16. This runs after the channel has been given back (difference 12).
- The capture failed (0): fail.
- No capture (`programmed` set, the buffer not eligible, or channel 1 in use): 512 bytes through `raw`, one
  at a time, each turned, stored and added to the CRC16. Fail if the fault is latched afterwards.

### 8.3 Runs [from `sd_reader.c` and `retail_sd.c` L294-308]

`kui_retail_sd_read_run(card, run, lba, available, out)` gives the image layer one block. Blocks are read
in runs: one CMD18 stream of up to 64 blocks, with the card selected from its CMD18 to its CMD12.

1. `ARGUMENT` if a pointer is missing or `available` is 0.
2. If a run is active and `lba` is not its next block, or fewer blocks are wanted than it has left: stop it
   (step 7). A result other than `OK` is returned.
3. If no run is active, start one of `min(available, 64)` blocks:
   - `NOT_READY` if the card is not ready. `RANGE` if the blocks are beyond the card, or beyond 2^23 blocks
     on a standard-capacity card.
   - The run's budget = 1,000,000 bytes. Every byte the run clocks is charged to it.
   - Select. Wait for an idle byte (0xff), at most 781,250 bytes. If none came, or fewer than 6 bytes of
     budget are left: the card is no longer ready, deselect, one idle byte, `TIMEOUT`.
   - Send CMD18. R1 = 0: the run is active. Otherwise stop it (step 7) with `TIMEOUT` (no response) or
     `COMMAND`.
4. `NOT_READY` if the card is not ready. Otherwise read the block:
   - Wait for a byte other than 0xff, at most 781,250 bytes: none, `TIMEOUT`; not the token, `TOKEN`.
   - `TIMEOUT` if fewer than 514 bytes of budget are left. Charge 514.
   - `block512` (8.2). If it fails: the card is no longer ready, `TIMEOUT`.
   - Two CRC bytes through `raw`. A mismatch with the computed CRC16: `CRC`.
   - `TIMEOUT` if the budget is now spent, else `OK`.
5. On `OK`: the run's next block + 1 and its remaining count - 1. If blocks remain, return `OK` with the
   card still selected.
6. Otherwise (the run's last block, or any failure) stop the run (step 7) and return its result.
7. Stopping a run: budget = 781,250. Send CMD12. No response: `TIMEOUT`. Wait for an idle byte. R1 not
   zero: `COMMAND`. No idle byte: `TIMEOUT`. The run is no longer active. A failed stop marks the card not
   ready. After a failed read, the card keeps the command and response that failed, not the stop's.
   Deselect and clock one idle byte. The result is the read's failure if there was one, else the stop's.

`kui_loader_sd_stream_stop(card, run)`: `ARGUMENT` if a pointer is missing; stops the run if one is active.

A latched fault ends every wait at once, because `raw` then clocks nothing (difference 10).

### 8.4 The lent table [from `sci_sd_bus.c` L728-758]

`kui_sci_sd_bus()` returns the address of one constant table. The reader's adopter copies it into the card
(`retail_storage_impl.h` L84-88).

In a reader that lends its port (`KUI_VMU_NATIVE_PERSISTENT_PROBE=1`) the table is
`{NULL, NULL, NULL, select, transfer, ticks, block}`:

- `select(ctx, selected)`: section 5.1.
- `transfer(ctx, data, slow)`: `work` + 8. If `slow`, latch the fault. Return the byte from `raw`, with the
  bit order turned on the way out and on the way in.
- `ticks(ctx)`: `work`. The function is named `loan_ticks` in a Background reader and `ticks` in a Standard
  one, because the build gates find it by those names.
- `block` is NULL in a Background reader. In a Standard reader it is
  `transfer_block(ctx, tx, rx, count, slow, crc_out)`: false if `tx` is given, `rx` is missing, `count` is 0
  or above 512, `slow` is set or the port is not healthy. `work` + 8 × `count`. 512 bytes go through
  `block512`; fewer go through `raw`. False if the fault is latched. `*crc_out` = the CRC16 of the bytes.

In a reader that does not lend its port the table is all zeros. Nothing calls through it: SCI3's own code
calls `raw` and `select` directly (difference 9).

The two loans themselves are not changed [code]:

- **Standard, Virtual VMU On**: `kui_vmu_observe_sd_lease` (`vmu_sd_lease.inc` L37-103) requires masked
  interrupts and a ready card, claims the port, hands the worker a copy of the card with the table, checks
  `kui_sci_sd_healthy()`, releases the port and then checks `kui_sci_sd_faulted()`.
- **Background**: the scheduler stops the stream, requires `state` 0 and no fault, discards, releases the
  port and requires it released without a fault (`retail_async.c` L1269-1291). The borrower then claims and
  releases through `kui_sci_sd_acquire` and `kui_sci_sd_release`, which the link keeps for it.

Both loans read `fault` after the release. That is why the release checks itself in these readers and
leaves `fault` as it finds it.

## 9. Faults and recovery

### 9.1 The latch

`port.fault` is set by: a programmed byte that fails (5.3), a failed capture (8.1), a failed hand-back
(7.7), a claim that cannot take the fast setting (5.6), a release whose read-back differs (5.7, lending
readers), and a request for the slow rate through the lent table (8.4). While it is set, `raw` clocks
nothing and returns 0xff, so nothing reaches the card and every wait ends. Only the next claim clears it.

### 9.2 What each event leads to

The callers' side is today's code, unchanged [code]. For a Background reader that is the scheduler's
`failure()` (`retail_async.c` L451-464): `RESET` ends the read at once; any other failure is retried at the
same block, up to 8 times, from the second failure in a row by programmed bytes (L115-116).

| Event | What SCI3 does | Result | What follows |
|---|---|---|---|
| A byte is lost in a block received by channel 1 | Ends the reception, resets the module, hands the port back | `OVERRUN`, `state` 3 | The scheduler fetches the same block again: CMD12, CMD18, token. |
| A block's CRC16 does not match | Nothing more | `CRC` from `take` | The same retry. |
| A wrong byte where the token belongs, or no token within the limit | `state` 3 | `TOKEN` | The same retry. |
| The card refuses CMD18 or CMD12, or stays busy | `state` 3, or 0 if nothing was started | `COMMAND` | The same retry. |
| Channel 1 is in use when a block is due | Reads that block by programmed bytes | `OK` | Nothing. |
| Someone reprograms channel 1 during a reception | Leaves the channel alone, hands the port back | `BUSY` | The same retry. |
| A programmed byte fails | Latches the fault, SCR = 0 | `RESET` from the stream; the run's failure from the block reader | The read ends. The next claim starts clean. |
| After a reception the module does not come back from its reset, or the port does not take the fast setting | Latches the fault | `RESET` | The read ends. Nothing more is clocked on this claim, a save included. The release puts the settings back as far as the port takes them. |
| A capture fails in a Standard reader | Latches the fault, gives the channel and SR back | The block read fails with `TIMEOUT`, the card is marked not ready | The game's read fails, as today. |
| A claim finds the port in use | Writes nothing | `UNSUPPORTED` | As today. |
| A claim cannot take the fast setting | Latches the fault, releases | `TIMEOUT` | The lease reports a fault; the scheduler fails the read. |
| A release cannot restore the port (lending readers) | Latches the fault | The lease sees `fault` | The lease reports a fault, as today. |

**After a failed hand-back** [code; host]. When the module does not come back from its reset, SPTR is still
0x83. Every later `open` then refuses with `RESET`, because it finds `sptr & 0x0a` set (`sci_stream.c`
L316-321, kept in 7.1). Nothing in a reader writes SPTR back, so in both drivers such a failure ends
reading for the rest of that launch. Two things differ. SCI3 clocks nothing more on that claim, where
today's engine would still send a CMD12 when asked to stop. And a save asked for on that claim is refused,
because the loan requires `fault` clear, where today it might still be tried (difference 5). The release
after such a failure writes the registers of a module that may be stopped, exactly as today's release
does.

### 9.3 The waits and their ceilings [code; estimate]

All of these run with interrupts masked. The byte counts are today's limits, unchanged. The times are the
counts at 0.64 µs per byte and are ceilings, not what a healthy card takes: a restart's whole token wait
was at most 3,086 bytes, about 2 ms, in Dead or Alive 2
([`games-background-reader.md`](games-background-reader.md) L243-247) [record].

| Wait | Ceiling | About |
|---|---|---|
| The token, after CMD18 or between two blocks | 65,536 bytes | 42 ms |
| The card idle before CMD18 | 50,000 bytes | 32 ms |
| The card busy after CMD12 | 200,001 bytes | 128 ms |
| Block reader: idle before CMD18, the token, busy after CMD12 | 781,250 bytes each | 0.5 s |
| Block reader: one run | 1,000,000 bytes | 0.64 s |
| One programmed byte | 16,384 status reads | not timed |
| Each flag wait of a capture; the end of a capture | 10,000 polls | not timed |
| A reception that never ends | 200,000 polls | not timed |

## 10. Every difference from today's driver

Twelve differences. Anything not in this table is meant to behave as today, and the host comparison holds
the sketch to that (section 15).

| # | Today | SCI3 | Why | Covered by [host] |
|---|---|---|---|---|
| 1 | The claim ends at 390,625 Hz after a wait, unchecked. The first byte switches to 12.5 MHz and waits again. | The claim ends in the fast setting and checks it. A port that does not take it: fault, release, `TIMEOUT`. | No game reader clocks a slow byte. The check catches a dead port before a byte is sent. | The line "claimed port" in every comparison; the claim check; faults `claim-unchecked`, `no-wake` |
| 2 | The lent `transfer` switches to the slow rate when asked. | It latches the fault. The lent block transfer refuses. | SCI3 has no slow rate. Both loans refuse a slow card before they lend (`vmu_sd_lease.inc` L61, `retail_async.c` L1270). | "the lent table refuses the slow rate" |
| 3 | A byte waits for TDRE, then for RDRF, 10,000 reads each. TEND is waited for separately after a token, before a rate change and in the release. | One wait for TDRE, RDRF and TEND together, 16,384 reads. No separate TEND wait. | Half the code per byte. The port is at TEND after every byte. | Every comparison (the same bytes reach the card); 650 programmed bytes each tried with an error; fault `byte-not-awaited` |
| 4 | The release clears the receiver's flags only when one is set. | It writes the status back with those flags cleared, always. | Smaller. Writing the other flags back as read changes nothing. | "released and claimed again"; "a release that cannot restore the port" |
| 5 | A failed hand-back returns `RESET` and leaves `fault` clear. A later stop still clocks CMD12. | It latches the fault. Nothing more is clocked on that claim. | `raw` sends a byte only when the port is known idle. After a failed hand-back it is not. | "a module that does not come back from its reset" (compared; three lines differ by design); the hand-back check |
| 6 | A lost data byte: resume the block, rebuild the byte, refuse the block, read it again. | `OVERRUN` at once, then the same reread. Counted once (7.9). `lost`, `hold`, `held`, `wire`, `unrepaired` and state 4 are unused. | The rebuilt block is refused anyway. This removes the engine's largest part and the wasted bytes. | 1,539 lost-byte cases; "two losses in a row end in a programmed reread" |
| 7 | A block read by programmed bytes is stored in reading order. | Every block is stored in wire order and turned when it is taken. | One path for both kinds of block. | "a block read by the channel and by programmed bytes is the same 512 bytes"; "programmed bytes on request" |
| 8 | `work` counts every byte. | `work` counts only the bytes the save worker clocks. | Only the lent `ticks` reads it, and the worker measures its own waits with it. | "the port lent to the save worker" in both profiles |
| 9 | The table always has `select` and `transfer`; the Standard table has `begin` and `end`. | All zeros in a reader that does not lend. No `begin` or `end`. | SCI3 calls its own functions directly. The lease forbids `begin` and `end` in a loan. | The line "table" in the block comparison; the link of all six readers |
| 10 | After a fault, a token wait runs to its count with no byte clocked. | Every wait ends at once. | Nothing more can arrive. | The programmed-byte error check; the capture-failure checks |
| 11 | The Standard reader's programmed block keeps one byte in flight while it stores the last. | One byte at a time. | The same `raw` for every byte. Programmed blocks are the rare fallback. | "channel 1 in use by the game ... programmed bytes" and the buffer placements, compared |
| 12 | The capture turns the bit order and computes the CRC before it gives channel 1 back. | It gives the channel back first. | The channel is borrowed for a shorter time. | Every captured block in the block comparison |

Differences 1, 3, 4, 7, 8, 9, 10, 11 and 12 cannot be seen from the card or from a caller that follows the
interface. Differences 2 and 5 can be seen only after a fault. Difference 6 changes the counters and saves
the resumed bytes; the reread is the same.

## 11. Options, and hardening that is not built

Each option is a compile-time switch in `sci3.c`, off by default. Each is a later commit of its own with
its own console round. With an option off, its code is not compiled. Costs are code bytes on top of the
base [count, `evidence/sci3-spec/outputs/sizes.txt`].

### 11.1 `KUI_SCI3_SLICE`: sliced waits (stream)

- **What.** The stream's three card waits (the token, the busy time after CMD12, the idle wait before
  CMD18) become resumable. A caller sets a byte budget with `kui_sci3_budget(bytes)`. A wait that spends
  it deselects the card and returns `PENDING`. A later `fetch` for the same block resumes the wait where it
  stopped. A budget of 0 turns slicing off. A `stop` always finishes in one visit.
- **State.** `state` 5 (token wait), 6 (busy wait), 7 (idle wait). The bytes left and the block waited for
  are in `saved[0]` and `saved[1]`, which are otherwise live only while the channel runs. The budget is in
  the two `lost` halfwords, read as one word. Three flags are in `wire[0]`.
- **Checked** [host]. With no budget set the transcripts equal today's driver in every scenario. With
  every budget from one byte up, the same blocks arrive and the same bytes reach the card.
- **Cost.** 276 bytes in Background New and in the stand-alone New reader, 324 in Background Legacy.
- **Not designed here.** The scheduler's side: when it sets a budget, and what a game sees while a wait is
  pending. Today's engine has a precedent for the Windows CE Background reader
  (`KUI_SCI_STREAM_TOKEN_SLICED`, `sci_stream.c` L343-349, L474-483) [code]. That step needs its own short
  spec and is the step that addresses input lag.

### 11.2 `KUI_SCI3_REVIVE`: bringing a faulted port back (stream, readers that do not lend)

- **What.** When a call latches the fault, SCI3 deselects, switches the port off, empties the receiver,
  resets the module and sets the fast setting again. On success it clears the fault, counts a FIX, and
  returns `OVERRUN` with `state` 3, so the scheduler reads the block again from a fresh CMD18. At most
  three revivals between two good blocks; the count is in `unrepaired`.
- **Limits.** A module found stopped is not touched. A fault that was already latched when the call began
  is not revived: another program set it on purpose (the stand-alone reader's foreground teardown does).
  The option does not compile in a reader that lends its port, because both leases read `fault` as the
  record of a failed release.
- **Checked** [host]. Transcripts equal today's driver apart from `unrepaired`. One fault costs one reread,
  three in a row are allowed, the fourth ends the read.
- **Cost.** 320 bytes in the stand-alone New reader, 324 in Plain Background. With slicing as well, 572.

### 11.3 `KUI_SCI3_RETRY`: rereading a failed block (block)

- **What.** A block that fails its CRC or its token is read again from a fresh CMD18: four attempts in
  all, the last two by programmed bytes. A card that is no longer ready ends the read as before.
- **Checked** [host]: the retry check in both Standard builds.
- **Cost.** 56 bytes with Virtual VMU On, 108 with it Off.

### 11.4 Hardening that is not in the base [design; count]

None of these is built. Each would act only in a case the console has not shown, or changes a sequence
that runs today. They are listed so that the choice is the owner's, with what each costs.

| Hardening | What it would add | Cost | Why it is not in the base |
|---|---|---|---|
| Wake a stopped module before reading its settings (SCI2's rule, `sci_sd_bus.c` L151-152) | The claim would never read a sleeping module. | 8 to 16 bytes per reader. This was the sketch's previous revision. | Today's claim reads first (L171-195). The base keeps today's order. |
| The same, with a checked wake and its failure handling, as SCI2 has | A module that does not wake is reported before anything else. | 28 to 88 bytes more [earlier revision] | The claim's last step already fails on a port that did not wake. |
| A guard in the release for a module left stopped | No register write to a sleeping module after a failed reset. | 8 to 28 bytes (return early), or 32 to 48 (still restore PA7 and MSTP0) [previous revision] | Today's release has none. The case follows a failure that already ends reading. |
| Put SPTR back at the release | A later open after a failed reset would not be refused for SPTR. | Not counted | Today's release never writes SPTR. The failure it helps with also needs the module to recover by itself. |
| Paced capture in the Virtual VMU Off reader | No lost byte when the game holds the bus during a read. | Not counted | It changes that reader's timing and needs its own console comparison. |

The counts marked with a revision were measured on earlier revisions of the sketch, whose release and
capture are the same as the final one's. Those variant files are not in the evidence folder.

## 12. The switch and the build

### 12.1 The file [design]

- `src/experimental/sci3/sci3.c`: one translation unit, `SPDX-License-Identifier: GPL-3.0-only`, headed
  "K-UI SCI3 by Michael Goers". The header credits the owner alone, by the owner's answer to question 2.
  Comments in the code may still say which delivered sequence a function repeats: the host comparison
  depends on that, and it is a note for the reader, not a credit.
- It includes `sci_stream.h` and `sci_sd_bus.h`, and `retail_async.h` in the stream profile for the region
  that holds the state. It adds no header that another file must include.
- The three options default to 0. Combinations that make no sense do not compile: revival in a lending
  reader, slicing or revival outside the stream profile, retry inside it.
- A test build routes every register access, the settle loop, the cache purge, the fence and the interrupt
  mask to hooks, as the sketch does under `SCI3_HOST`.
- The sketch reaches its size partly by how it addresses registers: three small structures based at SCR,
  at channel 1's SAR and at PCTRA, each base kept in a register. On the SH-4 an absolute address costs a
  4-byte literal each time; a base and a short offset do not. The build may do it differently if section
  14's figures hold.

`evidence/sci3-spec/sci3.c` is a sketch of the whole file that follows this spec step for step. It is
evidence that the sequences fit and behave on the model. The build writes the file from this spec and may
start from the sketch.

### 12.2 The switch [design]

`KUI_SCI3`, a make variable and a C macro, default 0.

- **Off**: every recipe produces the commands it produces today, text for text.
- **On, in one reader's recipe**: that reader's resident is linked with `sci3.c` in place of the old
  driver files of section 1.2, compiled with the flags the reader gives `sci_sd_bus.c`, plus
  `-DKUI_SCI3=1`. The reader's stage, its worker and every other program of the recipe are not changed.
- **A marker**: a reader built with SCI3 carries the absolute symbol `__kui_sci3_resident` = 1, so that
  gates and packaging can tell which driver a file has.

Where the source lists are today [code]:

| Reader family | List | Shared with |
|---|---|---|
| Stand-alone New | `Makefile.native-standalone-doa2` L27-29 (`RESIDENT_SRC`) | the recipes that include it |
| Background New and Legacy with the virtual VMU | `Makefile.vmu-native-background` L7-10 (`RESIDENT_SRC`) | the recipes that include it |
| Standard, Virtual VMU On | `Makefile.vmu-toy` L59-62 (`RESIDENT_SRC`) | many recipes, the toy suites included |
| Plain Background | `Makefile.dc` L792-794 (`RETAIL_SCIA_SRC`) | the Windows CE Background reader |
| Standard, Virtual VMU Off | `Makefile.dc` L684 (`RETAIL_SCI_SRC`) | Windows CE (L940), ZSO (L1015), LZO (L1066) |

Because every list is shared, the switch never edits a shared list in place. It derives the one reader's
list from it, and only when `KUI_SCI3` is 1.

One family per commit. The first is the stand-alone New reader.

**Amended 20 December, as built** [design; code]. For a console stage the switch lives in a test recipe of
its own, `Makefile.native-standalone-sci3-test`, not in a delivered recipe. It includes
`Makefile.native-standalone-general` (the delivered stand-alone reader, 128-slot map) and derives the
resident's list from it when `KUI_SCI3` is 1 (the default there); with 0 it is the delivered recipe,
byte for byte. A recipe whose name holds "test" is not a reader input (`tools/stage_distribution.py`
L60), so no delivered recipe changes and the digest does not move. Turning the switch on in a delivered
recipe is the owner's decision after the stage (question 1); that commit carries proof 2 of 12.3.

### 12.3 What the switch commit must show [design]

1. **Switch off, nothing moves.** For every recipe that includes a changed file, `make -B -n` of its
   targets gives the same text before and after the commit.
2. **The delivered bytes.** The reader-inputs digest in `config/distribution.json`
   (`e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273` today) moves, because a recipe
   changes and names a new source (`tools/stage_distribution.py` L55-101) [code]. Before the new digest is
   recorded, every accepted reader is rebuilt and its bytes compared with its delivered hash, as the 15
   December rule asks.
3. **Switch on, one reader moves.** The same dump with `KUI_SCI3=1` for the named recipe differs only in
   that reader's resident compile and link commands.

The commit before it adds `src/experimental/sci3/sci3.c`, files under `tests/` and targets in the
top-level `Makefile`. None of those is a reader input [code, the same lines], so the digest must print
unchanged after it. That is a check of that commit.

### 12.4 K-UI lines

SCI3 changes readers, not K-UI. A console test package is a module-only delivery and follows that rule
(`python3 tools/check_gui_lines.py --installed-has ...`, a README that names the K-UI build the Diagnostics
page should show) [AGENTS.md]. If this line ever changes K-UI code, it is added to `docs/gui-lines.json`
in that commit.

## 13. Gates

**The rule** [design]. No gate is weakened, skipped or given an exception. A reader without the marker
`__kui_sci3_resident` is checked exactly as today. For a reader with the marker, a check that names
something of the old driver checks the same property on SCI3's names. Every other check must pass
unchanged. A check that fails for any reason other than a name is a stop (section 14.2).

**How this list was made** [code]. By searching `tools/` and `tests/` for the names of the old driver's
files and of its functions that SCI3 does not have, and reading each hit. Only the stack measures were
reproduced on readers with the sketch (section 14). No other check has run on a reader with SCI3. The
list is a map, not a proof that it is complete: a check that names nothing of the old driver can still
fail on a reader whose code moved.

**What each switch commit does first** [design]. It runs every check that the family's recipe targets,
its packaging tool and `make test` run, on the reader built with SCI3, and sorts each into one of three
kinds:

1. It passes unchanged.
2. It names a file or a function of the old driver. It gets a twin that applies to readers with the
   marker.
3. It builds a host program of its own from the old driver's source to prove something about the
   reader. For a reader with the marker, the same proof is built from `sci3.c` on the SCI3 model
   (section 15.5).

### 13.1 The first family: the stand-alone New reader [code]

**As built, 20 December** [host]. The test recipe's target `sci3-gates` runs the stack walk with its twin,
the report's two checks with the twin of the scope test, the demand proof's twin
(`tests/run_sci3_demand.py`) and the package check; all pass (the record is
[`evidence/sci3-build/README.md`](evidence/sci3-build/README.md)). Two rows did not apply as written:
`tools/check_native_standalone_reader.py` is the Dead or Alive 2 pilot's audit (64-slot geometry, the
original DOA2 executable as input), which the general reader never runs, so it is unchanged and not run;
the general reader's publication test, which imports one stage function from it, fails on this Main with
the same message on the delivered recipe's bytes and on SCI3's (the stage, not the driver).

| Check | Kind | What it names today | With the marker |
|---|---|---|---|
| The stack walk of `tools/check_retail_stack.py` with its margin of 64 (L46). The record for this reader is 220 of 304 bytes ([`native-general-candidates.md`](native-general-candidates.md) L160-162). | 2 | Its table of indirect calls (L28-30) lists those from `sci_stream.c` to the bus's `transfer` and `select_card`. | SCI3's stream makes no indirect call, so the driver needs no entry in that table. The walk and the margin are unchanged. The evidence reproduced the walk: 220 today, 204 with the sketch (section 14). |
| `tools/run_native_standalone_demand.py --structural`, run by the recipe's `standalone-structural-host-tests` (`Makefile.native-standalone-general` L34-44) | 3 | Its source list (L12-14) compiles the scheduler, `sci_stream.c` and `tests/test_retail_async_standalone.c` for the host. It runs the reader's demand cases on `tests/sci_stream_model.h` and writes a receipt with the hashes of those sources. | The same scheduler and test file with `sci3.c` on the SCI3 model. The receipt names `sci3.c` and that model. Section 15.5 says which of its expectations may change. |
| `tests/test_native_stream_report_scope.py`, run by the report recipe's `stream-report-host-tests` (`Makefile.native-standalone-stream-report` L8-11) | 2 | Its list at L35: the report flag must leave `sci_stream.c` and three other sources identical after preprocessing. | The list also holds `sci3.c`. |
| `tools/check_native_stream_report.py`, the same target | 1 | The eleven counters as 44 contiguous bytes (L50, L67-68), the report's own code and its one caller. | SCI3 keeps the structure. |
| `tools/native_standalone_symbols.py`, every build | 1 | The end of the reader's data against a bound (L38). | The reader gets smaller. |
| `tools/check_native_standalone_reader.py`, the Dead or Alive 2 pilot's audit, which the general reader's publication test imports | 2 | Its receipt's source list (L29-48) holds `sci_stream.c` and `sci_sd_bus.c`. At L278-279 it plants the numbers 2 and 3 in the stream's `state` and expects the binder to refuse. | The receipt lists `sci3.c`. The state numbers are kept (section 4.2). |

### 13.2 The other families [code]

These are the checks the search found. Each family's switch commit completes its own list first.

| Family | Check | What it names today | With the marker |
|---|---|---|---|
| Background New and Legacy with the virtual VMU | `tools/check_retail_stack.py` | As in 13.1. | As in 13.1. |
| | `tools/check_vmu_native_background.py` L49-50 | Indirect calls by function and file: `byte` and `select` in `sci_stream.c` reach `transfer` and `select_card`. | Those two call sites do not exist. SCI3 calls its byte and select functions directly. |
| | `tools/check_native_session_controls.py` L125, L173, L229-231 | The lent table's functions by symbol (`select_card`, `transfer`, `loan_ticks`), the same two call sites, and the borrower's callbacks. | SCI3 keeps the three symbol names, which is why its tick function has two names (section 8.4). The call sites as above. |
| | `tools/check_vmu_native_persistent.py` L3511-3516, L3565-3566, L3594-3595 | The three symbols, a NULL block entry in the table, their source file `sci_sd_bus.c`, and the two call sites. | The symbols and the NULL entry are kept. The source file is `sci3.c`. |
| | `tools/check_native_background_compact.py` L65-68 | The Background readers must not contain the Standard capture: no `__kui_native_vmu_sci_rx_paced_bus`, no `_feed_read*`, no `_dma_block*`. | Also not SCI3's capture function. SCI3's stream profile does not compile it. |
| Standard, Virtual VMU On | `tools/check_native_vmu_only.py`: its `sci_rx_policy` (L280-335) audits the paced capture | The markers `__kui_native_vmu_sci_rx_paced_bus` = 1 and `__kui_native_vmu_sci_rx_paced_max_polls` = 10000; a function `_feed_read` of at most 1,024 bytes that contains the addresses of TCR, DMAOR and SSR and the count 10000; a function `_wait_flag` of at most 256 bytes with SSR's address and 10000. | SCI3 emits the same two markers when it builds the paced capture. It keeps the capture and its flag wait as two named functions that are not inlined. Because SCI3 addresses registers from a base, the audit looks for the base addresses (`0xffa00010`, `0xffe00008`) and the count. The size limits are unchanged. |
| | The same tool's stack walk (L425 on) | The functions of the old chain by name, among them `kui_loader_sd_stream_next`, `transfer_block` and `select_card`. | SCI3's functions in their place. The limit is unchanged. |
| | `tools/package_vmu_maple_observe.py` L518; `tests/test_vmu_maple_observe_package.py` L446, L523 | A stack frame named `kui_loader_sd_stream_next` must exist. | `kui_retail_sd_read_run` in its place. |
| | `tests/test_native_vmu_sci_rx_policy.py`; the packaging tools that read the policy (`tools/package_games_manual_test.py` L156, `tools/package_skies_read_fix.py` L36-37) | The policy record. | The record keeps its fields. The twin fills them from SCI3's names. |
| | `tests/test_native_vmu_sci_rx_pacing.py` L69 | A host program of its own (kind 3): it runs `sci_sd_bus.c` against a slow channel, then removes one wait from that file and expects its fixture to refuse the result. | That test stays: it tests the old file. SCI3's counterparts are its held-bus check and the faults "the paced feed not waiting" and "the unpaced feed clearing an unread flag" (section 15). |
| Plain Background; Standard, Virtual VMU Off (`Makefile.dc` L886) | `tools/check_retail_loader_layout.py`: the Standard reader's frame sum (L134-170) and its required symbols (L271) | A frame and a symbol named `kui_loader_sd_stream_next`. | `kui_retail_sd_read_run` in their place. The sum and its limit are unchanged. |
| | `tests/test_retail_package.py` L317, L344, L391-395, L406, L524 | The same names in its fixtures. | A second set of fixtures for a reader with the marker. |

Keeping the capture as a named function for the audit may cost a few bytes against the sketch, where the
compiler was free to inline it. Section 14's allowance covers that.

The repository's tests of the old driver itself stay as they are, because the old files are not
changed: `build/test-sci-sd-bus`, `build/test-sci-stream` and `build/test-retail-async` (top-level
`Makefile` L701, L888, L900), and `test-sci-stream-quarantine` (L69-73), which holds `sci_stream.c` to
the reread rule. SCI3's counterpart of that last one is its lost-byte check (section 15.3).

## 14. Budgets and stop rules

### 14.1 What the sketch measures [count]

Code is the reader's code and constants. Free is the room left under its hook stack. Stack is each
reader's own gate measure: for the Background readers the worst path of `check_retail_stack.py`'s walk (the
gate adds 64); for the Standard readers the worst path with its allowance, and the frame sum with its
allowance, both against 1,232. Today's figures agree with the records where there is one: 220 for the
stand-alone New reader ([`native-general-candidates.md`](native-general-candidates.md) L160-162), 768 for
the Standard profile with the virtual VMU (`five-vmu-layout.json` L420) [record].

| Reader | Code today | Code with the sketch | Smaller by | Free today | Free with the sketch | Stack today | Stack with the sketch |
|---|---|---|---|---|---|---|---|
| Background New | 15,076 | 13,748 | 1,328 | 32 | 1,376 | 224 | 192 |
| Background Legacy | 15,124 | 13,768 | 1,356 | 0 | 1,344 | 252 | 212 |
| Background New, no virtual VMU | 12,272 | 11,216 | 1,056 | 32 | 1,088 | 220 | 204 |
| Plain Background | 12,272 | 11,284 | 988 | 32 | 1,024 | 220 | 208 |
| Standard, Virtual VMU On | 12,104 | 11,304 | 800 | 96 | 896 | 768 | 664 |
| Standard, Virtual VMU Off | 11,144 | 10,112 | 1,032 | 12 | 1,048 | 1,108 | 944 |

Notes:

- The data size of every reader is unchanged, with one exception. The Virtual VMU Off reader's is 20 bytes
  larger with the sketch (3,156 to 3,176). The objects are the same; the port state lands in a different
  place and 20 bytes of alignment padding appear before the image state. The free figure includes it.
- In Background New the deepest path no longer passes through the driver at all
  (`evidence/sci3-spec/outputs/stack.txt`).
- These are counts of a link, not of anything that ran.

**The functions a reader lends** [count; record]. The save worker calls the claim, the release and the
lent table's functions on its own stack. Their depth counts against the worker's stack, not against the
reader's figures above. The depth of each below its call, in bytes:

| Function | Background New and Legacy today | With the sketch | Standard, Virtual VMU On today | With the sketch |
|---|---|---|---|---|
| `kui_sci_sd_acquire` | 0 | 32 | 0 | 24 |
| `kui_sci_sd_release` | 12 | 20 | 32 | 20 |
| `select_card` | 8 | 0 | 8 | 0 |
| `transfer` | 24 | 8 | 36 | 8 |
| `loan_ticks`, `ticks` | 0 | 0 | 0 | 0 |
| `transfer_block` | not lent | not lent | 64 | 84 |
| The deepest of them | 24 | 32 | 64 | 84 |

Three of them are deeper with the sketch. The claim is deeper because its last step can call the release
(section 5.6, step 8), where today's claim calls nothing. The Standard reader's lent block read is 20
bytes deeper. The release is 8 bytes deeper in the Background readers.

By the records the worker has room for that. The Standard profile's worker uses at most 1,936 of its
4,096 bytes ([`evidence/native-shared-f8807cb/five-vmu-layout.json`](evidence/native-shared-f8807cb/five-vmu-layout.json)
L418-419) [record]. The Background module's worker has 3,072 bytes
(`tools/check_native_background_compact.py` L82) [code]; its deepest path is not in the records read for
this spec. The worker-side stack gates themselves were not run on a reader with the sketch (section 18).
They are the judge (stop rule 3).

With the options:

| Reader and option | Code | Free |
|---|---|---|
| Background New + sliced waits | 14,024 | 1,088 |
| Background Legacy + sliced waits | 14,092 | 1,024 |
| No virtual VMU + sliced waits | 11,492 | 800 |
| No virtual VMU + revival | 11,536 | 768 |
| No virtual VMU + sliced waits + revival | 11,788 | 512 |
| Plain Background + revival | 11,608 | 704 |
| Standard, Virtual VMU On + retry | 11,360 | 864 |
| Standard, Virtual VMU Off + retry | 10,220 | 920 |

### 14.2 Stop rules for the build [design]

Stop and report, without trying to repair it in the same step, when:

1. **Switch off**: any reader's bytes differ from its delivered bytes, or any recipe's commands differ.
2. **Code**: a reader built with SCI3 (options off) is more than 64 bytes larger than the sketch's figure
   in 14.1. The report carries the two link maps.
3. **Stack**: any reader's own gate figure is deeper than today's figure in 14.1, or a save worker's
   stack gate fails on a reader with SCI3.
4. **Data**: a reader's data grows by more than the 20 bytes noted above.
5. **A gate** fails for a reason other than an old-driver name (section 13).
6. **A host comparison** differs outside the lines marked as differing by design, or a deliberate fault is
   not caught (section 15).
7. **Another file must change**: the build finds that a file outside `sci3.c`, the recipes, the gates'
   twins and the tests has to be edited for a reader to link or pass. The sketch linked into all six
   without that [count].

The freed bytes are not spent in these commits. What they go to is a later decision.

## 15. Host tests

Everything in this section is host-checked: it ran on a model, on the host. None of it is a console result.

### 15.1 The model [host]

`evidence/sci3-spec/model.h` is derived from the repository's `tests/sci_stream_model.h`: the card, the
receive-only reception and the module reset are that file's. It adds what a driver needs that works the
registers itself:

- the programmed byte through TDR, SSR and RDR, with the rule that a status flag may be written to 0 only
  after it was read as 1;
- PA7 through PCTRA and PDTRA;
- the capture: channel 1 stores each byte the processor clocks, after a delay a test can lengthen, on a bus
  a test can hold for a while or for ever;
- a byte lost at every position of a reception, the first included;
- MSTP0 and the stopped-module rule of section 3;
- the interrupt mask;
- a record of the wire: every chip-select edge, every byte sent to the card, every reception with its
  length.

One model serves both drivers. Today's files are compiled from Main at `fa29279` with the flags the readers
give them, through the test hooks they already have. The sketch is compiled with `SCI3_HOST`, which routes
its register accesses to the same model. Today's driver runs with the stopped-module rule switched off,
because its claim and its release are the two places that rule excuses.

The model stops a run when a driver breaks one of its rules:

- a flag cleared without having been read as set;
- a stopped module read or written outside the two places section 3 allows;
- a reception started without SPTR 0x83, with the card deselected, or off the fast setting;
- a capture started with interrupts unmasked;
- a programmed byte clocked while a reception runs;
- the chip select moved in the middle of a byte;
- channel 1 storing outside the buffers;
- CMD18 sent into a running stream;
- a standard-capacity card addressed in blocks;
- the interrupt mask not put back as it was found.

The model holds what today's driver and the records show of the hardware. It is not the hardware
(section 18).

### 15.2 Eight comparisons with today's driver [host]

A scenario is a sequence of calls. Its transcript holds every call with its result, after each call the
state that other programs read, the counters, the port's registers before and after the release, and the
wire record. Two transcripts are equal when every line is equal except the lines the check program marks
"by design".

| SCI3 build | Compared with | Scenarios | Lines identical | Lines by design |
|---|---|---|---|---|
| Stream | today's stream and bus | 35 | 1,252 | 3 |
| Stream, lending | the same, with the loan's flags | 37 | 1,301 | 3 |
| Stream + sliced waits, no budget set | today's stream and bus | 35 | 1,252 | 3 |
| Stream, lending + sliced waits | the same, with the loan's flags | 37 | 1,301 | 3 |
| Stream + revival | today's stream and bus | 35 | 1,252 | 3 |
| Stream + sliced waits + revival | today's stream and bus | 35 | 1,252 | 3 |
| Block, Virtual VMU On | today's block reader, paced, lending | 39 | 4,040 | 3 |
| Block, Virtual VMU Off | today's block reader, unpaced | 40 | 4,069 | 2 |

The lines by design are the differences of section 10 that a transcript can show:

- "claimed port: SCR=30 SMR=80 BRR=00", where today's driver shows SCR=00 and BRR=1f (difference 1);
- after a module that does not come back from its reset: "fault=1 healthy=0" and "stop -> RESET, 0 bytes
  clocked", where today's driver shows fault=0 and a stop that clocks 15 bytes (difference 5);
- "table: begin=0 end=0" in the Standard reader that lends, where today's table has both (difference 9).

In the two builds with revival the field `unrepaired` is left out of the comparison, because revival
counts its tries there.

The scenario titles are in `evidence/sci3-spec/outputs/scenarios.txt`. For the stream they cover:
sequential reads with six timings of the card; a standard-capacity card; pipelined and random access;
programmed bytes on request and because channel 1 is in use; a wrong token, a token that never comes, a
failed check, a refused CMD18, a silent card, a long busy time, a card that is not idle; a card state
unknown at open; channel 1 reprogrammed by someone else; stop, stop twice, fetch while busy; release and
claim again; the port found in six states at the claim; pins driven by someone else; SPTR that does not
take the receive setting; the other programs' accesses to the state; the stage moving the region; a
failed module reset; the loan; a release that cannot restore the port. For the block reader: runs of
every shape; nine buffer placements; the card's failures; the three wait ceilings and the run budget; a
slow channel; a held bus; an error flag at each byte in turn; the port found in seven states; the loan.

### 15.3 SCI3's own checks [host]

These check what a comparison cannot: cases today's driver handles differently by design, and sweeps over
every position.

Stream (seven checks; eight with sliced waits):

1. A byte lost at any of the 513 positions, with the channel behaving in each of three ways (1,539 cases),
   is an overrun, never data, and one reread delivers the block.
2. Two losses in a row end in a programmed reread. A stop over a damaged block still stops the card.
3. A reception that stalls ends as an overrun at its poll ceiling and is read again.
4. A framing error tried at each of 650 programmed bytes latches the fault, clocks nothing more, and a
   fresh claim reads on.
5. A module that does not come back from its reset latches the fault. Nothing is clocked or touched until
   the release.
6. A claim that cannot take the fast setting hands the port back. A held port is not claimed twice. The
   release restores every setting.
7. A block read by the channel and the same block read by programmed bytes are the same 512 bytes.
8. With sliced waits: every budget from one byte up gives the same blocks and the same bytes on the card.

With revival, checks 4 and 5 give way to one: a fault costs one reread, three in a row are allowed, the
fourth ends the read.

Block, Virtual VMU On (seven checks; eight with retry):

1. A bus held at any of 512 bytes for three lengths below the poll ceiling (1,536 cases) costs no byte.
2. A channel that stops storing ends the capture in a latched fault, with the channel given back.
3. A channel found enabled, unacknowledged or with its interrupt armed is left exactly as found.
4. The capture masks interrupts while it borrows the channel and always puts the mask back.
5. A claim that cannot take the fast setting hands the port back. The release restores every setting. SPTR
   is never touched.
6. The lent table refuses the slow rate: no byte is clocked and the fault is reported.
7. A capture that fails while the port is lent returns with the fault latched and clocks nothing more.
8. With retry: a failed check or token is read again up to three times, the last two by programmed bytes.

Block, Virtual VMU Off (five checks; six with retry): checks 2 to 5 above, and in place of check 1 the
delivered unpaced behaviour: a bus held past a byte at any of 511 positions ends the read in a latched
fault, never in data.

All of them pass in all ten builds (`evidence/sci3-spec/outputs/host-check.txt`).

### 15.4 Deliberate faults [host]

`evidence/sci3-spec/mutate.py` plants 48 faults in the sketch, one at a time. A fault counts as caught
when the host check fails in a check: a transcript differs, an own check fails or the model stops the
run. A fault that only fails to compile does not count. 48 of 48 are caught
(`evidence/sci3-spec/outputs/deliberate-faults.txt`).

| Part | Faults |
|---|---|
| The claim and the release (8) | the claim does not wake a stopped module; takes a busy port; does not check the fast setting; wakes before it has decided; has written before it refuses; writes SPTR. The release forgets the bit rate; writes SPTR. |
| Programmed bytes and commands (6) | a byte's error not latched; a byte taken before it arrived; CMD12 without its stuff byte; the stop without the busy wait; the stop's answer ignored; a standard-capacity card addressed in blocks |
| Reception and hand-back (10) | a block accepted without its tail byte; accepted unfinished; published unchecked; the channel not given back; no module reset; the kept block overwritten; a foreign channel stopped; no pin latch; the tail byte dropped; SPTR not saved at open |
| The state other programs read (4) | two states renumbered; the old resume number used; the areas' addresses cached; a dead field written |
| The capture (9) | the paced feed not waiting; the unpaced feed clearing an unread flag; one byte short; unmasked; the mask left set; the channel looked at unmasked; the count one short; the channel's source address not put back; a failure not latched |
| The block reader (4) | a finished run not stopped; bytes not charged to the budget; the card's last answer not kept; the failed command not kept |
| The loan (2) | the bit order forgotten; the worker's clock not advanced |
| The options (5) | revival without a limit, touching a stopped module, clearing another program's fault; a spent budget leaving the card selected; retries never programmed |

### 15.5 What the build does with them [design]

1. **The model and the checks become repository tests.** The model and the two check programs go to
   `tests/` as repository code. They build today's driver from the tree for the comparison, with the
   flags the readers give it, so a later change to the old driver that SCI3 should follow shows up as a
   difference.
2. **They join `make test`**: the eight comparisons and the ten own-check builds. The whole host check
   takes about 17 seconds on the container that wrote this spec [count].
3. **The deliberate faults get a target of their own**, outside `make test`: about three and a half
   minutes on four jobs [count]. `mutate.py` replaces exact text, and refuses to run when a text to change
   does not occur exactly once. The build points each fault at the real file. A fault that no longer
   applies is replaced by one that plants the same mistake, not dropped.
4. **Anything the build writes that this spec does not name** gets a scenario or a fault that covers it.
5. **The scheduler on SCI3.** This was not tried for this spec. The repository's scheduler tests compile
   `sci_stream.c` and model the bus as two callbacks, with their own `kui_sci_sd_healthy`
   (`tests/sci_stream_model.h` L330-351), so they cannot take `sci3.c` as they are. For the first family
   the build makes the twin of the stand-alone reader's demand proof (section 13.1): the same scheduler
   and the same test file, with `sci3.c` on the SCI3 model. Its expectations may change only where
   difference 6 changes a counter: a lost byte counts as OVR, where the old engine counts FIX, a DMA block
   and a CRC error. Each changed expectation is listed in the commit with that reason. If the twin needs a
   change to the scheduler, or an expectation changes for any other reason, that is a stop.
6. **The old driver's tests stay** (section 13).

## 16. Commits [design]

Nothing in this spec is built by its own pull request, which holds documents and evidence only.

| # | Commit | What it adds | What it must show |
|---|---|---|---|
| 1 | SCI3: the driver and its host tests | `src/experimental/sci3/sci3.c` (sections 5 to 9 and 11); the model, the two check programs, the runner and the deliberate faults under `tests/`; targets `test-sci3` (in `make test`) and `test-sci3-faults` in the top-level `Makefile` | The eight comparisons are identical, the own checks pass in all ten builds, every fault is caught. The reader-inputs digest is unchanged. |
| 2 | `KUI_SCI3` for the stand-alone New reader | The switch in that family's recipes (12.2), the marker, the twins of 13.1 | The three proofs of 12.3. The inventory of section 13. The budgets of section 14 on the reader the recipe builds. Every accepted reader rebuilt to its delivered bytes before the new digest is recorded. |

Commit 1 adds files that no reader links, so it changes no reader's behaviour. Commit 2 changes recipes
and is one behaviour change: with the switch off, nothing; with it on, one reader's driver.

**Amended 20 December** [design]. The first plan split commit 1 into three (the port, the stream, the
block reader). The check programs drive the port through the stream and the block reader, so a port-only
file would have needed a check program of its own, duplicated by the next two commits, and would have
compiled with unused functions. No reader links the file in any of them, so one commit is still one
behaviour change: none.

Records, this spec's amendments and evidence go in commits of their own, apart from these two.

Later, one commit each, each after the owner's decision on the stage before it: the switch for the
Standard readers; for the combined Background module; for Plain Background; sliced waits; revival; retry;
any hardening of section 11.4 the owner picks. Turning the switch on in a delivered recipe is never part
of these commits. It is the owner's decision after that family's console stage (question 1).

## 17. Console stages [design]

No stage is requested by this spec. They are what the build leads to, one family at a time. Each stage is
prepared after reading [`accepted-progress.md`](accepted-progress.md), as the rules ask.

**Amended 20 December (afternoon)** [owner; record]. The owner chose to skip stage 2 and go to SCI4 for
the Standard reader. Its console stage is section 13 of [`sci4-spec.md`](sci4-spec.md), which replaces
17.3 below. What that spec found and 17.1 and 17.3 did not have:

- One Standard module, `retail-boot.kui`, serves both Virtual VMU settings. It is built from
  `Makefile.vmu-native-vmu-lite-paced`, not from `Makefile.dc`.
- With Virtual VMU On, K-UI starts a Standard module only if its binding names it. Such a stage needs a
  K-UI built for it, so "K-UI is not changed" (17.1) holds for Virtual VMU Off only.
- A reader built from today's source differs from the installed one in more than the driver. The
  delivered readers are replays of older revisions. Such a stage needs one control launch from the same
  commit.
- The K-UI on the console was `8132389774cc`, a delivery of the regular-games line that
  `docs/gui-lines.json` on Main did not name. A package's README has to take the build from the line that
  delivered it. Stage 1's record is amended.
- SCI3's capture should get one more flag read before its Standard reader runs on a console
  (`sci4-spec.md` section 17, finding 1).

### 17.1 What every stage has in common

- **A test package of its own.** A manual-copy ZIP that holds only the module under test, with an exact
  inventory of what it changes and what it leaves. It never replaces the `f8807cb16561` candidate.
- **K-UI is not changed.** The package is a module-only delivery: `python3 tools/check_gui_lines.py
  --installed-has ...` shows that the installed K-UI has what the module needs, and the README names the
  build that the Diagnostics page's first line should show. The owner checks that line before the run and
  is not asked for a photo of it.
- **VGA.** Main is merged into the build's branch first. The module uses the shared stage of its recipe,
  `make test-game-vga` passes, and the linked catalog and the handoff are checked in the module the GUI
  selects.
- **Which module ran.** The record names the module's path, build and payload CRC, not only K-UI's label.
- **One launch per game.** At most two controls in a run. The README says why each control is there.
- **A stage ends with a record and a decision.** The record goes under `docs/` in a commit of its own. The
  owner then decides whether that family's delivered recipe turns the switch on.

### 17.2 Stage 1: the stand-alone New reader

**Amended 20 December, as built** [design; count]. `Makefile.native-standalone-stream-report` no longer
links on this Main: with today's driver the report's 128 bytes do not fit (the resident ends 96 bytes
into its guarded stack). The stage therefore uses the test recipe of 12.2: the SCI3 module is the
delivered stand-alone reader with SCI3 and the counters; the control is the delivered recipe unchanged,
without counters, because they do not fit beside today's driver. The control still gives the timing and
the play on the same card and day. The counters are judged against the record instead of a control:
FIX, AHEAD and DEFER 0; CRC, TOK and FOR 0 expected, and any that is not is read before a decision; OVR
as a share of blocks not above 5%, twice the 2.5% the older Background reader lost on Dead or Alive 2
([`games-background-reader.md`](games-background-reader.md) L243-247) [record]. The rest of the pass
rule stands.

- **Module.** `Makefile.native-standalone-stream-report`, which is the stand-alone New reader with the
  reader's own counters on its return screen. Two builds of it: with `KUI_SCI3=1`, and with the switch
  off as the control.
- **Why a control.** The counters differ between two launches of the same game. The control gives
  today's driver's counters on the same card, the same game and the same day. It is the only control.
- **Game.** Dead or Alive 2. By the record, the combined module refuses it in the proof the launcher
  repeats, so K-UI starts it on the reader-only New module
  ([`native-general-candidates.md`](native-general-candidates.md) L98-108) [record]. Its launch report
  names "Background New (X), no virtual VMU" and the stand-alone module's path. If the installed K-UI
  starts it on another module, the owner picks a game that K-UI starts on this one (question 3).
- **The run.** Two launches: the control module, then the SCI3 module. In each: play a few minutes that
  include a load, press A+B+X+Y+Start to reach the return screen, and photograph the whole screen with
  the build line and the three `SD` rows, as the stream-control package asked
  ([`native-stream-control-README.md`](native-stream-control-README.md) L63-76).
- **Time** [owner, 20 Dec]. The owner's video of each launch also gives two times per driver: from the
  launch in K-UI to the game's first screen, and one load inside the game, the same one in both
  launches. No extra launch is asked for. The same speed is expected (section 2.2). The record gives
  both pairs of times.

Predictions for the SCI3 launch [inference from sections 7.9 and 9.2]:

| On the return screen | Predicted |
|---|---|
| `SD FIX AHEAD DEFER` | 0, 0, 0. The base never counts them. |
| `SD OVR CRC TOK FOR`: OVR | As a share of blocks, about the control's OVR + FIX as a share of its blocks. The older Background reader lost a byte in 2.5% of Dead or Alive 2's blocks ([`games-background-reader.md`](games-background-reader.md) L243-247) [record]. |
| CRC | About the control's CRC less its FIX: today each repaired block is also refused as a CRC error. Close to 0. |
| TOK, FOR | As the control. 0 is expected. |
| `SD DMA PIO CMD KEEP`: CMD | As a share of blocks, about the control's. A lost byte costs one restart in both drivers. |
| PIO | As a share of blocks, about the control's. The same two rules decide it in both drivers: the scheduler asks for programmed bytes from the second failure in a row, and a block is programmed when channel 1 is in use. |

The stage passes when the game plays as in the control by the owner's judgement, no load is clearly
slower than in the control, no stop page appears,
FIX, AHEAD and DEFER are 0, CRC, TOK and FOR are not above the control's, and OVR as a share of blocks is
not above twice the control's OVR + FIX as a share of its blocks. Where the control's share is under 1
block in 200, the limit is 1 block in 100 instead: with so few lost bytes, twice a small count says
nothing.

### 17.3 Stage 2: the Standard readers

- **Modules.** Standard with Virtual VMU On (`Makefile.vmu-native-vmu-lite-paced`) and Standard with
  Virtual VMU Off (`Makefile.dc`), each built with `KUI_SCI3=1`.
- **Game.** Skies of Arcadia, because the paced capture was accepted on it: the second fight, the save
  point, a save, a reboot and a load ([`native-skies-read-fix.md`](native-skies-read-fix.md) L6-10)
  [record].
- **The run.** One launch with Virtual VMU On: play to a save point, save, power off, start again and load
  the save. That exercises the capture, the loan, the lent table and the release. One launch with Virtual
  VMU Off: play through the same part.
- **No control launch.** The installed reader's accepted behaviour is the baseline. If a launch fails,
  the first follow-up is the same launch on the installed module, to tell the driver from the card.
- **Passes** when both launches play as the installed reader does, the save is written and loads after
  the power cycle, and no stop page appears.

### 17.4 Stage 3: the combined Background module

- **Module.** `Makefile.vmu-native-background-compact` with `KUI_SCI3=1`: the New and the Legacy reader
  with the virtual VMU.
- **Games.** One that K-UI starts on New (X) with the virtual VMU and one on Legacy (Y), chosen from
  `accepted-progress.md` when the stage is prepared.
- **The run.** One launch each: play, save to the virtual VMU, power off, start again and load. The save
  exercises the scheduler's loan and the worker's claim and release.
- **Passes** as stage 2 does.

### 17.5 Stage 4: Plain Background

One game that the installed K-UI starts on the Plain Background reader (`Makefile.dc`), one launch. If
K-UI starts no game on that reader, the stage is dropped and that reader stays on the old driver.

Not planned: CD music, which stays on the old driver by the 15 December rule, and Windows CE, which is
its own spec.

### 17.6 If a stage fails

| Seen | What it points at | Next |
|---|---|---|
| A stop page or an I/O error at the first read | The claim, the fast setting or the first command | The page's photo. A page that names the failing step needs tracing only. No second launch is asked for. |
| The game starts, then hangs or stutters where the control did not, and OVR is far above the prediction | Receptions lose bytes more often than under today's driver, or a reread repeats | The counters decide which: OVR and CMD high together is the reception; PIO high is the fallback being used. |
| CRC above the control's | Whole blocks arrive wrong: the bit order, the tail byte or the capture | The stage fails. SCI3 is not adoptable for that family as built. |
| TOK or FOR above the control's | The token wait, or channel 1's ownership | Diagnosis before any rebuild. |
| A save fails (stages 2 and 3) | The loan: the claim, the lent table, the release | The lease's result on the page. |
| Reads fail after a save | The release did not restore the port, or a fault stayed latched | The page's port fields. |
| No picture on VGA | Not SCI3: the stage's VGA code | Check that Main was merged and `make test-game-vga` ran (17.1). |

A failed stage changes nothing on the console: the installed module is put back and the delivered
recipes still have the switch off.

## 18. What stays unmeasured

- **Nothing of SCI3 has run on a console.** Every result here is a host check on a model or a count from
  the compiler and the linker.
- **The model is not the hardware.** It holds what today's driver and the records show. A hardware
  behaviour that neither shows is not in it.
- **The sketch is not the build.** The byte and stack counts are of a sketch linked into copies of the
  readers. The build's file will differ. Section 14.2 sets the allowance and the stops.
- **The readers were not built by their recipes.** The sketch was put in by repeating each reader's own
  compile and link commands (`evidence/sci3-spec/sketch_into.py`). The steps a recipe runs after the link
  (symbol tables, packaging) were not run on a sketch reader.
- **The gates were not run.** Only the stack measures were reproduced (section 14). The list in section
  13 comes from a search, and each switch commit completes it first.
- **The save worker's stack gates were not run.** Three lent functions are deeper on the worker's stack
  with the sketch (section 14.1). The room is on record for the Standard profile only.
- **The scheduler was linked with the sketch, not run with it.** Its host tests were not tried against
  the sketch (section 15.5).
- **The options' callers are not designed**: when the scheduler would set a wait budget, and what a game
  sees while a wait is pending (section 11.1).
- **Hardening costs** marked with a revision in section 11.4 were measured on earlier revisions of the
  sketch. Pacing in the Virtual VMU Off reader and an SPTR restore were not counted.
- **The waits' times** in section 9.3 are byte counts turned into time. The status-read ceilings are not
  timed.
- **How often a hand-back fails on the console** is not on record. Neither is the state in which a
  launch finds the SCI ([`evidence/sci-game-loading-review-2026-10-01.md`](evidence/sci-game-loading-review-2026-10-01.md)
  L50). SCI3 keeps today's order at the claim, so it does not depend on the answer.
- **Whether a smaller reader helps a game that fails today** is not shown by anything here. The spec
  shows the room, not what the room buys.
- **Not examined at all**: CD music, Windows CE, ZSO and LZO, Smash, the launch stages and the save
  worker's own card code. They are out of scope and keep the old driver.

## 19. Effort per step [AGENTS.md, 14 December table]

| Step | Effort | The table's reason |
|---|---|---|
| The build: commit 1 | High | A build from a spec. |
| The build: the switch commit with its twins and proofs | High | A build from a spec. |
| The independent read of the build | High | The independent read. |
| A stage's test package and its record | Medium | Packaging, recording results. |
| A console stop whose page names the failing step | High | It then only needs tracing. |
| A console stop or hang whose cause the page does not show | Max | A console stop whose cause the page does not show. |
| The short spec for sliced waits' scheduler side | High if it reuses the Windows CE precedent (`KUI_SCI_STREAM_TOKEN_SLICED`); max if it needs a mechanism without one | Reuse of accepted machinery, or not. |
| Commits, evidence copies | Low | Housekeeping. |

Fable: only with the owner's go-ahead, and by that table only after Opus at max has tried and the answer
is still unsettled. This spec was written on Fable at max by the owner's choice of 19 December.

## 20. Open questions for the owner

Questions 2, 3 and 7 were answered on 20 December, and their answers are below. The others are open.

1. **The 15 December rule, family by family.** After a family's console stage, does its delivered recipe
   turn `KUI_SCI3` on? Nothing in this spec or its build turns it on. Recommended: decide after each
   stage's record, never ahead of it.
2. **How the new file states its sources.** SCI3 repeats sequences of `sci_stream.c`, which is the
   project's own, and of `sci_sd_bus.c`, `sd_reader.c` and `retail_sd.c`, which are BSD-3-Clause
   adaptations of KallistiOS files and name their authors. Recommended: the header names those four files
   and the SH7750 hardware manual as its sources, in plain words. Whether a file written from this spec
   must also carry the KallistiOS notices is a licence question. This spec does not answer it, and the
   build should not guess: the owner decides before commit 1.
   **Answered, 20 December** [owner]: "SCI3 is our own design, so just credit me, Michael Goers." The
   header credits the owner alone (section 12.1).
3. **The first family and its game.** Recommended: the stand-alone New reader with Dead or Alive 2. It
   has no loan and no worker, its counters show on the return screen, and no save depends on it.
   **Answered, 20 December** [owner]: "Do it", to the build with its switch for one reader, to the gates
   on that reader and to the console stages as listed.
4. **The launch stage's card initialisation.** It stays on the old driver in this spec. Recommended: leave
   it there. It runs once before the game, it is not resident, and it has no room problem.
5. **Hardening.** Section 11.4 lists five items with their cost. Recommended: none before stage 1's
   result, so that the first console run tests the smallest change.
6. **Sliced waits.** They are the step that addresses input lag. Recommended: after the base has passed
   its stage for a family, as a short spec of their own.
7. **Model and effort for the build.** By the 14 December table the build and its independent read are
   high effort. Which model is the owner's call.
   **Answered, 20 December** [owner]: "I think all you need is Opus high, but select whatever you think
   you need". The build runs on Opus at high effort.
