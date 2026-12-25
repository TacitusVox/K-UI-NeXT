<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: SCI4, SCI3 with a speed step for the Standard reader

Written 20 December 2026 (CST). **Not built. Not run on a console.** For a build at high effort.
It follows [`sci3-spec.md`](sci3-spec.md) and SCI3 as built on branch `claude/project-thread-f3qmr9` at
`aa3649d`, and uses that spec's section numbers where it says "SCI3 spec".
The evidence is in [`evidence/sci4-spec/`](evidence/sci4-spec/README.md): a sketch of SCI4 as a patch, its
byte and stack counts in the Standard reader, the host model's results, 21 deliberate faults and the reading
of the owner's photograph that the estimates start from.

Tags: [code] this repository's source at `aa3649d`; [record] a delivery or console record under `docs/`;
[console] run on a console; [host] host-checked: the host model, or a host run of the reader's own code;
[count] counted from the compiler's or the linker's output; [estimate] arithmetic on records and counts;
[inference]; [design] a choice made here; [owner] the owner's words; [GitHub] this repository's branches
and commits as GitHub and a fetch showed them on 20 December. Nothing of SCI4 has run on a console.
A [console] tag below always belongs to software that is delivered today.

## In short

- **The owner's request** [owner, 20 Dec]: "SCI 3 will be the leanest we can make it. Hopefully SCI4 will be
  lean + speedy". Then: "I feel like for standard reader we could just skip ahead to SCI4", and "I think most
  games should be able to use SCI4 so long as it's at least a little smaller than SCI".
- **What SCI4 is** [design]. One switch, `KUI_SCI4`, inside SCI3's file. It changes how the Standard reader
  takes one block from the card and nothing else. With the switch off the file compiles to SCI3's bytes.
- **What it costs, measured on the sketch** [count]. In the Standard reader:

  | | Today's SCI | SCI3 | SCI4 |
  |---|---:|---:|---:|
  | Code, bytes | 12,104 | 11,364 | 11,516 |
  | Free room, bytes | 96 | 832 | 704 |
  | Reader's stack, of 1,232 | 768 | 672 | 684 |

  SCI4 is 152 bytes larger than SCI3 and 588 bytes smaller than today's driver. Section 3 has every figure.
  "Today's SCI" is the Standard recipe built from today's source with both switches off. The module on
  the owner's console is an older build of that reader (section 1.1).
- **What it changes** [design]. Three things about one block of 512 bytes:
  1. The console's serial port is asked to deliver the bytes in the order the card sends them. Today they
     arrive with their bits turned round and the driver turns all 512 back.
  2. The block's check (its CRC16) is taken while the bytes are still arriving. Today it runs afterwards,
     while nothing is on the wire.
  3. The wait between two bytes loses one flag wait and two register reads.
  As today, a byte is asked for only after the one before it is stored. A busy game can cost time and never
  a byte.
- **What it should buy** [estimate]. An estimated 11 to 19% less time per sector: about 1.77 to 1.96 ms
  against 2.19 ms on this morning's return page. During a step the reader would run at an estimated 80 to
  89% of what the wire allows, against 71% today. On Dead or Alive 2 the reader's own rule was granting 3
  sectors per step on a moving screen; at SCI4's predicted cost the same rule grants 4 (section 5).
  None of this is measured. The console stage measures it with the same four numbers (section 13).
- **What it rests on** [console; record]. The owner's console has already delivered bytes in the card's
  order when asked (Toy Commander Test 74). SCI4 does not take that for granted on any other console: it
  asks with the first data token and uses the fast path only after a yes. Without a yes every block still
  reads correctly, at about the speed of programmed bytes (section 7.4).
- **Host checks** [host]. Today's driver and the SCI4 sketch give identical records in all 39 scenarios
  (4,040 lines), wire bytes included. A bus held at any of 512 positions costs no byte. 19 of 19 deliberate
  faults are caught by the model and 2 more by the linked module's audit. SCI3 is byte-identical with the
  sketch in the tree.
- **Which driver a reader gets** [owner; design]: SCI4 where it applies and fits, SCI3 otherwise
  (section 12). Today it applies to the Standard reader only.
- **What comes next** [design]: the build (two source commits and a record), a K-UI that accepts the module
  with Virtual VMU On, and one console stage of three launches: Dead or Alive 2 on a control built from
  the same commit, Dead or Alive 2 on SCI4 for the numbers, and Skies of Arcadia on SCI4 for saves
  (section 13).
- **Found on the way** [record; host]:
  1. The K-UI on the owner's console is build `8132389774cc`, from the regular-games line. Main's record
     still names the build before it. The test K-UI has to be built on that line (section 14).
  2. The delivered Standard module is replayed from an older revision, and the Standard recipe built from
     today's source has never run on a console. That is why the stage has a control launch, and why a
     passed stage is followed by a decision about the delivered module's source (section 20, item 7).
  3. SCI3's capture leans on a flag read that today's driver does not lean on. One more read removes it
     (section 17, finding 1).
- **Effort** [AGENTS.md, 14 December table]: the build, high. The independent read, high.

## 1. Baseline, scope and rules

### 1.1 The base [code; record]

- **SCI3 as built**: `src/experimental/sci3/sci3.c` with its Standard switch
  (`Makefile.vmu-native-vmu-lite-paced-sci3-test`, commit `7bb47ec`) and its record
  ([`evidence/sci3-standard-build/README.md`](evidence/sci3-standard-build/README.md)). SCI3's Standard reader
  is host-checked and has not run on a console. The owner chose to go to SCI4 instead.
- **Today's Standard reader** is the module `retail-boot.kui`, built from
  `Makefile.vmu-native-vmu-lite-paced` (`tools/build_vga_sd.py` L26-27). It serves Virtual VMU On and Off,
  and always with the paced capture (SCI3 spec 8.1). The owner's console has build `f8807cb16561` of it.
  **Amended 20 December** [code; host]: wrong in two places. `retail-boot.kui` serves Virtual VMU On only;
  with Virtual VMU Off K-UI loads `retail-physical.kui`, whose capture is unpaced. And `f8807cb16561` is
  that second module's label, not an older build of this one: the delivered `retail-boot.kui` says
  `9e3295bcfaec` ([`sci4-off-spec.md`](sci4-off-spec.md) 1.1 and 2.1).
- **"Today" in this spec's tables is that recipe built from this branch's source with both switches
  off.** It is not a delivered module. The delivered `retail-boot.kui` is replayed from an older pinned
  revision (`ec04bb0b`) with a rebuilt VGA stage (`tools/build_vga_sd.py` L1-3, L26-27;
  [`source-inventory-2026-12-11.md`](source-inventory-2026-12-11.md) L109), and the installed
  `f8807cb16561` is older still. The Standard recipe built from today's source has never run on a
  console, with any driver, and its whole linked audit refuses it at the stage, before the driver
  ([`evidence/sci3-standard-build/README.md`](evidence/sci3-standard-build/README.md)). Sections 13 and
  20 say what that means for the console stage and for a delivery.
- **SCI3's stage 1** passed on the console on the stand-alone New reader
  ([`sci3-stage1-result.md`](sci3-stage1-result.md)). That reader uses SCI3's stream, which SCI4 does not
  touch. Its module was built from this branch's source in the same way.
