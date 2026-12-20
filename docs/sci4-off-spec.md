<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: SCI4 for the Standard reader without the virtual VMU

Written 20 December 2026 (CST). **Not built. Not run on a console.** For a build at high effort.
A short spec: it adds one reader to [`sci4-spec.md`](sci4-spec.md) and says only what differs. "SCI4 spec"
and "SCI3 spec" ([`sci3-spec.md`](sci3-spec.md)) name those documents' sections. The base is branch
`claude/project-thread-f3qmr9` at `5a18ab43`. The evidence is in
[`evidence/sci4-off-spec/`](evidence/sci4-off-spec/README.md): a sketch as a patch, its counts, the host
model's results, 77 deliberate faults, four faults against the linked module's gate, and the record of what
the console said about the Virtual VMU On test the same afternoon.

Tags: [code] this repository's source at `5a18ab43`; [record] a delivery or console record under `docs/`;
[console] run on a console; [host] host-checked: the host model, or a host run of this repository's own
code; [count] counted from the compiler's or the linker's output; [estimate] arithmetic on records and
counts; [inference]; [design] a choice made here; [owner] the owner's words. Nothing of SCI4 has run to a
result on a console. A [console] tag below belongs to software that is delivered today, or to the Virtual
VMU On test where it says so.

## In short

- **The owner's request** [owner, 20 Dec, 2:14 PM CST]: "VMU On now, Off reader after". This is the Off
  reader.
- **Why this reader** [code; console]. With Virtual VMU Off a Standard launch loads
  `KUI/apps/games/retail-physical.kui`, a different module from the one SCI4 was built into. It is the
  reader behind this morning's Dead or Alive 2 page (COST16 1,104). It is also the only Standard reader
  that runs Dead or Alive 2: with Virtual VMU On K-UI refuses that game before any reader starts
  (section 2).
- **What it is** [design]. The same switch, `KUI_SCI4`, in the same file. No new file, no new state.
- **What it costs, measured on the sketch** [count]. In this reader's SCI resident:

  | | Today's SCI | SCI3 | SCI4 |
  |---|---:|---:|---:|
  | Code, bytes | 11,144 | 10,116 | 10,356 |
  | Free room, bytes | 12 | 1,016 | 792 |
  | Reader's stack, of 1,232 | 1,108 | 944 | 976 |

  SCI4 is 240 bytes larger than SCI3 and 788 bytes smaller than today's driver. Today's reader has 12
  bytes free; with SCI4 it has 792, room for 66 more map slots of 12 bytes. Section 3 has every figure.
- **What it changes** [design]. Two things about one block of 512 bytes, the two that SCI4 already has:
  1. The serial port is asked to deliver the bytes in the order the card sends them, so nothing is turned
     round afterwards.
  2. The block's check (its CRC16) is taken while the bytes are still arriving: one byte of check for
     every byte asked for, read from memory a few bytes behind the wire.

  The asking itself is exactly today's in this reader: the next byte is asked for as soon as the port
  can take it. This reader never waited for a byte to be stored before asking for the next, and SCI4 does
  not start to. So a game that keeps the bus for longer than one byte during a read still ends that read
  in a fault, as today (section 6.5).
- **What it should buy** [estimate]. About 11 to 14% less time per sector: a COST16 of about 950 to 985
  against this morning's 1,104, which is 1.89 to 1.96 ms per sector against 2.19, and 80 to 83% of what
  the wire allows against 71%. The reader's own rule grants a fourth sector per step on a moving screen at
  1,048 or less. None of this is measured (section 4).