- **The K-UI on the console** is build `8132389774cc`, delivered on 19 December from the regular-games
  line (`claude/hopeful-franklin-iw92h9`) [record: the owner's diagnostics file of 20 December; that
  line's `docs/gui-lines.json`]. Main does not contain that line yet, and `docs/gui-lines.json` on Main
  and on this branch still names `67db511b7a9d` (section 14).

### 1.2 Scope [design]

SCI4 changes five functions of SCI3's block profile: the feed (`feed_read`), the capture (`capture`), one
block's data (`block512`), the token and check of a block (`data`), and a new small one (`ask`). Everything
else in `sci3.c` is as SCI3 has it: the claim, the release, programmed bytes, commands, runs, the lent table,
and the whole stream profile.

Not in scope, and not edited: the reader's pacing (`src/core/retail_pace.c`), its image layer
(`src/core/retail_image.c`), the GD service, the launch stage, the save worker, K-UI's own driver, the
Background readers, Windows CE, CD music and every delivered recipe.

### 1.3 Rules this spec works under [AGENTS.md; owner]

- The 15 December rule: game readers stay on the old driver unless behind a switch. `KUI_SCI4` is off in
  every recipe. A delivered reader turns it on only by the owner's decision after the console stage.
- The reader-inputs digest stays `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`. It
  printed unchanged with the sketch in the tree [host].
- The `f8807cb16561` candidate is not changed or replaced.
- One behaviour change per source commit. Documents and evidence in commits of their own. Every claim is
  tagged host-checked or console-run.
- At most two controls in a console run, one launch per game.
- Every SD block keeps its CRC check.

## 2. What the owner asked for [owner]

| The owner's words (20 December) | What this spec does with them |
|---|---|
| "Perhaps we keep SCI3 in our pockets and "SCI4" can be SCI 3 plus speed step? SCI 3 will be the leanest we can make it. Hopefully SCI4 will be lean + speedy" | SCI4 is a switch in SCI3's file. Off, the file is SCI3 byte for byte (section 9). |
| "the biggest advantage of SCI2 was that speed almost topped out at the very max the interface could handle" | The measure used here is the share of the wire's limit a reading step reaches (section 4). |
| "I feel like for standard reader we could just skip ahead to SCI4." | SCI3's Standard reader gets no console stage of its own. SCI4's stage covers both (section 13). |
| "I hope SCI4 doesn't take up too much free space." | The cost comes first (section 3). |
| "I think most games should be able to use SCI4 so long as it's at least a little smaller than SCI" | A rule of the build: SCI4 goes into a reader only if that reader stays smaller than with today's driver (sections 12 and 15.3). |
| "Prefer SCI4 for 'x' operation unless there's no room and then prefer SCI3." | Section 12. |
| "Perhaps we won't even need to use SCI3 after all? It's there if we do" | SCI3 stays the choice for the Background readers and the fallback where room is short (section 12). |

## 3. What it costs [count; host]

Measured on the sketch, linked by the Standard reader's own recipe
([`evidence/sci4-spec/sizes.txt`](evidence/sci4-spec/sizes.txt),
[`gates-sketch.json`](evidence/sci4-spec/gates-sketch.json)). "Today" is the same recipe with both switches
off.

| Standard reader (one module for Virtual VMU On and Off) | Today's SCI | SCI3 | SCI4 sketch |
|---|---:|---:|---:|
| Code, bytes | 12,104 | 11,364 | 11,516 |
| BSS, bytes | 2,112 | 2,112 | 2,112 |
| Free under the hook stack, bytes | 96 | 832 | 704 |
| Module file, bytes | 264,420 | 261,460 | 262,068 |
| Reader's stack walk (gate, of 1,232) | 768 | 672 | 684 |
| Frame sum (package audit, of 1,232) | 1,160 | 1,060 | 1,072 |
| Save worker's private stack (of 4,096) | 1,492 | 1,384 | 1,396 |
| Worker stack walk (of 4,096) | 1,936 | 1,936 | 1,936 |
| Map slots the room could hold (64 today, 12 bytes each) | 72 | 133 | 122 |

- **Against SCI3**: 152 bytes more code, 128 bytes less free room, 12 bytes more stack. No data.
- **Against today's driver**: 588 bytes less code, 608 bytes more free room, 84 bytes less stack.
- **Where the 152 bytes are**: the feed +64 (104 to 168 bytes), the question in the run reader +64, `ask`
  +44, one block's data -12; the linker's alignment gives back 8.
- **The question alone** costs 108 bytes of code and 96 of free room. Without it the sketch has 11,408
  bytes of code and 800 free (section 16, item 8).
- Free room moves in steps of 32 bytes, because the data after the code starts on a 32-byte boundary.
- The answer to the question is kept in a flag the port's state already has and SCI3 never uses
  (section 6.2). A flag of its own cost 32 bytes of BSS in an earlier sketch.
- The slot row counts the resident's bytes only. A larger map also needs K-UI and the launch stage to
  agree on it.

## 4. Where a step's time goes today [console; record; estimate]

### 4.1 One step [code]

A Standard reader reads inside the game's own GD call, with interrupts masked (SCI3 spec 8). One call is
one step: the pacing gives it a budget of sectors, the image layer reads them block by block in one CMD18
run, the run is stopped and the port released. For each block: wait for the card's token, capture 512
bytes through DMA channel 1, turn their bits and compute the CRC16, read the card's two CRC bytes, copy
the wanted part to the game.

The owner's Dead or Alive 2 image stores 2,352 bytes for every sector: its three tracks hold
1,221,297,168 bytes, which is exactly 519,259 sectors of 2,352 [record: the owner's diagnostics file of
20 December, `evidence/sci4-spec/return-page-2026-12-20.md`]. For each game sector the image layer reads
the 16-byte header and then the 2,048 data bytes, and asks the driver for the blocks up to the last
sector's last data byte (`src/core/retail_image.c` L414-444) [code]. So a step of n sectors reads the
blocks that cover 2,352 × (n − 1) + 2,064 bytes: 5.0 blocks for 1 sector, 9.6 for 2, 14.2 for 3, 18.8 for
4 and 37.2 for 8, averaged over the 32 places a sector can start in a block [estimate from the layout].

### 4.2 What is on record

| Figure | Value | Source |
|---|---|---|
| The wire: 12.5 MHz, 0.64 µs per byte | 327.7 µs for 512 bytes; 330 µs for a block with its token and CRC bytes | SCI3 spec 3; [`evidence/sci-async-cmd18-stream-2026-10-02.md`](evidence/sci-async-cmd18-stream-2026-10-02.md) L195 [record] |
| K-UI's own block reader (the same driver file, unpaced capture): one block all in | about 418.5 µs; 330 / 418.5 is 79% of the wire's limit | the same record, L187-189 [console, 2 Oct] |
| The same reader's parts per block: setup 1.92, transfer 330.79, bit turning and check 68.42 µs | | [`evidence/sci-inline-crc-result-2026-10-01.md`](evidence/sci-inline-crc-result-2026-10-01.md) L61-63 [console, 1 Oct] |
| Today's stream (Background readers): one block all in | 377.9 µs, 88% of the wire's limit; its check, which overlaps the next block, 54.5 µs | the stream record, L188-195 [console, 2 Oct] |
| The Standard game reader on Dead or Alive 2: cost per sector on the return page | COST16 1,104: 69 scanline ticks, 2.19 ms | [`evidence/sci4-spec/return-page-2026-12-20.md`](evidence/sci4-spec/return-page-2026-12-20.md) [console, 20 Dec]; the same 1,104 on 1 October, 1,084 before that |

### 4.3 What follows from it [estimate]

- **A block in a game step costs about 460 µs all in.** 2.19 ms per sector at 4.74 blocks per sector (a
  3-sector step) is 462 µs per block: the wire's 330, the check, the pacing, the copy and the step's own
  commands. That is 71% of the wire's limit. The figure assumes that a step of average length set the
  1,104. A 3-sector step reads 14 or 15 blocks, and an 8-sector step of 552 ticks gives the same 1,104 at
  37 or 38 blocks, so one block costs between about 440 and 475 µs on any of these readings.
- **The check takes about 55 to 68 µs of it.** It has never been timed in the Standard game reader itself.
  Its two measured relatives are the same loop in K-UI's build (68.42 µs) and the stream's check (54.5 µs).
  In this reader it runs after the channel is given back, with nothing on the wire (SCI3 spec 8.2).
- **The pacing takes less than about 40 µs.** The paced capture is K-UI's unpaced one plus, for every
  byte, a wait for the channel's count and a flag wait. K-UI's reader needs 418.5 µs per block and the
  game reader about 462. The 43 µs between them (20 to 55 over the range above) also hold the image
  layer's copy and the step's commands.
  **Amended 20 December**: void. The 1,104 was measured on `retail-physical.kui`, whose capture is
  unpaced, so this compares two unpaced readers and says nothing about pacing. What the paced capture
  costs has never been measured, and the reader of this spec has no baseline on record: the figures of
  4.2, 4.3 and 5 are the other Standard reader's ([`sci4-off-spec.md`](sci4-off-spec.md) 2.1 and 4).
- **What cannot be separated from the records**: the step's fixed part (claim, CMD18, CMD12, release) and
  the exact split of those 43 µs. The return page gives one number per session, and it is the cost of the
  slowest recent step, not an average (the record explains how it is kept).

So in this reader most of what the wire does not get is the check. That is what SCI4 goes after first.

## 5. What the reader does with a cheaper sector [code; host; estimate]

The driver does not decide how much a step reads. The reader's pacing does (`src/core/retail_pace.c`,
not changed), from the cost per sector it measured on earlier steps. A host run of that code
([`evidence/sci4-spec/pace.txt`](evidence/sci4-spec/pace.txt)) at the console's video timing gives [host]:

| Screen | Rule | At today's 1,104 | At 890 to 985 |
|---|---|---|---|
| Moving (the picture changed in the last 12 frames) | 3 sectors while COST16 is at most 1,397; 4 while it is at most 1,048 | 3 sectors, 6.6 ms a step | 4 sectors, 7.1 to 7.8 ms a step |
| Still | up to 8 sectors; such a step lasts COST16 / 2 ticks | 17.5 ms, longer than a frame (16.7 ms) | 14.1 to 15.7 ms, inside one frame |

**What this morning's counters say** [console]. STEP 4,472, SECT 15,964, PACE 3,662: 3.57 sectors per step,
and 81.9% of the steps had a budget above the floor of 2. The counters cannot say how many steps read 3, 4
or 8 sectors. COST16 was 1,104 at the return and the screen was moving, so at that moment the grant was 3
sectors. A cost at or below 1,048, which is 5.1% lower, grants 4. The October record of the same page made
the same calculation and called it "a policy calculation, not a speed prediction". That stands.

**What SCI4 is expected to do to that number** [estimate]. Per block:

- The check's 55 to 68 µs leave the time after the capture. Of those, 2 to 4 µs come back: the 16 cache
  lines of the buffer, which the check fetches today, are then fetched by the reader's copy (a line fetch
  costs 130 to 250 ns by the assumption of Test 75's record, L228-231).
- Up to about 25 µs of the pacing go with the shorter wait between bytes. This part may be nothing.

Together about 50 to 90 µs of 462, which is 11 to 19%. If a 3-sector step set the 1,104 (the grant on a
moving screen at that cost), that is 0.24 to 0.43 ms per sector: a COST16 of about 890 to 985, and 1.77 to
1.96 ms per sector. Per block it is 372 to 412 µs, 80 to 89% of the wire's limit.

The threshold of 1,048 needs 24 µs of the 462. The lower bound alone, the check at 55 µs less 4, is
twice that and puts the cost at about 985.

**What a player may see** [inference]. Where a game reads while its picture moves, the same data would take
a quarter fewer steps, each a little longer than today's (7.1 to 7.8 ms against 6.6) and still inside the
half frame the reader allows a step there. Where it reads on a still loading screen, each 8-sector step
would end inside one frame. Whether that shortens Dead or Alive 2's slow first seconds of a
match cannot be computed. In October, inlining the check's calls in this reader brought no change the
owner could see, with the cost still at 1,104. SCI4's change is several times larger and crosses the
reader's own threshold, but only the console can say what it is worth.

## 6. The design [design]

### 6.1 What changes, in one view

| | SCI3 and today's driver | SCI4 |
|---|---|---|
| The bits of a captured byte | Arrive least significant first and are turned afterwards, 512 at a time, in the buffer | Arrive as the card sent them. The buffer is written by the channel only |
| The block's CRC16 | After the capture, from the buffer | During the capture, one byte behind the channel, from memory |
| Between two bytes | Wait for the count (three register reads a poll), then a flag wait, then the next clock | A flag wait while the byte is on the wire, then wait for the count (one read a poll), then the next clock |
| The channel | Used whenever the buffer allows it | Used once a token has shown that the console delivers bytes as sent |

Two constants are new: `SDIR` = 0x08, the bit of SCSCMR1 (0xffe00018) that asks the receiver for the most
significant bit first, and `TOKEN_SENT` = 0xfe, the data token as the card sends it. The token as the
receiver delivers it today is 0x7f.

### 6.2 The answer: `AS_SENT`

One flag: whether this console's receiver delivers bytes as sent when asked. It is the `slow` field of the
port's state (`struct kui_sci_sd_port`, `src/loader/sci_sd_bus.h`), which SCI3 never reads or writes
because it has no slow rate. It is false when the reader is loaded. A claim or a release does not change
it. Sections 6.4 and 7.4 say when it is set and withdrawn.

### 6.3 Changing the order: `ask(bits)`

`bits` is `SDIR` or 0.

1. If the fault is latched: return. A faulted port stays off.
2. SCR = 0.
3. SCMR = `bits`.
4. Settle 64, more than one bit time, as after every change of format (SCI3 spec 5.2).
5. SCR = 0x30.
6. Read SSR. This is the TDRE read for the next byte (section 7.5).

It is called only between whole bytes: the byte before it went through `raw`, which returns after the
receiver has the whole byte.

### 6.4 A block's token and check: `data`

SCI3 spec 8.3, step 4, with three additions.

1. **If `AS_SENT` is false: `ask(SDIR)`.**
2. Wait for a byte other than 0xff, as today (at most 781,250 bytes, charged to the run's budget).
3. **If step 1 asked: `ask(0)`. If the byte was 0xfe: `AS_SENT` = true, and the byte counts as the token.**
4. None: `TIMEOUT`. Not the token: `TOKEN`.
5. `TIMEOUT` if fewer than 514 bytes of budget are left. Charge 514. `block512` (6.5). If it fails: the
   card is no longer ready, `TIMEOUT`.
6. Two CRC bytes through `raw`. **On a mismatch `AS_SENT` = false**; `CRC`.
7. `TIMEOUT` if the budget is now spent, else `OK`.

Every byte sent while the request stands is 0xff, which is the same in either order. No command byte is
ever sent with it standing: step 3 takes it back before anything else happens.

### 6.5 One block's data: `block512(out, &crc, programmed)`

- The channel is tried only if `programmed` is not set, **`AS_SENT` is true** and the buffer is one the
  channel may fill (SCI3 spec 8.1).
- Captured: the capture's result is the block's CRC16. Nothing else is done to the buffer.
- The capture failed: fail.
- No capture: 512 bytes through `raw`, each turned, stored and added to the CRC16, as in SCI3. This is
  also what a console without a yes gets for every block.

### 6.6 The capture

SCI3 spec 8.1 with four additions, in bold. It returns the block's CRC16 with bit 16 set (so that it is
never 0), 0 (failed, the fault is latched) or -1 (channel 1 is in use and nothing was touched).

1. Mask interrupts.
2. If channel 1 is not free: put SR back and return -1.
3. Save the channel's four registers. Purge the buffer's 16 cache lines.
4. **SCR = 0. SCMR = `SDIR`.**
5. CHCR = 0. SAR = `0x1fe00014`. DAR = the buffer's physical address. TCR = 512. CHCR = `0x4911`.
6. SCR = 0x70.
7. **SCI4's feed** (6.7), which returns the CRC16 or 0.
8. Wait for the channel's end flag, then require `(DMAOR & 7) == 1`, TCR = 0 and TEND, as today.
9. If all of that held: settle 32.
10. SCR = 0. **SCMR = 0.** CHCR = 0, read CHCR, CHCR = 0. Put back the four saved registers.
11. If it all held: SCR = 0x30. Otherwise latch the fault. **Read SSR** (section 7.5).
12. Put SR back.

The order of steps 4 to 6 is the one the console has run: Toy Commander Test 74 wrote SCR = 0, then the
order bit, then the channel's five registers, then started the port
(`src/loader/toy_wire_stream.c` L456-470) [code; console]. The five writes are the bit interval between the
change and the start. Step 10 has seven register accesses between its change and step 11's start.

### 6.7 SCI4's feed

It is given the buffer's physical address. It reads the block's bytes through the uncached alias of main
memory (that address with 0xa0000000), never through the cache.

TDR = 0xff once. Read SSR. Then for each of the 512 bytes:

1. SSR = 0x7c. This clocks exactly one byte.
2. If this is not the first byte: read the byte before it from memory and add it to the CRC16.
3. Wait for TDRE: the existing flag wait, at most 10,000 reads, failing on an error flag.
4. Wait for the count: read TCR until it shows this byte stored. Fail if TCR is anywhere but at this byte
   or the one before, or after 200,000 reads.

After the 512th byte's step 4: read that byte and add it. Return the CRC16 with bit 16 set, or 0 if a
wait failed.

- Step 4 comes before the next step 1, so a byte is clocked only after the one before it is stored. That
  is today's pacing rule, unchanged.
- Steps 2 and 3 use time in which today's feed only waits: the byte is on the wire for 0.64 µs. In the
  sketch they are 43 instructions from the clock to the first look at the count, with one read of memory
  through the uncached alias and one of SSR [count]. The read of memory costs about 150 ns, going by
  Test 75's result (7.2). Together an estimated 0.3 to 0.4 µs [estimate]. If they took longer than the
  byte, the excess would be added to every byte and show as a higher COST16. It could not cost a byte.