- **What it rests on** [console; record]. The same as SCI4: the owner's console has delivered bytes in the
  card's order when asked (Toy Commander Test 74), the reader asks again with the first data token and
  uses the fast path only after a yes, and a count read before a read of memory says how much has landed
  (the stream's rule, on the console since October).
- **Host checks** [host]. Today's unpaced reader and the sketch give identical records in all 40 scenarios
  (4,069 lines), wire bytes included. A store that comes late at any of 512 positions costs no byte and no
  check. 77 of 77 deliberate faults are caught, ten of them new, and 4 of 4 changes planted against the
  linked module's gate stop the build. The delivered test modules of the Virtual VMU On reader and of
  stage 1 rebuild to their recorded bytes with the sketch in the tree.
- **What the console has said so far** [console]. The Virtual VMU On test has not reached a result about
  SCI4: Dead or Alive 2 cannot run with Virtual VMU On at all, which this branch's test plan got wrong,
  and Skies of Arcadia went to a black screen on the SCI4 module with the control still to run
  (section 2.3).
- **What comes next** [design]. The build (two source commits and a record), then a module-only package:
  no K-UI change, three files. One console stage of two launches of Dead or Alive 2 with Virtual VMU Off,
  a control and SCI4, and a third on SCI3 alone only if the second stops (section 11).

## 1. Baseline, scope and rules

### 1.1 The base [code; record]

- **The reader.** `Makefile.dc`'s target `retail-physical` (L1112-1144). Its module holds four residents,
  embedded in the stage as plain bytes (`src/loader/retail_stage.S`, `.incbin
  "build/retail/resident-*.bin"`): SCIF, SCI, IDE and the plain Background reader. SCI4 concerns the SCI
  resident, `build/retail/resident-sci.elf` (SCI3 spec 1.2, last row). Its block capture is the unpaced one
  (SCI3 spec 8.1).
- **When K-UI loads it** [code]. With Background loading Off and Virtual VMU Off
  (`kui_native_standard_package`, `include/kui/native_standard_route.h` L17-19). K-UI admits it by two
  checks, the package layout and a capability record, and not by its bytes (`src/apps/games_retail.c`
  L254-280, L1380-1390). A rebuilt module therefore needs no K-UI change.
- **What is on the console.** This morning's return page shows `BUILD F8807CB16561`
  ([`evidence/sci4-spec/return-page-2026-12-20.md`](evidence/sci4-spec/return-page-2026-12-20.md)). That
  is the label inside the delivered `retail-physical.kui`; the delivered `retail-boot.kui` says
  `9e3295bcfaec` (`tools/build_vga_sd.py` L26-31, and the two files under
  `resources/distribution/apps/games/`) [host]. The owner confirmed that Virtual VMU was off and no VMU was
  in the controller [owner, 20 Dec]. The card's own file has not been read here: that it is the distributed
  copy is an inference from that label [inference].
- **"Today" in this spec's tables** is `make -f Makefile.dc retail-physical` at `5a18ab43`. It is not the
  delivered module, which is replayed from revision `e79da8ce` with a rebuilt stage
  (`tools/build_vga_sd.py`; `resources/distribution/apps/games/retail-physical.kui`, sha256
  `fa0ef218…`). The two differ less than their names suggest [host:
  [`distributed.txt`](evidence/sci4-off-spec/distributed.txt)]: **all four residents hold the same code and
  data.** Every differing run is the version text (`2.0.0` became `3.0.0-rc.1`, four bytes more with its
  padding), the build text, or an address that moved by those four bytes: 26 runs in the SCI resident,
  none of another kind in any of the four. What does differ is the stage in front of them, 56,504 bytes
  in the distributed module and 58,152 today: it has gained the leftover clear, the 60 Hz catalog and the
  low keep since, by the texts it holds (the same file;
  [`startup-fixes-every-reader.md`](startup-fixes-every-reader.md),
  [`freestyle-low-keep-spec.md`](freestyle-low-keep-spec.md)).
- **SCI3 and SCI4 as built**: `src/experimental/sci3/sci3.c` at `5a18ab43`, with SCI4 for the paced capture
  ([`evidence/sci4-build/README.md`](evidence/sci4-build/README.md)). SCI3's block profile has not run on a
  console in any reader. Stage 1 ran its stream.

### 1.2 Scope [design]

One function changes, `capture`, in the build that has `KUI_SCI4` and not the paced capture. Two helpers
(`crc16`, `flag`) get an attribute in that build. The guard and the markers follow (section 8.1).
Everything else in `sci3.c` is unchanged, and every other build of the file compiles to the bytes it has
today (section 9.3).

Not in scope, and not edited: pacing this reader's capture (section 13), the reader's step pacing
(`src/core/retail_pace.c`), its image layer, the GD service, the launch stage, the three other residents,
K-UI, the Virtual VMU On reader, and every delivered recipe.

### 1.3 Rules this spec works under [AGENTS.md; owner]

As SCI4 spec 1.3, all of them. In particular: `KUI_SCI4` stays off in every delivered recipe; the
reader-inputs digest stays `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273` (it printed
unchanged with the sketch in the tree [host]); the `f8807cb16561` candidate is not changed or replaced; one
behaviour change per source commit; at most two controls in a console run; every SD block keeps its CRC
check; do only what the step names.

## 2. Corrections, and what the console has said since

### 2.1 What the SCI4 spec got wrong [code; host]

The first is already in [`sci4-test-delivery.md`](sci4-test-delivery.md); the others are new here. The
SCI4 spec carries a note at each place.

1. **Two Standard readers, not one** (SCI4 spec 1.1). `retail-boot.kui` serves Virtual VMU On only. With
   Virtual VMU Off K-UI loads `retail-physical.kui`. Build `f8807cb16561` on the console is the second
   one's (1.1). Which build of `retail-boot.kui` the owner's card held before the test is not on record here.
2. **This morning's 1,104 belongs to this reader**, with its unpaced capture. So SCI4 spec 4.3's "the
   pacing takes less than about 40 µs" compared two unpaced readers and says nothing about pacing: what
   the paced capture costs has never been measured. The 43 µs between K-UI's block reader (418.5 µs) and
   this reader's block (about 462 µs) are the image layer's copy and the step's commands. SCI4 spec 5's
   estimate was made from this reader's number for the other reader; section 4 below makes it for this
   one. For the Virtual VMU On reader there is no baseline on record at all.
3. **Dead or Alive 2 cannot run with Virtual VMU On** (SCI4 spec 13.3 as amended; the package's README).
   K-UI gives a Standard launch the virtual VMU only for a game whose SDK family it recognises
   (`src/apps/games_retail.c` L2203-2207), and it does not recognise this game. That is K-UI's answer,
   before any reader runs, on any driver [console, 2.3]. The Virtual VMU On stage's game is Skies of
   Arcadia alone.
4. **SCI4 is now defined for the unpaced capture** (SCI4 spec 9.1, 9.2): section 8.1.

One deviation from the SCI3 spec, with its reason: SCI3 spec 13.2 names `kui_retail_sd_read_run` as the
frame the layout gate asks for in place of the old engine's. In this resident the compiler makes SCI3's run
reader part of the image reader, as it did in the Virtual VMU On reader, where forcing it out of line cost
180 bytes ([`evidence/sci3-standard-build/README.md`](evidence/sci3-standard-build/README.md)). The gate
asks for `kui_sci_sd_acquire` instead (section 8.3).

### 2.2 The virtual VMU routes are shelved [record; owner]

Not seen when the Virtual VMU On test was planned: on 6 December the owner shelved the virtual VMU routes,
the Standard one among them, as "half-baked and only implemented for a handful of games"
([`shelved.md`](shelved.md); [`evidence/startup-fixes-round-1/console-2026-12-06.md`](evidence/startup-fixes-round-1/console-2026-12-06.md)).
The same day's record has every game booting on this reader, Monaco excepted. So the reader of this spec
is the one with a working baseline, and the Virtual VMU On reader is a poor place to judge a driver.

### 2.3 The Virtual VMU On test, 20 December [console]

[`evidence/sci4-off-spec/console-2026-12-20.md`](evidence/sci4-off-spec/console-2026-12-20.md) has the two
diagnostics files and the owner's words.

- Under the installed K-UI the test modules were refused, as they must be: only the test K-UI knows them.
- Under the test K-UI the SCI4 module was admitted. Dead or Alive 2 was then refused by K-UI (2.1, item 3).
- Skies of Arcadia on the SCI4 module: "gets past Bootstrap to a black screen" [owner]. No file covers it.
- The owner was asked for one launch of the control module on the same game. Not known as this is written.

**What it says about SCI4: nothing yet.** Both modules of that package are built from today's source of a
shelved reader, whose stage and save worker differ from the delivered module's. A black screen is not the
reader's own failure page, which is dark blue and restores the display. If the control goes black too, the
cause is in that source or in the route. If the control plays, the cause is in the new driver, in SCI3's
block base or in SCI4's step, and this reader's stage tells the two apart with its third module (section
11). One suspect was looked at on the host and ruled out: SCI4's answer and the save worker's lease do not
share a field (the record's last item).

## 3. What it costs [count; host]

The SCI resident of `retail-physical.kui`, built three ways from one tree by the test recipe
([`modules.txt`](evidence/sci4-off-spec/modules.txt), [`sizes.txt`](evidence/sci4-off-spec/sizes.txt)):

| | Today's SCI | SCI3 | SCI4 |
|---|---:|---:|---:|
| Code, bytes | 11,144 | 10,116 | 10,356 |
| BSS, bytes | 3,156 | 3,176 | 3,176 |
| Free under the hook stack, bytes | 12 | 1,016 | 792 |
| Map slots that would fit (64 today, 12 bytes each) | 65 | 148 | 130 |
| Reader's stack, the layout gate's sum, of 1,232 | 1,108 | 944 | 976 |
| Instructions in the whole module, the instruction gate's count | 28,554 | 28,120 | 28,229 |
| Module payload, bytes | 102,672 | 101,644 | 101,884 |

- SCI3 to SCI4, each function measured from its address to the next one's: `ask` +44 bytes, `capture`
  +552 (it is a function of its own now), the run reader 1,028 to 668, and 4 bytes in
  `kui_retail_resident_init`, whose calls no longer reach by a short branch. Together +240. The sizes the
  symbols carry (1,072 to 728 for the run reader) add up to +252: they count bytes that the linker's
  relaxation took out. `sizes.txt` has both lists.
- "Today" is byte-identical to `make -f Makefile.dc retail-physical` from the same tree: module, SCI
  resident and stage (`cmp`).
- The three other residents and the stage's code are the same bytes in all three modules.
- These are the sketch's counts. The build's stop rules are in section 12.3.

## 4. Where a block's time goes in this reader, and the estimate

### 4.1 What is on record [console; record]

SCI4 spec 4.2's table, read for the right reader (2.1, item 2):

| Figure | Value |
|---|---|
| The wire | 0.64 µs per byte; 330 µs for a block with its token and CRC bytes |
| This reader on Dead or Alive 2, this morning | COST16 1,104: 2.19 ms per sector. At 4.74 blocks per sector (a 3-sector step) about 462 µs per block, 71% of the wire's limit; 440 to 475 on the other readings of that number (SCI4 spec 4.3) |
| The same loop in K-UI's own build: bit turning and check | 68.42 µs per block |
| The stream's check | 54.5 µs per block |

The check has never been timed in this reader itself. It runs after the channel is given back, with
nothing on the wire (SCI3 spec 8.2).

### 4.2 The estimate [estimate]

Per block: the check's 55 to 68 µs leave. Of those, 2 to 4 µs come back as the 16 cache-line fetches that
the check does today and the reader's copy does afterwards (SCI4 spec 5), and about 1 µs as the check's
tail and three more register writes (section 5). Net about 50 to 65 µs of about 462: **11 to 14%**.

| | Today | SCI4, estimated |
|---|---:|---:|
| One block, µs | about 462 | 397 to 412 |
| Share of the wire's limit | 71% | 80 to 83% |
| COST16 | 1,104 | about 950 to 985 |
| One sector, ms | 2.19 | 1.89 to 1.96 |
| Moving screen: sectors per step (4 at 1,048 or less) | 3 | 4 |
| Still screen: an 8-sector step | 17.5 ms, longer than a frame | 15.1 to 15.7 ms, inside one frame |

The threshold of 1,048 needs 23 to 24 µs of the 462. Nothing is added for a wait between bytes, because this
reader has none to shorten. The other readings of the 1,104 (440 to 475 µs per block) move the COST16
range to about 940 to 990. What a player sees is not predicted, as SCI4 spec 5 says.

### 4.3 What could eat it [count; estimate]

The check now shares each byte's 0.64 µs with the wire. If the CPU's work per byte, averaged over four
bytes, stayed under 0.64 µs, the wire would never wait for it. Counted in the linked capture
([`capture-paths.txt`](evidence/sci4-off-spec/capture-paths.txt)):

| Per byte | Instructions | Registers and memory | Estimated |
|---|---:|---|---:|
| Three bytes of four | 36 | one SSR write, one SSR read | 0.22 to 0.32 µs |
| Every fourth byte (a new word) | 46 | the same, one TCR read, one read of memory past the cache | 0.44 to 0.59 µs |
| Average | 38.5 | | 0.28 to 0.39 µs |

The times assume 5.6 ns per instruction (inferred from the check's figures of 9 November: 118 and 93
instructions per word at 85 and 67 µs per block, [`armada-movie-timing-test.md`](armada-movie-timing-test.md)
L166-167 and L195-197), about 150 ns for a read past the cache (SCI4 spec 7.2) and 10 to 60 ns for a
register access, which is on no record. If the
average were over 0.64 µs by some amount, every block would take 512 times that amount longer and no byte
would be lost (6.4). To cancel the whole gain the average would have to be about 0.75 µs, nearly twice
the estimate's upper end. A COST16 between about 985 and the control's would point here first.

## 5. The design [design]

### 5.1 What changes, in one view

| Step of one block | Today and SCI3 in this reader | SCI4 in this reader |
|---|---|---|
| The token | waited for | as SCI4 (SCI4 spec 6.4): asked with the order request until the console has said yes |
| Before the capture | | SCR = 0, SCMR = SDIR, as SCI4 (SCI4 spec 6.6) |
| Each of 512 bytes | wait for TDRE; SSR = 0x7c | the same two, and between them and the next wait: one byte of CRC16 |
| The capture's end | the channel's end, DMAOR, TCR = 0, TEND | the same, then the check's last bytes |
| After the capture | turn 512 bytes, compute the CRC16 (55 to 68 µs) | nothing |
| Without a yes from the console | | every block by programmed bytes, as SCI4 (SCI4 spec 7.4) |

`AS_SENT`, `ask`, `data` and `block512` are SCI4's, unchanged (SCI4 spec 6.2 to 6.5). So are the capture's
frame, its request for the order before the channel's registers are written, SCMR = 0 right after SCR = 0
at its end, and the read of SSR after the transmitter is on again.

### 5.2 The feed

The block's words are read through the uncached alias of main memory (the buffer's physical address with
0xa0000000), never through the cache. `taken` counts the bytes the check has taken; `word` holds the
bytes of the current word that are still to take.

Wait for TDRE (at most 10,000 reads; an error flag fails). TDR = 0xff. Then, 512 times:

1. SSR = 0x7c. One more byte is clocked.
2. If `taken` is a multiple of 4: read TCR. If the channel has counted the next four bytes
   (`taken + 4 <= 512 - TCR`), read their word from memory. If not, skip step 3 this time.
3. Take the low byte of `word` into the CRC16, shift `word` down by a byte, `taken` + 1.
4. If this was the 512th clock, leave the loop. Otherwise wait for TDRE as above.

The register writes that clock the bytes, and their order, are the delivered feed's (SCI3 spec 8.1): one
flag wait, TDR once, then SSR = 0x7c and a flag wait for each byte. Steps 2 and 3 use time in which that
feed only waits.

- **The check follows the wire and never holds it.** A word can be read once its fourth byte is counted,
  which is five or six clocks after its first byte was asked for. From then on the check takes one byte
  per clock, so it stays five or six bytes behind for the whole block.
- **If a store is late**, step 3 is skipped once and the check falls one byte further behind. It does not
  catch up, and the clocking does not wait for it.
- TCR is read once per word, not once per byte, and no register of the channel is polled.

### 5.3 The tail

The capture's end is today's: wait for the channel's end flag, require `(DMAOR & 7) == 1`, TCR = 0 and
TEND. Only after all of that held, and before the settle and SCR = 0: take the bytes from `taken` to 511
the same way, a word read from memory at each multiple of 4, and set bit 16 in the result (so that a block
whose CRC16 is 0, a block of zeros for one, is not read as a failure).

- TCR is 0 and the channel has ended: every byte has landed, so the tail needs no count.
- The tail is at least five bytes (5.2) and at most the whole block. Five bytes are about 1 µs. A whole
  block would be today's check without the turning, and happens only if no word was ever counted in time.
- The transmitter is idle and the card selected while the tail runs, as between any two bytes today. The
  card's two CRC bytes are asked for afterwards, as today.

### 5.4 The compiler is told three things

In this build only (`KUI_SCI4` without the paced capture):

- `crc16` and the flag wait are always in line (`BETWEEN_CLOCKS`). Left to its own choice the compiler
  makes a call there [host: `gate-faults.txt`, third row], which puts a call, a return and the saving of
  registers into every byte.
- `capture` is one function that is not inlined and not cloned, so that the linked reader's gate can read
  its body (8.3). As linked it is 552 bytes and calls nothing.

## 6. Why it holds

### 6.1 The card and the wire see today's block [host]

The comparison of the sketch with the delivered unpaced reader is identical in all 40 scenarios, 4,069
lines, wire bytes included ([`host.txt`](evidence/sci4-off-spec/host.txt)). The scenarios are SCI3's for
this reader (SCI3 spec 15.2).

### 6.2 A word the check reads has landed [code; console; inference]

The rule is the stream's, as in SCI4 spec 7.2: TCR counts a byte when its transfer is done, and a read of
memory past the cache waits for the bus, where the channel goes first. Here a word is read only after a
read of TCR has shown all four of its bytes counted. What is new against SCI4's feed is the unit, four
bytes at once, and that the count is read once per word.

If a read ever came before its bytes it would see what the buffer held before, the check would not match
the card's CRC16 and the block would be refused with `CRC`. It could not pass wrong data: the game gets
what memory holds after the capture, short of the 1 in 65,536 that every CRC16 leaves. A failed check
also withdraws the yes, so the next token is asked again (SCI4 spec 6.4).

The model holds the sketch to it: reading a word one byte early, or without looking at the count, is
stopped by the model and fails two builds' own checks (`sci4-off-word-ahead`, `sci4-off-count-unread`).

### 6.3 A late store costs no byte and no check [host]

1,536 cases: at each of the 512 positions a store held back for one, two or three of the status reads
by which the model lets time pass, less than a byte. Every block is delivered and every check fits. The
511 held-bus cases of the delivered unpaced reader, a bus held past a whole byte, end in a latched fault
and never in data, as delivered (6.5).

### 6.4 A slow CPU step costs time, never a byte [code]

With the transmitter on, the port clocks a byte only when one has been queued by clearing TDRE, and the
receiver shares that clock. If the CPU is late with the next clear, the clock rests between two bytes and
the card waits. That is how programmed bytes work in every reader today. So the check's work can stretch a
block and cannot damage it.

The work is uneven, 36 instructions for three bytes and 46 for the fourth. That needs no margin of its
own: the transmitter holds one byte in hand, so a long step is absorbed by the short ones around it, and
only the average over a word counts (4.3).

### 6.5 What stays as exposed as today [code; record]

The unpaced feed asks for the next byte without knowing that the channel has stored the last one. If
something keeps the channel off the bus for longer than a byte, the receiver overruns, the capture ends
with the fault latched, and the read fails with the reader's page. That is today's behaviour in this
reader and SCI4 does not change it, in either direction. It is on record for Skies of Arcadia, whose
battle read ended that way on the unpaced capture, and which the paced capture then got through
([`native-skies-read-fix.md`](native-skies-read-fix.md)). Section 13 says why pacing is not added here.

### 6.6 Faults [design; host]

Nothing new can fail silently. An error flag (overrun, framing, parity) is looked for in every flag wait,
512 times a block. The end checks are today's. A clocking fault that those could miss would leave TCR
above 0 or the CRC16 wrong. One clock too few, a clear without a read of the flag, the order left unasked,
the tail left out, taken early, or its words not shifted: each is a deliberate fault and each is caught
(9.4).

One thing has no console record: a clear of TDRE that lands at the very end of a byte, when the port is
neither clearly busy nor idle. The delivered feed can do the same at any byte, and the port's logic is
clocked. A fault there would show as one of the above.

### 6.7 The cache [design]

As SCI4 spec 7.2's last paragraph. The check reads memory; the reader's copy reads the same bytes through
the cache afterwards. That rests on the purge before the capture, which is today's and runs for every
captured block, and on nothing touching those lines in between: interrupts are masked for the whole
capture and the feed never uses the cached address. The gate holds the capture to the uncached alias (8.3).

## 7. Every difference [design]

Against SCI3 in this reader:

1. The token is waited for with the order request until a yes (SCI4's `data`).
2. SCR = 0 and SCMR = SDIR before the channel's registers; SCMR = 0 after SCR = 0 at the end (SCI4's).
3. The first flag wait stands before the loop. The sequence of register accesses that clock is unchanged.
4. Between a clear and the next flag wait: steps 2 and 3 of 5.2.
5. TCR is read in the feed, once per word. The delivered unpaced feed does not read it there.
6. The tail, between TEND and the settle.
7. No turning afterwards; `block512` takes the CRC16 from the capture's result (SCI4's).
8. Without a yes, every block comes by programmed bytes (SCI4's).
9. `capture` is a function of its own; `crc16` and the flag wait are always in line.

Against SCI4 in the Virtual VMU On reader:

10. No wait for a byte's store, so no `feed_read`, no credit bound and no `__kui_sci4_credit_max_polls`.
11. The check takes words, not bytes, and is five or six bytes behind the wire instead of one.
12. The check's last bytes are taken after the end checks, not inside the feed.
13. The port is never lent, so the lent table and its scenarios do not apply.

## 8. The switch, the markers, the recipe and the gate [design]

### 8.1 The switch and the markers

`KUI_SCI4` stays a make variable and a C macro, default 0, and still needs `KUI_SCI3=1` and the block
profile. It no longer needs the paced capture: the guard becomes `#if KUI_SCI4 && STREAM` → `#error`.

- With `KUI_NATIVE_VMU_SCI_RX_PACED=1` it is SCI4 as built, to the byte (9.3).
- Without it, it is this spec's capture.
- `__kui_sci4_resident` = 1 marks both. `__kui_sci4_credit_max_polls` is emitted only with the paced
  capture, whose wait it bounds.

### 8.2 The test recipe

`Makefile.retail-physical-sci4-test`, new. It includes `Makefile.dc` and builds its one module,
`retail-physical`, with the SCI resident's driver chosen by two variables:

| `KUI_SCI3` | `KUI_SCI4` | The SCI resident | The module goes to |
|---|---|---|---|
| 1 (default) | 1 (default) | `sci3.c` with `-DKUI_SCI3=1 -DKUI_SCI4=1` | `build/retail-physical-sci4-test/` |
| 1 | 0 | `sci3.c` with `-DKUI_SCI3=1` | `build/retail-physical-sci3-test/` |
| 0 | 0 | `Makefile.dc`'s own commands | `build/retail-physical-control-test/` |

- **Only the SCI resident's link changes**, by variables private to that one target: `sci3.o` stands where
  `sd_reader.o` stood, `retail_sd.o` and `sci_sd_bus.o` leave the list, and the export of the old run
  reader (`-Wl,-u,_kui_loader_sd_stream_next`) leaves the link. Windows CE, ZSO and LZO share those lists
  in `Makefile.dc` (L940, L1015, L1066) and are not touched. The recipe stops with an error if the three
  old files or the export are no longer in `Makefile.dc`'s lists.
- **A directory per driver** (`override RETAIL_PHYSICAL_DIR`), so `build/retail-physical/` always holds
  `Makefile.dc`'s own module.
- **The SCI resident has one fixed place**, `build/retail/resident-sci.bin`, because the stage names it.
  That is safe for one reason: `Makefile.dc` links every resident again on every run, since each
  resident's display object depends on the phony `force-build-id` (L236, L493, L833-869). The recipe makes
  `sci3.o` depend on it too. So no run of either recipe can pick up the other's resident or an object from
  other switches [host: `modules.txt`: `Makefile.dc`'s module is the same bytes before and right after the
  three test builds]. **If `Makefile.dc` ever stops forcing that relink, this recipe needs a stamp.** The
  build's record says so next to the recipe.
- **One goal.** Any goal but `retail-physical` is an error, and `.DEFAULT_GOAL` is set after the
  `include`, because `Makefile.dc` sets its own to `all` (L8).
- A recipe whose name holds "test" is not a reader input, so the digest does not move.

### 8.3 The layout gate's twin

`Makefile.dc` runs two gates on the module's directory (L1138-1139). The instruction gate needs no change
and passes. The layout gate, `tools/check_retail_loader_layout.py`, names the old engine and gets a twin
(SCI3 spec 13.2, last rows). It is not a reader input. For a resident without the markers nothing changes.

| The gate | With the SCI3 marker in the ordinary SCI resident |
|---|---|
| Required symbol `_kui_loader_sd_stream_next` | Must be absent. Without the marker it must be present, as today. |
| Fourth named stack frame, `kui_loader_sd_stream_next` | `kui_sci_sd_acquire` (2.1). The sum and its limit are unchanged. |
| | The markers anywhere else (SCIF, Windows CE) are refused. SCI4's marker without SCI3's is refused. |
| With the SCI4 marker too | The paced capture's markers are refused. There is exactly one function `_capture`, of at most 1,024 bytes. Its body holds the channel's source (`0x1fe00014`) and the uncached alias (`0xa0000000`). Its body does not hold `sts.l pr,@-r15` (`0x4f22`): it calls nothing between two clocks. |
| Its answer | A new key `sci3`, present only for a marked resident, says what was read: for SCI4 the capture's size and that it is a leaf. |

The gate reads the capture's body by the size its symbol carries. In this resident that size can be
larger than a function's real extent where the linker relaxed calls (section 3). A leaf has no call to
relax, and the sketch's `_capture` measures 552 bytes both ways.

Four changes planted in the sketch and built by the recipe are each stopped by this gate
([`gate-faults.txt`](evidence/sci4-off-spec/gate-faults.txt)): the check reading through the cached
address, through the caller's pointer, the helpers left to the compiler's choice, and the capture not kept
as a function. The host model cannot see any of the four.

The build adds fixtures for each branch of the twin to `tests/test_retail_package.py`, whose 29 tests pass
with the twin in the tree.

### 8.4 The package audit refuses today's module, with any driver [host]

`tools/check_retail_physical.py` is named by the module's rule as a prerequisite and is not run by it. Run
by hand it refuses the control, the SCI3 module and the SCI4 module alike, at the same place: a symbol of
the stage's start-up code (`stage:_native_vga_profile`, the first of six) that it takes for virtual-VMU
code. No resident symbol is refused. With those six put aside by a wrapper that is no gate, the rest of the
audit passes for all three ([`package-audit.txt`](evidence/sci4-off-spec/package-audit.txt)). This is the
state of today's source, not of the driver, and this spec does not change the audit. It is one more reason
why a delivered module is a later question (section 16).

## 9. Host tests [host]

### 9.1 The comparison

`tests/run_sci3.sh` builds two more readers, the unpaced one with `-DKUI_SCI4=1` and the same with retry,
and compares the first with the delivered unpaced reader: identical in 40 scenarios, 4,069 lines. All ten
comparisons of the suite are identical and all fourteen builds pass their own checks.

### 9.2 Own checks

- **A block whose CRC16 is 0** (a block of zeros between two others) is captured and checked like any
  other. New for both SCI4 captures: the paced one had no such check.
- **A late store** at each of 512 positions, three lengths (6.3). Unpaced SCI4 only.
- The lent-port part of the bit-order check is compiled only where the port is lent.
- The delivered checks of the unpaced reader run unchanged, the 511 held-bus cases among them.

The unpaced SCI4 reader passes 8 checks, 9 with retry; the paced one 9 and 10.

### 9.3 What must not move

With the sketch in the tree ([`unchanged.txt`](evidence/sci4-off-spec/unchanged.txt)): the Virtual VMU On
test modules rebuild to their delivered bytes (SCI4 `83784d5f…64d2`, SCI3 `8a56c4f9…3dd7`, at
`BUILD_ID=0f22e1181db5`), stage 1's module to its (`553b2b0b…07cc`, at `BUILD_ID=2b6b9115bd54`), and the
reader-inputs digest is unchanged. The control is `Makefile.dc`'s module byte for byte.

### 9.4 Deliberate faults

`tests/sci3_faults.py` gets ten more, 77 in all, and all 77 are caught
([`faults.txt`](evidence/sci4-off-spec/faults.txt)).

| Fault | Caught by |
|---|---|
| A word read before its last byte is counted | the model stops the run; 2 builds fail their own checks |
| Words read without looking at the count | the same |
| The tail left out | the same |
| The tail taken before the channel has ended | the same |
| The word not shifted (its first byte taken four times) | the same |
| TDRE cleared without having been read set | the same |
| One byte too few clocked | the same |
| The capture run without the order request | the same |
| A CRC16 of 0 handed on as a failure, unpaced capture | 2 builds fail their own checks |
| The same in the paced feed | 2 builds fail their own checks |

## 10. What does not change [design; host]

- Every delivered module and recipe; the reader-inputs digest; the `f8807cb16561` candidate.
- `sci3.c` in every other build: the stream readers, SCI3 in either Standard reader, SCI4 in the Virtual
  VMU On reader (9.3).
- The three other residents of this module, its stage and its entry; the reader's pacing, image layer and
  GD service; K-UI.
- The wire: commands, runs, tokens, CRC bytes and their order (6.1).
- The reader's page and its counters. No counter is added: the answer to "did the console say yes" is read
  from COST16, as in SCI4 spec 13.5.

## 11. The console stage [design]

It follows SCI4 spec 13's form. This stage does not depend on the Virtual VMU On test and needs none of
its files.

### 11.1 What it has to answer

1. Does this reader, built from today's source with today's driver, play as the installed one? Its
   residents hold the distributed module's code, which carries the label the console showed this morning
   (1.1); its stage is newer.
2. Does it play on SCI3's block base with SCI4's capture? No block of SCI3's has run on a console yet.
3. Did the console say yes?
4. What does the cost per sector become, against the control on the same card and day?

### 11.2 The package [design]

Module-only: no K-UI in it. Three files named `retail-physical.kui`, built from one clean commit by the
test recipe, in folders of their own:

| Folder | Module | Payload on the sketch, bytes |
|---|---|---:|
| `1-CONTROL` | both switches off; byte-identical to `Makefile.dc`'s module from that commit | 102,672 |
| `2-SCI4` | `KUI_SCI3=1 KUI_SCI4=1` | 101,884 |
| `3-SCI3-ONLY-IF-ASKED` | `KUI_SCI3=1 KUI_SCI4=0` | 101,644 |

K-UI's log names the package's build and payload at each launch, and the three payloads differ, so a
diagnostics file says which module ran. The return page's `BUILD` line is the same on all three, because
they come from one commit: the README asks for the photos in launch order or by name. The README:

- names the Diagnostics page's first-line build for either K-UI the owner may have installed: the
  owner's own `8132389774cc` (recommended: it is what ran this morning) or the test K-UI `90dc5a7618f5`.
  Both admit all three modules by their own two checks [host:
  [`admission.txt`](evidence/sci4-off-spec/admission.txt)];
- says to copy the card's own `KUI/apps/games/retail-physical.kui` to the computer first, and how to put
  it back. The package also carries the repository's distributed copy (`fa0ef218…`) as a fallback, named
  as that;
- names the settings: Background loading Off, Virtual VMU Off, CD music Off, no VMU needed;
- says why launch 1 is there (11.4).

Before the package, as AGENTS.md asks for a reader module: Main is in the branch (checked on 20 December:
Main is `fa29279`), `make test-game-vga`, and the linked VGA catalog and handoff checked in each of the
three modules.

### 11.3 The launches

All three: Dead or Alive 2, the settings above, on the same K-UI.

| # | Module | What the owner does | Why |
|---|---|---|---|
| 1 | Control | Play into a match as this morning, return with the usual combination, photograph the return page | The baseline on today's card, and the proof that the test build's stage and residents play |
| 2 | SCI4 | The same | STEP, SECT, PACE and COST16 against launch 1's |
| 3 | SCI3 alone | The same, **only if launch 2 stops, hangs or shows a black screen** | Tells SCI3's block base from SCI4's step |

If a launch shows a black screen: press the return combination once and say whether the return page
appears. If the reader's own page appears (dark blue, with numbers): a photo of it. One diagnostics file
saved at the end covers the launches that returned to K-UI.

### 11.4 Controls [AGENTS.md, 13 and 15 December]

- **Launch 1 is the one control.** The round changes the driver, and the card has changed since this
  morning's page: the owner now has 60 GB free and fresh copies of the games [owner, 20 Dec], and the
  page predates or postdates that, which is not on record. A cost per sector depends on how the image lies
  on the card, so this morning's 1,104 is a second reference and not the baseline.
- **Launch 3 is not a control** and runs only on a failure.
- If the owner skips launch 1, launch 2 is read against 1,104 with that caution, and a stop in launch 2
  needs launch 1 after all.

### 11.5 Reading the result

"Near" means within 20, as in SCI4 spec 13.5.

| Seen | Meaning | Next |
|---|---|---|
| Launch 1 does not start, stops, or plays worse than the installed module | Today's stage, the only code in the control that the distributed module does not have | Stop. No conclusion about SCI4. The installed module goes back. SCI4 is then tried on a module replayed from the recorded source, a step of its own |
| Launch 1 plays, COST16 near 1,104 | The test build reads as the installed one | Go on |
| Launch 1 plays, COST16 elsewhere | The card's new layout | Go on. Launch 2 is judged against launch 1 only |
| Launch 2 plays, COST16 at most 1,048 and more than 20 under launch 1's | SCI4 works and does what it was designed to do | The record, then the owner's decision (section 16) |
| Launch 2 plays, COST16 above 1,048 and more than 20 under launch 1's | Works, with a gain short of the threshold | The record. The work per byte is the first suspect (4.3) |
| Launch 2 plays, COST16 near launch 1's | Works. No gain shown | The record, and a diagnosis before anything else is built |
| Launch 2 plays, COST16 far above launch 1's (about 1,250 or more) [estimate] | The console said no with the transmitter on, or the yes keeps being withdrawn: blocks come by programmed bytes. Nothing is wrong with the data | Diagnosis. Launch 3 is not needed |
| Launch 2 shows the reader's page | A read failed: the page's codes say which step | The photo, then launch 3 |
| Launch 2 hangs or shows a black screen | Not a read failure the reader saw | Launch 3 |
| Launch 3 plays | The fault is in SCI4's step: the question, the capture with the order set, or the check | A diagnosis at max effort |
| Launch 3 fails as launch 2 did | SCI3's block base | The same |

A failed stage changes nothing on the console: the card's own module is put back.

### 11.6 What this stage cannot show

- A console that ignores the request; other games; the other three residents.
- A game that holds the bus during a read. Dead or Alive 2 played on the unpaced capture this morning and
  SCI4 does not change that exposure (6.5).
- A delivered module (section 16).

## 12. The build [design]

### 12.1 Commits

On `claude/project-thread-f3qmr9`, after this spec's commit. One behaviour change per source commit.

1. **The layout gate's twin** (`tools/check_retail_loader_layout.py`) and its fixtures in
   `tests/test_retail_package.py`. A check; no reader byte. Every existing module's answer is unchanged.
2. **SCI4 for the unpaced capture**: `sci3.c`, the model, the two own checks, `tests/run_sci3.sh`, the ten
   faults, and the test recipe. No delivered recipe changes.
3. **The record**: `docs/evidence/sci4-off-build/`, with the figures of section 3 for the build's own
   modules, the gates' answers, the host suite and the faults, and the note about `force-build-id` (8.2).

Then the package and its delivery record, as documents of their own.

### 12.2 What the build takes from the sketch

[`sketch.patch`](evidence/sci4-off-spec/sketch.patch) applies to `5a18ab43` and is the design in code. The
build may take it as it is and splits it into commits 1 and 2. What the sketch lacks and the build writes:
the gate's fixtures. No independent read is named for this build (section 15).

### 12.3 Stop rules

The build stops and reports, without adjusting a rule, if any of these fails:

| Rule | Sketch |
|---|---|
| SCI4's SCI resident: code at most 10,388 bytes, and below today's 11,144 | 10,356 |
| Free under the hook stack at least 760 bytes | 792 |
| BSS 3,176 bytes | 3,176 |
| The layout gate's stack sum at most today's 1,108 | 976 |
| `_capture` at most 1,024 bytes and a leaf (the gate) | 552 |
| The control is `Makefile.dc`'s module byte for byte, before and after the test builds | yes |
| The Virtual VMU On test modules and stage 1's module rebuild to their recorded bytes | yes |
| The reader-inputs digest is unchanged after each commit | yes |
| `tests/run_sci3.sh`: every comparison identical, every build's own checks pass | 10 and 14 |
| `tests/run_sci3_faults.sh`: every fault caught | 77 of 77 |
| `tests/test_retail_package.py` passes, the new fixtures included | 29 pass without them |
| Both K-UI builds' own checks admit the three packaged modules | yes |

## 13. Considered and not built [design]

- **Pacing this reader's capture**, as the Virtual VMU On reader has it (SCI3 spec 11.4, last row). It
  would end the exposure of 6.5. It is not built here for three reasons. It is a second behaviour change
  in the same round. It changes a reader whose unpaced capture plays every game the owner runs on it. And
  a paced feed rests the wire after every byte until the store is seen, an estimated 0.15 to 0.3 µs a
  byte, 77 to 154 µs a block, which is more than the 50 to 65 µs the check gives back [estimate; never
  measured: 2.1, item 2]. If the owner wants it, it is a step of its own with its own console comparison.
- **A read of memory for every byte** instead of every fourth: 512 reads past the cache per block, at
  about 150 ns each, inside the byte's time. The first form of the sketch, 60 instructions per byte
  [count].
- **Skipping the check's byte whenever the transmitter is already waiting**, so that the check could never
  stretch a block. It bounds the downside of 4.3 and costs one more SSR read in every byte. Not built: the
  estimate has a factor of two in hand, and the console stage shows whether it is needed.
- **A hint from TEND** instead: worse when only the fourth byte of a word is late [count].
- **Words taken by position, without the channel's count.** It reads a word that a held bus has not
  stored yet; the model stops it (the fault `sci4-off-count-unread`).
- **A table for the CRC16.** 512 bytes of the 792 that are free.
- **A counter on the reader's page for the yes.** It would change the page that every record compares.

## 14. What stays unmeasured

- **Nothing of this has run on a console.** Not SCI4 in this reader, not SCI3's block profile in any
  reader, not this reader built from today's source.
- **Every time in section 4 that is not a record is an estimate.** The check has never been timed in this
  reader. The work per byte is counted in instructions; the cost of a register access is on no record.
- **The order request with the transmitter on** (SCI4 spec 7.3). The question is the safeguard.
- **A read of four bytes a few instructions after their count**, on a console.
- **A clear of TDRE at the very end of a byte** (6.6).
- **What pacing costs**, in either Standard reader.
- **Why Skies of Arcadia went black on the Virtual VMU On SCI4 module** (2.3).
- **The sketch is not the build.** Its modules carry the tree's label and were not delivered.
- **Not run on the sketch**: `make test-game-vga`, the VGA catalog's check in the linked modules, an
  independent read. The first two belong to the delivery.
- **The model is not the hardware.**

## 15. Effort per step [AGENTS.md, 14 December table]

| Step | Effort | The table's reason |
|---|---|---|
| The build: commits 1 to 3 | High | A build from a spec. |
| The package and its README | Medium | Packaging. |
| Recording the console result | Medium | Recording results. |
| A stop whose page names the failing step | High | It then only needs tracing. |
| A hang, a black screen, or a result the page does not explain | Max | A console stop whose cause the page does not show. |

No independent read is named: the build is the sketch, which this spec measured and checked, and the
owner's rule is to do what the step names. It is the owner's to add (section 16, item 3). This spec was
written on Fable at max by the owner's instruction ("the spec goes at Fable 5.2 MAX"); the build runs on
Opus at high effort by the owner's choice of 20 December.

## 16. Open questions for the owner

The build goes by the recommendation in each item unless the owner says otherwise. None of them holds the
build.

1. **The Virtual VMU On test.** Recommended: the one control launch on Skies of Arcadia that was asked
   for, and then no more launches there, whatever it shows. If the control is black too, that reader's
   source is the problem and it belongs to the shelved virtual VMU study. If the control plays, this
   stage's third module will say where the new driver fails, on a reader with a working baseline.
2. **Launch 1 of this stage.** Recommended: run it. The card was rewritten today, so this morning's page
   is not a same-card baseline any more (11.4).
3. **An independent read of the build?** Recommended: no, for the reason in section 15. It would cost one
   more pass at high effort.
4. **After a passed stage: which source a delivered module is built from.** As SCI4 spec 20, item 7, for
   this reader: the delivered `retail-physical.kui` is a replay of `e79da8ce`, and its residents already
   hold today's code (1.1). The smaller step is the replay with the SCI resident's driver exchanged. The
   larger one moves the delivered module to today's source, for which the package audit has to pass on
   today's stage first (8.4). Either way the digest moves, and every accepted reader is rebuilt to its
   delivered bytes first, as the 15 December rule asks. Nothing in this spec or its build turns a switch on
   in a delivered recipe.
5. **Pacing for this reader** (section 13). Recommended: not now. It is worth a look if a game on this
   reader ever shows the read-failure page during play, as Skies of Arcadia did.