- Between the read that sees the count and the write that clocks the next byte the sketch has nine
  instructions and no register read [count]. Today's feed has the rest of its poll (two register reads),
  a call to the flag wait and at least one more read there (`sci_sd_bus.c` L423-444).
- The error flags are still read at least once per byte (step 3). DMAOR is read at the capture's end
  (step 8 of 6.6) instead of in every poll. A channel that stopped for any reason stops counting, which
  step 4 notices.

## 7. Why it holds

### 7.1 No byte can be lost [host]

The rule that made the paced capture safe is kept word for word: the next byte is clocked only when TCR
shows the last one stored. On the model, a bus held at any of the 512 byte positions, for three lengths
below the wait's ceiling (1,536 cases), costs no byte and leaves the data right. A channel that never
stores ends the capture in a latched fault with the channel given back.

### 7.2 The byte the check reads has landed [code; console; inference]

Step 2 of the feed reads a byte only after TCR has counted it. The project already has a rule for what a
count means: "An uncached read of main memory waits for the external bus, where the DMAC goes first: a
transfer the channel had begun has landed when it returns" (`sci3.c` L170-171, the stream's fence; today's
`src/loader/sci_stream.c` L92-99; SCI3 spec 7.7 step 4) [code]. Three things on the console decide by that
rule how much of a reception has landed [console]: today's stream in the Background readers, SCI3's stream
in stage 1, and the Toy Commander stream, which "takes a block only when the channel's address, read
behind a bus fence, is past its last byte" ([`toy-wire-stream-test-75.md`](toy-wire-stream-test-75.md)
L160-175). Before Test 75 that reader took every word of a block through the uncached address while the
channel kept writing the same ring. In Test 75's own run the module that still read that way had three
blocks in about 135,000 fail their CRC16, against two in the module that read through the cache (the same
record, L428-434): nothing there points at a read that came before its bytes. The cost of such a read
follows from the same result: 129 of them against 17 line fetches made 16 µs a block, about 150 ns each
[estimate]. SCI4's read of the byte is itself such an uncached read, made after the count.

What is new is how often and how soon: every byte, a few instructions after its count. If a read ever
came before its byte, it would see what the buffer held before, the check would not match and the block
would be refused with `CRC`. It could not pass wrong data: the game gets what memory holds after the
capture, and a block whose check was taken from other bytes does not match the card's CRC16, short of the
1 in 65,536 that every CRC16 leaves. The console stage would show it at the first block.

**What the check no longer covers** [design]. Today's check reads the buffer through its own, cached
address after the capture, and the reader then copies from the same cache lines. SCI4's check reads
memory. That the reader's copy sees the same bytes rests on the purge before the capture (step 3 of 6.6,
today's own, run for every captured block on the console) and on nothing touching those lines until the
copy. Interrupts are masked for the whole step and the feed never uses the cached address. The linked
module's audit holds the feed to the uncached alias (section 9.4).

### 7.3 The bit order: what the console has shown and what is new [console; design]

On record: "The console's SCI honours the bit order request in this mode: `ORD` 3 in the main module's
run, confirmed by a block's CRC16 taken in that order"
([`toy-wire-stream-test-74.md`](toy-wire-stream-test-74.md), finding 3) [console]. The SH7091's manual
describes the bit for the smart card interface only, so the console is the only authority.

| | Test 74 [console] | SCI4 |
|---|---|---|
| When the bit is written | With the SCI stopped | The same (the model stops a run that does otherwise) |
| What is received with it set | Blocks, by DMA, receiver only (SCR 0x50) | Blocks by DMA with the transmitter on (SCR 0x70); and, while the question is open, the bytes of a token wait by programmed bytes (SCR 0x30) |
| What is sent with it set | Nothing: the transmitter is off | 0xff only, which reads the same in either order |
| How the answer is learnt | The first token: 0xfe as sent, or 0x7f | The same |
| When it is back at 0 | Before any command byte or hand-over | The same |

The two things Test 74 did not do (the transmitter on, and programmed reception) are what the question is
for: the token is read exactly the way the capture will read.

Test 74 also measured what the request was worth there: "1.8 microseconds a block (95.5 against 97.3)".
There it only took the turning (four table loads and four stores a word) out of a check that ran after
the block had landed either way. The gain expected here is not the turning itself. It is that a check
which needs no turning and no write to the buffer can run from memory while the bytes arrive, which
today's check, working in place, cannot.

### 7.4 What the question can get wrong [design; host]

The first byte of a token wait that is not 0xff decides, and only two values are tokens:

| Console | The card sends | The driver reads | Then |
|---|---|---|---|
| Honours the request | 0xfe, the token | 0xfe | Yes. This block and all later ones use the channel. |
| Ignores it | 0xfe, the token | 0x7f | No answer. This block comes by programmed bytes and is right. The next token is asked again. |
| Either | An error token or any other byte | Neither value | `TOKEN`, as today. |
| Honours it | 0x7f, which no card sends as a token | 0x7f | Taken for the token without a yes. Programmed bytes; the block's check decides. |
| Ignores it | 0x7f | 0xfe | A false yes. The capture's bytes arrive turned, the check fails, the yes is withdrawn, `CRC`. |

- **Today's driver answers the last two rows with `TOKEN`.** SCI4 answers them with `CRC` unless 512 bytes
  and a CRC16 that fit follow the bad token. That is the one place where SCI4 accepts a start it refused
  before, and only while the question is open. Once the answer is yes, tokens are read in the port's own
  order and judged exactly as today.
- **A yes is withdrawn by a failed check** (6.4 step 6), so a false yes does not outlive its block. On a
  console that honours the request a failed check costs one more question at the next token, which
  answers yes again.
- **A console that ignores the request** asks at every token and reads every block by programmed bytes.
  That is slower than today's capture. Its sign on the return page is a COST16 well above today's 1,104
  (section 13.5).
- **The answer survives claims and releases** and is asked once per launch of a game. It is a fact about
  the console, not about the card or the run.

### 7.5 The flag reads [code; host]

A status flag may be written to 0 only after it was read as 1 (SCI3 spec 3). Whether a read made before
the transmitter was stopped still counts once it runs again is not on record for the console. Today's
driver does not depend on it: it reads TDRE afresh before every programmed byte (`sci_sd_bus.c` L329-337).

SCI4 reads SSR wherever it has turned the transmitter on: at the feed's start (6.7), after the capture
(6.6 step 11) and at the end of `ask` (6.3 step 6). The model's careful rule (`strict_witness`: turning
the transmitter on forgets earlier reads) passes for SCI4 in all 39 scenarios. Section 17 says what the
same rule shows for SCI3.

### 7.6 Faults [design; host]

- The latch is SCI3's (SCI3 spec 9.1): the first failed wait turns the port off and latches the fault, and
  a latched fault clocks nothing more.
- A feed that fails returns 0. The capture then gives the channel back, writes SCMR = 0 and latches the
  fault, as step 10 does in every case.
- A port that faults during a token wait under the question is left off with SCMR still 0x08: `ask(0)`
  does nothing on a faulted port. The release puts back the SCMR it saved at the claim, and the next claim
  writes 0 before it turns the port on (SCI3 spec 5.2, 5.7). The model checks both.
- Nothing is retried that is not retried today.

### 7.7 The lent port [design; host]

With Virtual VMU On the save worker reads and writes the card through the lent table (SCI3 spec 8.4).

- Its bytes and commands go through `transfer`, in the port's own order. No request stands while the port
  is lent: `data` and the capture each take theirs back before they return.
- Its block reads go through `transfer_block` and `block512`, so they use the channel only after a yes.
  The worker waits for its token itself, so it never asks. A game is read before it can save, so the
  answer is there; a block lent before any answer comes by programmed bytes and is right [host].
- The worker compares the CRC16 itself. A failed check there does not withdraw the answer. A false yes
  cannot reach the worker, because the reader's own block that followed it has already withdrawn it.

### 7.8 The waits [code; estimate]

| Wait | Today and SCI3 | SCI4 |
|---|---|---|
| The flag wait of each byte | 10,000 reads | 10,000 reads |
| The count of each byte | 10,000 polls of three register reads | 200,000 reads of TCR |
| The end of a capture | 10,000 polls | 10,000 polls |

The count's wait must not be shorter than today's, because it is what lets a busy game hold the bus. A
poll of one read is quicker than a poll of three, so the bound is raised: 200,000 reads against today's
30,000. It is the constant SCI3 already uses for a reception that never ends. Neither bound is timed. A
channel that never stores now holds the step longer before it faults, once.

## 8. Every difference [design]

Against SCI3 (and so against today's driver, with SCI3 spec section 10). Each has the check that covers it.

| # | Difference | Check |
|---|---|---|
| 1 | SCMR is 0x08 during a capture, and during a token wait while the question is open. Today it is never changed. | The model counts every byte received with the request standing: 41 + 3 × 512 in the scenario of three blocks [host] |
| 2 | The port is stopped before a capture as well as after it. | The model lets the order bit change only with SCR = 0, and lets the port start only a bit interval later [host] |
| 3 | A captured buffer is written by the channel only. Its CRC16 is taken during the capture from memory. | The 39 scenarios' data and results; the faults "check ahead", "last byte unchecked" [host]; the audit's alias literal [host] |
| 4 | The feed waits for TDRE before the count, and the count's wait reads TCR alone with a bound of 200,000. | The held-bus cases; the faults "credit not awaited", "flag wait dropped" [host]; the audit's bound [host] |
| 5 | The channel is used only after a yes. | "No yes, no capture" in SCI4's own check; the fault "capture unasked" [host] |
| 6 | While the question is open a byte 0x7f from the card starts a block that the check then decides (7.4). | The table of 7.4; not a scenario of its own (section 18) |
| 7 | A failed check withdraws the answer. | SCI4's own check; the fault "answer not withdrawn" [host] |
| 8 | SSR is read after every start of the transmitter. | The careful flag rule; three faults [host] |
| 9 | Two more markers in the linked reader (9.2). | The audit [host] |

On a console that says yes, the bytes on the wire are today's in every scenario: the same commands, the
same number of bytes clocked, the same results [host].

## 9. The switch, the markers and the build [design]

### 9.1 The switch

`KUI_SCI4`, a make variable and a C macro, default 0.

- **Off**: `sci3.c` compiles to SCI3's bytes. Shown on the sketch: the Standard module built with the
  switch off has the sha256 recorded for SCI3 (`57ceb766...5c46`) [host].
- **On**: needs `KUI_SCI3=1`, the block profile and the paced capture
  (`KUI_NATIVE_VMU_SCI_RX_PACED=1`). Anything else is a compile error. The Standard reader's recipe has
  all three.
- SCI4 is not defined for the stream or for an unpaced capture.
- **Amended 20 December**: [`sci4-off-spec.md`](sci4-off-spec.md) 8.1 defines SCI4 for the unpaced
  capture of the Standard reader without the virtual VMU. With the paced capture it stays what this spec
  says, to the byte. Not built as this note is written.

### 9.2 Markers

A reader built with SCI4 carries, besides SCI3's markers and the paced capture's two:

- `__kui_sci4_resident` = 1.
- `__kui_sci4_credit_max_polls` = 200000.

`__kui_native_vmu_sci_rx_paced_max_polls` stays 10000: it is the flag wait's bound.

**Amended 20 December**: in the unpaced reader of [`sci4-off-spec.md`](sci4-off-spec.md) there is no
credit wait, so `__kui_sci4_credit_max_polls` belongs to the paced capture only (its 8.1).

### 9.3 The recipe

A test recipe of its own, `Makefile.vmu-native-vmu-lite-paced-sci4-test`: it includes
`Makefile.vmu-native-vmu-lite-paced-sci3-test` and adds `-DKUI_SCI4=1` to the resident when `KUI_SCI4` is
1 (its default). With 0 it is SCI3's test recipe unchanged. A recipe whose name holds "test" is not a
reader input (`tools/stage_distribution.py` L60), so the digest does not move and no delivered recipe
changes. The stage, the worker and the capture policy (`paced`) are the recipe's own, unchanged.

### 9.4 The audit's twin

`tools/check_native_vmu_only.py`, `sci_rx_policy` (SCI3 spec 13.2). For a reader with
`__kui_sci4_resident`:

- SCI3's marker must be there too, and `__kui_sci4_credit_max_polls` must be 200000. A reader without the
  SCI4 marker must not have the credit marker.
- `_feed_read` must hold the two base addresses as for SCI3, the number 200000 in place of 10000, and the
  constant 0xa0000000, the uncached alias. The feed carries the alias itself so that this audit, which
  reads its body, can see it.
- `_wait_flag` is checked as for SCI3, with its 10000.

Tried on the sketch [host]: the sketch passes; a feed that reads through the cached address is refused,
and so is one whose count wait keeps the bound of 10,000
([`evidence/sci4-spec/audit-faults.txt`](evidence/sci4-spec/audit-faults.txt)).

Every other gate of the Standard reader runs as for SCI3 (`tests/run_sci3_standard_gates.py`, the recipe's
`sci3-gates` target), with no change.

## 10. Host tests [host]

All on the sketch ([`evidence/sci4-spec/`](evidence/sci4-spec/README.md)).

### 10.1 The model

`tests/sci3_model.h` gains:

- The order bit. A console that honours it (the default, as the owner's does) delivers bytes as sent
  while it is set; `sdir_ignored` models one that does not.
- The bit may change only while SCR is 0.
- After a change the port may start only after a settle or five register writes.
- With the bit set, every byte sent must be 0xff.
- `strict_witness`: turning the transmitter on forgets that TDRE and TEND were read. SCI4's runs set it.

### 10.2 The comparison with today's driver

`tests/test_sci3_block.c`, the Standard reader's profile with the lent table: 39 scenarios, 4,040 lines.

| Compared | Differing lines |
|---|---:|
| Today's driver against SCI3 | 0 |
| Today's driver against SCI4 | 0 |
| SCI3 against SCI4, the lines marked "by design" included | 0 |

### 10.3 Own checks

SCI3's seven own checks pass in the SCI4 build, among them the held-bus check (1,536 cases: 512
positions, three lengths). One is new, "the bit-order question": a console that says yes (three blocks, three captures, four requests, the answer kept across a
release and a claim); a console that ignores the request (no capture, the data right); a wrong token; a
failed check (the answer withdrawn and asked again); a fault under the question; a block lent before any
answer. With `KUI_SCI3_RETRY` the SCI4 build passes nine.

### 10.4 Deliberate faults

19 faults, each one small change to the sketch, each caught
([`faults.txt`](evidence/sci4-spec/faults.txt)):

| In | Faults |
|---|---|
| The feed | The next byte clocked without waiting for the count. The check taking the byte that has no count yet. The last byte left out of the check. One byte too few. The flag wait dropped. No flag read before the first clear. |
| The order bit | Left set after a capture. Changed without stopping the port. Changed right before the start. The question starting the port with no bit interval. The question's request not taken back. |
| The question | The channel used without a yes. A token in the old order taken for a yes. The yes token not taken as the block's token. A failed check leaving the answer standing. A faulted port turned on again. The port not started again. |
| The flag reads | None after the capture. None after `ask`. |

Two faults the model cannot see are refused by the audit (9.4).

### 10.5 SCI3 with the sketch in the tree

`make test-sci3`: exit 0, the eight comparisons identical, ten builds pass. `make test-sci3-faults`: 48 of
48. The Standard module with the switch off: SCI3's recorded bytes
([`sci3-unchanged.txt`](evidence/sci4-spec/sci3-unchanged.txt)).

## 11. What does not change [design; host]

- With `KUI_SCI4` off: every byte of every reader, SCI3's included.
- No reader input: not the pacing, the image layer, the GD service, the stage, the worker or any delivered
  recipe. The digest is unchanged.
- The port's state structure, the lent table's shape and every function name the gates look for.
- The capture policy the stage and the reader agree on (`paced`), and the 64-slot map K-UI's Standard
  binding is made for. K-UI's binding generator accepts a build of the sketch
  (`tools/native_standard_manifest.py`: `PASS`) [host].
- What the game is given: the same bytes, the same results, the same budgets and ceilings.
- The CRC check of every block.

## 12. Which driver a reader gets [owner; design]

The owner's rule: "Prefer SCI4 for 'x' operation unless there's no room and then prefer SCI3."

1. **Where SCI4 applies.** Today: the Standard reader's block read. It applies to nothing else yet. The
   Background readers already check one block while the next arrives and reach 88% of the wire's limit
   (section 4.2) [console, 2 Oct]; they use SCI3 and need no redesign for that. A speed step for them
   would be a driver-only step of its own (section 16, item 12).
2. **Where it fits.** A reader gets SCI4 when, built with it, it passes every gate it passes with SCI3 and
   is smaller than the same reader with today's driver. The Standard reader does: 588 bytes smaller
   (section 3).
3. **Otherwise SCI3.** The same file with the switch off. Nothing else differs between the two builds.
4. **Room that is wanted for something else decides the same way.** Example [count]: a 128-slot map in
   the Standard reader needs 768 bytes. SCI3 leaves 832, SCI4 704, and SCI4 without the question 800. So
   that map fits with SCI3 and, as designed here, not with SCI4.
5. **One module per reader.** Which of the two a delivered module carries is decided when it is built,
   by the owner, after the console stage. Carrying both and choosing per game is not designed here.

## 13. The console stage [design]

No stage is requested by this spec. This is what the build leads to. It is prepared after reading
[`accepted-progress.md`](accepted-progress.md), and follows SCI3 spec 17.1: a manual-copy ZIP with an
exact inventory and a CST date and time in its name, Main merged first, `make test-game-vga`, the linked
catalog and the handoff checked in the module the GUI selects, the module's path, build and payload CRC
recorded, one launch per game. The README names the build the Diagnostics page's first line should show
for each K-UI the package is used with.

### 13.1 What it has to answer

1. Does the Standard reader built from today's source work on the console at all, with today's driver?
   That build has never run there (section 1.1).
2. Does it work on SCI3's base with SCI4's capture: play, saves, no stop page?
3. Did the console say yes?
4. What does the reader's cost per sector become, against the same build with today's driver?

### 13.2 The modules [design]

Two files in the package, both `retail-boot.kui`, built from one clean commit of this branch by the test
recipe. This branch has Main merged, as the VGA rule asks. It is not the merge with the regular-games
line that the test K-UI is built from (section 14): the reader's sources stay Main's.

- **The control**: both switches off. It is byte-identical to `Makefile.vmu-native-vmu-lite-paced` built
  from that commit, as SCI3's build record shows for its control.
- **SCI4**: `KUI_SCI3=1` and `KUI_SCI4=1`.

Built and recorded with them, and sent only if 13.5 asks: the same reader with SCI3 alone, and the module
of the first source commit (15.1).

### 13.3 The launches

**Amended 20 December, after the build** [code; host; owner]: with Virtual VMU Off K-UI loads `retail-physical.kui`, the ordinary resident on the old driver, not this reader, so launches 1 and 2 below could not run SCI4. All three launches run with Virtual VMU On on the test K-UI, which admits both modules; launch 1 is the only baseline. See [sci4-test-delivery.md](sci4-test-delivery.md).

**Amended again 20 December, after the console run** [console]: Dead or Alive 2 cannot run with Virtual VMU On on any driver. K-UI refuses it before a reader starts, because it does not recognise the game's SDK family, so launches 1 and 2 could not run. Naming that game was this plan's mistake. The only game of this stage is Skies of Arcadia. See [sci4-off-spec.md](sci4-off-spec.md) 2.1 and 2.3.

| # | Module | K-UI | Game | Virtual VMU | What the owner does | Why |
|---|---|---|---|---|---|---|
| 1 | Control | The installed `8132389774cc` | Dead or Alive 2 | Off, as this morning (see below) | Play into a match as this morning, return with the usual combination, photograph the return page | The one control: the reader as built from today's source, with today's driver, on the same card and day |
| 2 | SCI4 | The same | Dead or Alive 2 | The same | The same | The numbers: STEP, SECT, PACE, COST16 against launch 1's |
| 3 | SCI4 | The test K-UI (section 14) | Skies of Arcadia | On | To the second fight and the save point, save, power off, start again, load the save | The paced capture was accepted on this game ([`native-skies-read-fix.md`](native-skies-read-fix.md) L7-11); the save exercises the lent port |

- **Launches 1 and 2 need no K-UI change** [code]. With Virtual VMU Off K-UI checks a Standard module's
  capability only, on this branch (`src/apps/games_retail.c` L1384-1405) and in the installed K-UI's
  source (L1420-1441 at `8132389774cc`).
- **The Virtual VMU setting of this morning's run is not on record.** The diagnostics file the owner
  saved at the next launch attempt of the same game, minutes later, shows `Native VMU emulation: Off`
  [record]. That suggests Off. The owner confirms it (section 20).
- **Time.** If the owner films launches 1 and 2 as on other days, the two videos also give the time from
  the launch to the first fight on each driver. Only stills of a video can be read here. No extra launch
  is asked for.

### 13.4 Controls [AGENTS.md, 13 and 15 December]

- **Launch 1 is the only control launch.** It is there for two reasons. The round changes the driver, and
  a timing comparison is one launch on the baseline and one on the change. And the module is built from
  today's source, which differs from the installed module in more than the driver: without launch 1 a
  stop or a changed number in launch 2 cannot be told from a fault or a change of that source.
- **This morning's photograph** of the installed reader is a second reference and costs no launch
  ([`evidence/sci4-spec/return-page-2026-12-20.md`](evidence/sci4-spec/return-page-2026-12-20.md)): it
  says whether launch 1's build reads at the installed build's cost (1,104).
- **Launch 3 has no control.** The installed reader's accepted behaviour is the baseline.
- **If the owner skips launch 1**, this morning's photograph stands in for it. A stop in launch 2 then
  needs launch 1 after all before anything is concluded about the driver.

### 13.5 Reading the result

"Near" means within 20: the figure has moved by that much between sessions on one build.

| Seen | Meaning | Next |
|---|---|---|
| Launch 1 does not start, stops, or plays worse than the installed reader | The Standard reader as built from today's source, not the driver | Stop. The page's photo. No conclusion about SCI4. The source of the test module becomes a question of its own (section 20) |
| Launch 1 plays, COST16 near 1,104 | Today's source reads as the installed build does | Go on |
| Launch 1 plays, COST16 elsewhere | The two builds differ in their read path | Go on. Launch 2 is judged against launch 1 only |
| Launches 2 and 3 play, the save loads after the power cycle, COST16 at most 1,048 | SCI4 works and does what it was designed to do: the reader grants a fourth sector on moving screens | The record, then the owner's decision (section 20) |
| The same, COST16 above 1,048 and more than 20 under launch 1's | Works, with a gain short of the threshold | The record |
| The same, COST16 near launch 1's | Works. No gain shown | The record. The first source commit's module tells which half fell short, if the owner wants to know |
| COST16 far above launch 1's (about 1,250 or more) [estimate] | The console said no, or the answer keeps being withdrawn: blocks come by programmed bytes | Diagnosis before any rebuild. Nothing is wrong with the data |
| Launch 1 plays and launch 2 stops at its first read | The driver: the claim or the first command (SCI3's base), or every block failing its check (SCI4's read of memory, 7.2) | The page's photo. If it does not name the step: the same launch on the SCI3 module tells the base from the speed step |
| Launch 3: K-UI refuses the module ("Standard virtual VMU module does not match this K-UI build") | The test K-UI's entry (section 14), not the driver | K-UI's admission on the host against the packaged bytes |
| Launch 3: a save fails, or reads fail after a save | The loan (SCI3 spec 17.6) | The lease's result on the page |
| No picture on VGA | Not the driver | SCI3 spec 17.6 |

A failed stage changes nothing on the console: the installed module and K-UI are put back.

### 13.6 What this stage cannot show

- A console that ignores the request. That exists on the model only.
- Other games, and the Background readers.
- A delivered module. The test module is built from today's source. The delivered `retail-boot.kui` is a
  replay of an older revision (section 1.1), so a passed stage is followed by the question of section 20,
  item 7, before any delivery.

## 14. The K-UI for Virtual VMU On [code; record; design]

The owner chose to have one (20 December: "Also build a K-UI for VMU On"). It is needed for launch 3
only.

- **Why it is needed** [code]. With the virtual VMU, K-UI starts a Standard module only if it is one of
  the exact modules its binding names (`src/core/native_vmu_standard.c` L44-63;
  `src/apps/games_retail.c` L1406-1409). The binding (`resources/updater-bindings/vga-standard.h`) has
  four: MANIFEST `5032d31d211d`, PREVIOUS `9e3295bcfaec`, PRIOR_VGA `a9b5e77aa222` and PRESERVED
  `f8807cb16561`, the module on the owner's console.
- **Which K-UI the console runs** [record]. Build `8132389774cc` (section 1.1). Its line's binding header
  has the same four blocks, and its launch code makes the same two checks
  (`src/apps/games_retail.c` L1420-1447 at that commit) [code]. That commit contains Main and every other
  line `docs/gui-lines.json` names. The regular-games line has gone on since: 34 commits, in reader
  sources, tools and tests [GitHub and a fetch of the line, 20 December].
- **The test K-UI's base** [AGENTS.md; design]. The line the console's K-UI was built from, at its head,
  with this branch merged in. `python3 tools/check_gui_lines.py` is run from that clean checkout and has
  to pass: it asks for every line's head, and a build at `8132389774cc` itself would fail it on those 34
  commits. The merge must leave the reader inputs as the line has them: the digest of the merge equals
  the digest of the line's head. Then no delivered module of any line can change, and none is rebuilt. If
  the digests differ, the line's delivered modules are rebuilt from the merge and compared, as the rule
  asks. A merge that does not go cleanly is reported, not repaired in the same step.
- **Tried on 20 December** [host]: this branch at `aa3649d` merges into that line's head (`2236bae`)
  without a conflict, and the merge's reader-inputs digest is the line's own
  (`8d89cc28564594e9530e4f674d304f62b8a738dc93a6f999183b7f7735fe405c`). The merge was not committed, and
  no K-UI was built from it.
- **The test K-UI's binding** [AGENTS.md; design]. Every block the base's header has is kept byte for
  byte: the default Standard bindings are to be preserved in later K-UI builds for this installation.
  One block is added for the SCI4 module under a name of its own (`KUI_NATIVE_STANDARD_TEST_BUILD`,
  `..._TEST_PAYLOAD_BYTES`, `..._TEST_PROFILE_OFFSET`, `kui_native_standard_test_sha256`). The generator
  (`tools/native_standard_manifest.py`) makes it from the clean commit the module is built from; it
  accepted a build of the sketch (section 11). The header is a generated file handed to the build with
  `NATIVE_STANDARD_MANIFEST=` (`Makefile.dc` L11, L33). The tracked header is not edited.
- **One entry in K-UI's source** [design]. `kui_native_vmu_standard_recognize`
  (`src/core/native_vmu_standard.c`) gets a fifth block of the same form as the four it has, compiled
  only when the header defines `KUI_NATIVE_STANDARD_TEST_BUILD`. With the tracked header the object's
  code and data are the same before and after; the build compares them. Neither that file nor the header
  is a reader input [host: `reader_input_paths`].
- **Not chosen**: the SCI4 block in the place of one of the four. It needs no source change, and it drops
  a module the rule says to keep.
- **The control module is not in the binding.** It runs with Virtual VMU Off only.
- **The package** [AGENTS.md]: identical `KUI/boot.kui` and `KUI/runtime.kui`; K-UI's admission run on
  the host against the packaged bytes of both modules for the setting each is used with; the build
  recorded as `installed` in `docs/gui-lines.json` with `8132389774cc` as the one before it; the README
  with the Diagnostics page's first line for the installed and for the test K-UI, and the steps to put
  `8132389774cc` back.
- **This branch as a K-UI line** [design]. A thread that changes K-UI is listed in `docs/gui-lines.json`
  so that later K-UI builds carry its work. The entry here is a test entry that goes away with the
  test, so the listing is left to the owner's decision after the stage. Until then the README says that
  a K-UI from another thread refuses the SCI4 module with Virtual VMU On, by its own message.
- **If the K-UI's build stops**, launches 1 and 2 do not depend on it. Whether the modules then go out
  without it is the owner's call.

## 15. The build [design]

### 15.1 Commits

0. **Source, if the owner agrees (section 20, item 4): SCI3's one flag read.** After the capture's end
   SCI3 reads SSR once it has turned the port on again (section 17, finding 1). The stand-alone module of
   stage 1 must rebuild to its delivered bytes. SCI3's Standard module gets new recorded bytes, and stop
   rule 1 goes by those from then on.
1. **Source: bytes as sent, and the check during the capture.** In `sci3.c` behind `KUI_SCI4`: the
   constants, `AS_SENT`, `ask`, the question in `data`, the request around the capture, the three flag
   reads, and a feed that takes the CRC16 from memory but still waits in SCI3's order (the count with its
   three reads and 10,000 polls, then the flag wait). The byte before is added right after the clock, as
   in step 2 of 6.7, so that the check is under the wire in this commit already. With it: the model's
   rules (10.1), SCI4's own check, the faults that apply, the two SCI4 builds in `tests/run_sci3.sh`, the
   audit's twin without the credit bound, and the test recipe. No reader changes; the digest prints
   unchanged.
2. **Source: the shorter wait between bytes.** The feed's order of 6.7, the count's bound of 200,000,
   the marker `__kui_sci4_credit_max_polls`, the audit's bound, and its faults.
3. **Record**: sizes, gates, host results and faults of the built module, as
   `evidence/sci3-standard-build/` has them for SCI3.
4. **K-UI source: the test entry in the Standard recognizer** (section 14). Made when the package is
   prepared, on the K-UI's base. It does nothing without the generated header.

The sketch is the sum of 1 and 2. Commit 1 alone was not measured. It exists so that a console result can
be traced to one of the two changes: its module is the first thing to try if the stage shows no gain
(13.5).

Both source commits come before the one console stage. The owner's choice to skip ahead already puts
SCI3's Standard reader and SCI4 into one round; section 20 asks whether that round may carry both commits.

### 15.2 What the build takes from the sketch

[`evidence/sci4-spec/sketch.patch`](evidence/sci4-spec/sketch.patch) is the reference for the code, the
model and the test. Its host script and fault list go into `tests/run_sci3.sh` and
`tests/sci3_faults.py`, so that `make test-sci3` and `make test-sci3-faults` cover SCI4 from then on.

### 15.3 Stop rules

Stop and report, without trying to repair it in the same step, when:

1. **Switch off**: SCI3's Standard module or the stage-1 stand-alone module differs from its recorded
   bytes, or any delivered recipe's commands differ, or the digest moves.
2. **The owner's size rule**: the reader with SCI4 is not smaller than with today's driver (12,104).
3. **Code**: the reader with SCI4 is more than 32 bytes over the sketch (11,516), or has less than 672
   bytes free.
4. **Stack**: any gate figure is deeper than today's (768, 1,160, 1,492, 1,936), or BSS is not 2,112.
5. **A host comparison** with today's driver differs anywhere, or a deliberate fault is not caught.
6. **A gate** fails for a reason other than a name of the old driver (SCI3 spec 13).
7. **Another file must change**: anything outside `sci3.c`, the test recipe, the audit's twin, `tests/`
   and the top-level `Makefile`'s test targets, and for commit 4 `src/core/native_vmu_standard.c`. In
   particular no reader input.
8. **The test K-UI's base** (section 14): the merge does not go cleanly, `check_gui_lines.py` does not
   pass on it, its digest differs from the line's and a delivered module does not rebuild to its bytes,
   or K-UI's object differs with the tracked header.

## 16. Considered and not built [design]

| # | Idea | Why not now |
|---|---|---|
| 1 | A free-running capture that lets bytes be lost and reads the block again | It removes the pacing's wait, which is under 40 µs a block (4.3). A lost byte costs a restart of the run, in the busy scenes where speed matters, and real bus holds cannot be tested on the host. Pacing is what made Skies of Arcadia work. |
| 2 | The stream's 513-byte reception in the Standard reader | The image layer's block buffer has no 513th byte, and it is a reader input. |
| 3 | Keeping the run open from one step to the next | About 5% [estimate]. It breaks the rule that no open run survives a return to the game or a release of the pins. |
| 4 | Capturing straight into the game's memory | The image layer's interface and alignment. A reader change, not a driver change. |
| 5 | The whole port in the card's order, commands included | It would drop the bit turning everywhere. But sending anything other than 0xff with the bit set has never run on the console, the save worker writes through the port, and a console that turned reception but not sending would send CMD18's first byte (0x52) as 0x4a, which is CMD10's. |
| 6 | Larger steps: the pacing's caps and thresholds | The reader's policy, a reader input. A separate step, which a cheaper sector makes cheaper. |
| 7 | The check a word at a time | Larger, and no faster: the byte-wise step already fits in the byte's time on the wire. |
| 8 | K-UI asks the question once and hands the reader the answer | Gives back 108 bytes (section 3). It needs K-UI's driver to ask and the launch profile to carry the answer. A later option if the room is wanted. |
| 9 | The first block's check as the question, instead of its token | No doubt about a bad token (7.4), and a console that says no would keep SCI3's speed. It needs SCI3's bit turning kept beside SCI4's feed, about 100 bytes more [estimate]. |
| 10 | Remembering a no, to stop asking | The flag has two states. A third costs BSS (section 3). Asking costs a console that says no a few microseconds a block. |
| 11 | After a failed check, never using the channel again in that launch | A real card error would then slow the rest of the session. |
| 12 | SCI4 for the Background readers | They need no redesign: SCI3's stream is their driver behind the interface they have. SCI4's step has nothing to add there: the stream already checks a block while the next arrives and is at 88% of the wire's limit. What is left is about 30 µs between blocks (reset, reselection, token search, DMA start: the stream record, L191-193) and the check's processor time, which the order bit would shorten for the game's benefit, not the wire's. Test 74 put the order bit alone at 1.8 µs a block in such a stream. A driver-only step of its own, worth a few percent at best [estimate], if the owner wants it. The larger step is SCI2's way: many blocks captured in one unbroken run and sorted out afterwards (`src/experimental/sci2/reader.c`), which reads back at 1,485 KiB/s in K-UI, 98% of the wire's limit ([`sci2-ripper.md`](sci2-ripper.md) L46-47) [console, 15 Dec]. In a game one lost byte spoils the rest of such a run, and its buffer comes out of the game's memory. The Toy Commander stream reader does it for one game (Tests 72 to 75). For every game it is a redesign of the Background reader's receiving side, and not considered here. |

## 17. Findings about SCI3, its spec and its records

Found while this spec was prepared. None changes what SCI3's stage 1 showed about the driver.

1. **SCI3's capture clears TDRE on a read made before the transmitter was stopped** [host]. After a
   capture SCI3 writes SCR = 0, then SCR = 0x30, and the next programmed byte clears TDRE on the strength
   of the TEND read before those writes (`sci3.c`, the capture's end). Today's driver reads TDRE again
   first. Under the model's careful rule SCI3's block profile stops in its first captured block; SCI4
   passes. Whether the console minds is not on record. If it did, SCI3's Standard reader would fail its
   first read with a latched fault, not with wrong data. SCI4 has the read. **SCI3 should get the same
   one read, as a commit of its own, before its Standard reader is ever run on a console** (section 20).
   The stream profile hands the port back through `configure`, which reads SSR after it has turned the
   port on (`sci3.c` L306-307) [code]. It was not run under the careful rule.
2. **SCI3 spec 2.2 describes SCI4 as "shorter gaps between blocks, mostly in the scheduler".** That was
   written with the Background readers in mind. For the Standard reader the time is in the block itself
   (section 4), and SCI4 is this spec.
3. **SCI3 spec 12.2 and 17.3 name `Makefile.dc`'s reader as "Standard, Virtual VMU Off".** The delivered
   Standard module, `retail-boot.kui`, is built from `Makefile.vmu-native-vmu-lite-paced` and serves both
   settings with the paced capture (`tools/build_vga_sd.py` L26-27).
4. **A console stage of a Standard module with Virtual VMU On needs a K-UI built for it** (section 14).
   SCI3 spec 17.1 says "K-UI is not changed".
5. Already in SCI3's Standard record: forcing the run reader out of line costs 180 bytes, and
   `tools/package_vmu_maple_observe.py` is a reader input, so its frame check runs from the gate script.
6. **The stage-1 record names the K-UI as `67db511b7a9d`.** The owner's diagnostics file of that morning
   shows `8132389774cc`, a delivery of the regular-games line on 19 December that `docs/gui-lines.json`
   on Main does not name yet. The stage-1 package's check (`--installed-has`) and its README went by the
   older record. The record is amended. What it says about the driver stands: the return page names the
   module that ran.
7. **SCI3 spec 17.3 plans the Standard stage with "No control launch".** A Standard module built from
   today's source differs from the installed one in more than the driver, and that build has never run
   on a console (section 1.1). Without a control from the same commit a fault of the source cannot be
   told from a fault of the driver. Section 13 has one control launch for that.
8. **The delivered Standard module is not built from today's source** (section 1.1). Turning a switch on
   in today's recipe does not by itself change what is delivered. Section 20, item 7.

## 18. What stays unmeasured

- **Nothing of SCI4 has run on a console**, and neither has SCI3's Standard reader, nor the Standard
  reader built from today's source with today's driver (section 1.1).
- **Every time in sections 4 and 5 that is not a record is an estimate.** The check has never been timed
  in the Standard game reader, the pacing's cost is bounded and not measured, and the return page gives
  the slowest recent step's cost, one number per session, which has moved by 20 between sessions.
- **What a player sees** is not predicted (section 5).
- **Bytes received with the transmitter on and the order bit set, and programmed bytes with it set**, have
  not run on a console (7.3). The question is the safeguard.
- **A read of memory a few instructions after its byte's count** has not run on a console at that
  distance (7.2).
- **A bad token while the question is open** (difference 6) is reasoned in 7.4 and has no scenario of its
  own. The scenarios with a wrong token use other values.
- **The model is not the hardware.** Its rules for the order bit are today's records and the manual's
  start-up order.
- **The sketch is not the build.** Commit 1 alone was not measured (15.1).
- **Not run on the sketch**: the whole `check_native_vmu_only.py` audit, which on this branch refuses
  today's reader too before it reaches the driver (SCI3's Standard record), the VGA check and
  `check_gui_lines`.
- **A console that ignores the order bit** exists on the model only. How slow it would be is an estimate.
- **Which Virtual VMU setting this morning's run had** is not on record (13.3).
- **The work of a byte in the feed** (6.7) is counted in instructions and estimated in time. The cost of
  an uncached read is taken from another reader's result.
- **The test K-UI** is designed here and not built. The merge with the regular-games line was tried and
  discarded (section 14). The recognizer's entry and the checker's run on the merge were not tried.

## 19. Effort per step [AGENTS.md, 14 December table]

| Step | Effort | The table's reason |
|---|---|---|
| The build: commits 0 to 3 | High | A build from a spec. |
| The independent read of the build | High | The independent read. |
| The test K-UI: commit 4, the merge with the regular-games line, its checks | High | A build from a spec. |
| The test package and its README | Medium | Packaging. |
| Recording the console result | Medium | Recording results. |
| A stop whose page names the failing step | High | It then only needs tracing. |
| A stop, a hang or a result the page does not explain | Max | A console stop whose cause the page does not show. |
| Commits, evidence copies | Low | Housekeeping. |

Fable: only with the owner's go-ahead. This spec was written on Fable at max by the owner's instruction of
20 December ("the spec goes at Fable 5.2 MAX").

## 20. Open questions for the owner

The build goes by the recommendation in each item unless the owner says otherwise. Items 1 and 3 need the
owner.

1. **The go-ahead for the build**, and on which model. Recommended: Opus at high effort, as the table
   says for a build from a spec.
2. **One console round for both source commits?** Recommended: yes. The round is the one of section 13,
   and the first commit's module is the fallback if it shows no gain. The alternative is a round after
   each commit.
3. **Was Virtual VMU Off in this morning's Dead or Alive 2 run on the Standard reader?** The diagnostics
   file saved minutes later says Off (13.3). Launches 1 and 2 use the same setting.
4. **SCI3's one flag read** (section 17, finding 1). Recommended: yes, as a commit of its own ahead of
   SCI4's, so that the fallback of section 12 is ready. It changes SCI3's Standard module, which was never
   delivered, by a few bytes, and must leave the stage-1 stand-alone module's bytes alone.
5. **The question stays in the reader?** Recommended: yes for now. It is 108 bytes, and it is what makes
   SCI4 safe on a console nobody has tested. Moving it into K-UI is item 8 of section 16.
6. **The test K-UI's base.** Recommended: the regular-games line at its head with this branch merged in,
   as the one-K-UI rule and its checker ask (section 14). It carries that line's 34 commits since the
   K-UI on the console was built. They are in reader sources, a recipe, tools and tests; whether any of
   them reaches K-UI's own binary shows when it is built. The alternative is the console's own commit
   `8132389774cc` plus the one entry, which the checker refuses and which therefore needs the owner's
   word.
7. **After a passed stage: which source a delivered SCI4 reader is built from.** The delivered
   `retail-boot.kui` is a replay of revision `ec04bb0b` with a rebuilt VGA stage, not a build of today's
   source (section 1.1). Two ways, each a step with a spec of its own: the delivered module moves to
   today's source, for which the Standard recipe's whole linked audit has to pass on today's stage first
   (it refuses today's control at the stage's resume publication); or the replay keeps its revision and
   gets the driver added. Either way the digest moves, and every accepted reader is rebuilt to its
   delivered bytes first, as the 15 December rule asks. Nothing in this spec or its build turns a switch
   on in a delivered recipe.
