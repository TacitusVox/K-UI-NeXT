<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the run reader, SCI3 taking several blocks in one reception in the stand-alone Background reader

**Unfinished draft, not to be built from.** Sections 1 to 5 of a planned 18 were written on 21 December 2026
(CST) before this thread stopped. The spec that was built and run is
[`background-run-spec.md`](background-run-spec.md). Known errors in this draft are listed in
[`evidence/run-reader-spec/README.md`](evidence/run-reader-spec/README.md).

Written 21 December 2026 (CST). **Not built. Not run on a console.** For a build at high effort.
It follows [`sci3-spec.md`](sci3-spec.md) and SCI3's stage 1 as built on branch
`claude/project-thread-f3qmr9` at `814d9fb7` and run on the owner's console on 20 December
([`sci3-stage1-result.md`](sci3-stage1-result.md)), the two run probes
([`run-probe-result.md`](run-probe-result.md), [`run-probe2-result.md`](run-probe2-result.md)) and the two
design studies of 20 December, "Background reading at wire speed" and "SCI4 inside the Background reader"
(Claude Docs of this project, not in the repository; this spec repeats what it uses of them).
The evidence is in [`evidence/run-reader-spec/`](evidence/run-reader-spec/README.md): the design as a patch
that links into the reader, its byte and stack counts in five switch settings, a host check of 14 cases with
its results, 48 deliberate faults, the readers that must not change rebuilt beside it, and the speed
estimate as a script.

Tags: [code] this repository's source at `814d9fb7`; [record] a delivery or console record under `docs/`;
[console] run on the owner's console; [host] host-checked: the host model, or a host run of the reader's
own code; [count] counted from the compiler's or the linker's output; [estimate] arithmetic on records and
counts; [inference]; [design] a choice made here; [owner] the owner's words; [study] one of the two design
studies. Nothing of the run reader has run on a console. A [console] tag below always belongs to software
that has run there.

Words. A **block** is one 512-byte card block with its token and CRC16. A **reception** is one job of DMA
channel 1: today always one block. A **run** is a chain of receptions of several blocks each, stored
straight into the destination of the game's read. To **lift** a block is to check it and move it from the
run into a receive area. A **block alone** is a block received as today.

## In short

- **The owner's request** [owner, 20 Dec]: "I want the speed and Background, if possible". After the second
  probe the owner chose "Write the spec (Fable, max)" [owner, 21 Dec], and added: "DOA2 will lag in the
  background reader for about 5 seconds prior to a fight starting, when the characters are introducing
  themselves. During the fight, solid gameplay."
- **What the run reader is** [design]. One switch, `KUI_SCI3_RUN`, in SCI3's file and in the Background
  reader's scheduler, for the stand-alone New reader on SCI3. Today the card's stream is stopped after every
  block and started again, 2,600 times a second. With the switch on, up to eight blocks arrive in one
  reception, straight into the part of the game's buffer that the read has not filled yet, and the next
  reception starts before those blocks are checked. Each block is then checked against its CRC16 and moved
  to its place, as today. With the switch off the reader is stage 1's, byte for byte.
- **What it costs, measured on the sketch** [count]. In the stand-alone New reader with the 128-slot map:

  | | Today's driver | SCI3, stage 1 | Control (room step, rows) | Run reader |
  |---|---:|---:|---:|---:|
  | Free low memory, bytes | 32 | 960 | 1,632 | 352 |
  | Module, bytes | 74,476 | 73,556 | 73,716 | 74,992 |
  | Reader's stack, worst of 240 allowed | 204 | 208 | 212 | 220 |

  The runs take 1,280 bytes of low memory. They fit only because the reader's launch-only code moves out of
  low memory first (the **room step**, 736 bytes freed, section 5.10). Section 3 has every figure.
- **What it should buy** [estimate]. Reading at about 98% of what the wire allows where today's stream
  reaches 87%: 337 µs a block against 378. On Dead or Alive 2, where about one block in 150 loses a byte
  and costs a card restart, that is about 94% against 84%: **about a tenth more data per second while the
  game is reading**. The stream also needs the processor's attention once every 2.7 ms where today it
  needs it every 0.38 ms. The processor's work per block does not fall (section 4).
- **What it does not promise** [inference]. Whether the five seconds before a fight get smoother is not
  known. The records do not say what causes that lag: the wait for data, the processor time the reader
  takes, or the game's own work. A tenth more data helps only with the first. The console stage is built to
  answer exactly this, on the scene the owner named (section 12).
- **What it rests on** [console; record]. This card sends exactly one idle byte between two blocks when it
  is clocked without a stop: three console records say so, and SCI2 read at 98% of the wire's limit on that
  footing. The run reader plans each reception's length with it, checks at every reception's end that the
  card did stop where planned, and gives the planning up for the session when it did not (section 6.6).
- **What is new in kind** [design]. For the length of a read, the bytes of the card's stream (tokens, data
  with its bits turned round, CRC bytes) lie in the part of the game's buffer that the read has not
  delivered yet, up to about 13 KB ahead of the delivered data. A finished read leaves the buffer exactly
  as today. A game that uses that part of its buffer while the read is running would see those bytes. No
  record says whether any game does (section 6.8). This is the reason the switch is per recipe and off.
- **What stays** [design; host]. Every block is checked against its CRC16 before the game gets it. No block
  is repaired. A lost byte costs what it costs today: the block it hit and one card restart. The owner's
  rule on the blocks per call (20 and 25) is untouched [owner, 20 Dec].
- **Host checks** [host]. The reader's own scheduler and the sketched driver on the card model: 7,575 reads
  compared byte for byte, a byte lost at each of 6,495 positions, 225,782 receptions that all had the
  length the design foresees. 48 of 48 deliberate faults are caught. SCI3's own suite passes with the
  sketch in the tree, and a build with the runs compiled in and none started gives today's driver's
  transcripts line for line. With the switches off, the stand-alone reader on either driver and the
  Standard reader's three test modules rebuild to their recorded bytes (section 10).
- **What comes next** [design]: the build in four source commits (the room step, the rows, the driver, the
  scheduler) and a record, then one console stage of two launches of Dead or Alive 2: the run reader, and
  the same build with the runs off (section 12).
- **Found on the way** [host; inference]:
  1. The last block of every read arrives alone, whatever the read's length, because the wire's bytes of a
     read's last blocks never fit in what is left of its buffer (section 6.9).
  2. Three of SCI3's 77 deliberate faults name lines the first sketch had changed. The sketch was reshaped
     to leave two of them alone, and the third fault is re-pointed with a twin (section 10.5).
  3. The second probe's record lacked the owner's words of 12:26 AM. They are recorded with this spec.
- **Effort** [AGENTS.md, 14 December table]: the build, high. The independent read, high.

## 1. Baseline, scope and rules

### 1.1 The base [code; record; count]

- **The source**: branch `claude/project-thread-f3qmr9` at `814d9fb7`, which holds SCI3
  (`src/experimental/sci3/sci3.c`), SCI4, both run probes and their records.
- **The reader**: the stand-alone New reader (Background loading New, Virtual VMU Off), file
  `KUI/apps/games/retail-native-standalone.kui`, with the 128-slot map.
  - As distributed it is build `5032d31d211d` on today's driver. Built from `814d9fb7` with today's driver
    it has 32 bytes of low memory free [count, built for this spec].
  - With SCI3 it is the module of stage 1 (`make -f Makefile.native-standalone-sci3-test`): 960 bytes free,
    module sha256 `b8999124...5818`. Stage 1 ran Dead or Alive 2 on the console and passed; the owner:
    "SCI3 is exactly how regular SCI was" [console; owner, 20 Dec].
  - Whether the distributed recipe turns SCI3 on is still the owner's open decision
    ([`sci3-stage1-result.md`](sci3-stage1-result.md), "Next"). The run reader needs SCI3: on today's
    driver nothing of it fits.
- **The game's image on the owner's card** [record; study]: Dead or Alive 2 as a 2352-byte image, of which
  the game is given 2048 bytes of each sector. A sector is 4.6 card blocks, and two sectors share a block.
- **The stream today** [code]: `sci3-spec.md` sections 6 and 7. One reception of 513 bytes per block into
  one of two receive areas; the next block's reception is started before the block is checked and copied;
  a lost byte ends the reception and the card is started again at that block.

### 1.2 Scope [design]

- **In**: the stream of the stand-alone New reader on SCI3, in a recipe of its own whose name holds "test".
- **Out**, each a compile error with the switch on: the block profile (the Standard readers), the lent
  port (the combined reader and its virtual VMU), SCI3's sliced waits and its revival, Windows CE, and any
  reader on today's driver.
- **Not touched**: the blocks a call makes sure of (`TARGET_X` 20, `TARGET_Y` 25) and the eight blocks an
  interrupt entry may deliver. The owner on the older settings: "Yeah that 20/25/30 blocks per call
  setting...all of them were bad. What we have today is probably better than back then." [owner, 20 Dec].
- **Not a delivery**. No distributed recipe changes. Which readers get runs is decided after the console
  stage, by the owner.

### 1.3 Rules this spec works under [AGENTS.md; owner]

- One behaviour change per source commit; documents and evidence in commits of their own.
- A game reader's driver changes only behind a switch that is off in every delivered recipe (15 December).
- Every SD block keeps its CRC check. A lost byte is never repaired in place without a second check
  ([`sci-damaged-block-reread.md`](sci-damaged-block-reread.md), 6 November). The run reader repairs
  nothing: a block that fails is read again.
- If the reader-inputs digest moves, every accepted reader is shown to rebuild to its bytes.
- Main is merged into the test branch before a native reader is built, and `make test-game-vga` runs for a
  changed native reader. A console package is a manual-copy ZIP with an inventory, a CST date and time and
  the build in its name. At most two controls and one launch per game.
- A step does what it names and says what is unmeasured.

## 2. What the owner asked for [owner]

| When (CST) | Words | What this spec takes from them |
|---|---|---|
| 20 Dec | "the biggest advantage of SCI2 was that speed almost topped out at the very max the interface could handle. I mean it's nice SCI3 is smaller, but I also wanted it to be faster" | The yardstick is the wire's limit, which SCI2's planned runs reached to 98% |
| 20 Dec | "SCI4 only really works with background off. Some games really need background, but SCI4 is a more efficient driver. I want the speed and Background, if possible" | The goal: wire speed inside the Background reader |
| 20 Dec, 10:00 PM | "Yeah that 20/25/30 blocks per call setting...all of them were bad. What we have today is probably better than back then." | The per-call numbers stay as they are |
| 20 Dec | "A bit better than SCI3, and curiously slightly better than the background loader in gameplay. Background doesn't do much on DOA2" (of SCI4 in the Standard reader) | Dead or Alive 2 is the game where the Background reader has the least to show, and so the test game |
| 21 Dec, 12:24 AM | Chose "Write the spec (Fable, max)" on the card "Write the spec for a fast Background reader on DOA2 now?", whose text was: "I write the run reader spec on Fable at max effort, with the load-versus-fight caveat as an open question for its first console test." | This spec, and section 12's question |
| 21 Dec, 12:26 AM | "DOA2 will lag in the background reader for about 5 seconds prior to a fight starting, when the characters are introducing themselves. During the fight, solid gameplay. If I were to do SCI4, it would lag for that initial period and also a good five seconds into a match" | The scene the console stage is judged on: the introductions before the first fight, and the start of the match |
| 20 Dec | "I don't want to save usage on this SCI3 driver. EVERYTHING hinges on this driver, so yeah." | Max effort for this spec |

## 3. What it costs [count; host]

All from links of the whole module, sketch applied to `814d9fb7`, 128-slot map
([`evidence/run-reader-spec/sizes.txt`](evidence/run-reader-spec/sizes.txt)). The reader's low memory ends
at its stack's bottom, `0x8c007ea0`; "free" is the distance from `__retail_resident_bss_end` to it.

| Build | Switches | Resident in low memory, bytes | Launch-only code, bytes | Free, bytes | Module, bytes | Stack, worst |
|---|---|---:|---:|---:|---:|---:|
| Today's driver | `KUI_SCI3=0` | 12,272 | in the resident | 32 | 74,476 | 204 |
| SCI3, stage 1 | all new switches off | 11,352 | in the resident | 960 | 73,556 | 208 |
| Rows only | `KUI_SCI3_RUN_ROWS=1` | 11,400 | in the resident | 896 | 73,604 | 212 |
| Control | `KUI_COLD_INIT=1 KUI_SCI3_RUN_ROWS=1` | 10,672 | 724 | 1,632 | 73,716 | 212 |
| Run reader without the rows | `KUI_SCI3_RUN=1 KUI_COLD_INIT=1` | 11,900 | 724 | 416 | 74,944 | 220 |
| **Run reader** | `KUI_SCI3_RUN=1 KUI_COLD_INIT=1 KUI_SCI3_RUN_ROWS=1` | 11,948 | 724 | **352** | 74,992 | **220** |

- **The account.** The rows cost 64 bytes. The room step frees 736. The runs cost 1,280: 1,632 less 352.
  Without the room step the run reader would be 384 bytes over, and 320 over without the rows.
- **The stack** [count]. The reader's own stack is 304 bytes, of which its gate keeps 64 as a margin, so a
  path may use 240. The deepest path with runs is the interrupt entry starting a reception:
  `kui_retail_async_irq(16) -> deliver(80) -> kui_sci_stream_poll(12) -> chain(40) -> token(8) -> await(20)`,
  with the 44 bytes of the entry's own frame: 220. Stage 1's deepest is the return page at 208.
- **No new memory** [code; count]. The reader's BSS is 3,712 bytes in all six builds. The run keeps its
  state in fields of `struct kui_sci_stream_state` that SCI3's stream leaves zero (section 5.2), and the
  scheduler's one new word lies in four spare bytes of a gap in its own structure.
- **With every new switch off the module is stage 1's** [count]: the package, the resident and the stage
  are identical byte for byte, sha256 `b8999124...5818` (section 10.6).
- **Not counted**: nothing here is a time. Sizes are of the sketch; the build may differ by a few bytes and
  has a stop rule for more (section 13.3).

## 4. Where the time goes today, and what a run changes [console; record; estimate]

### 4.1 One block today [code; console]

1. The token is waited for by programmed bytes.
2. Channel 1 stores the block's 512 data bytes and its first CRC byte, 513 bytes, while the receiver clocks
   the card.
3. The receiver takes one more byte, the second CRC byte, which stays in its register. The byte after that,
   the card's idle byte, finds the register full and is lost: the receiver stops and raises its error
   interrupt. That stop is the pause between two blocks, and the interrupt is the reader's cue.
4. The reader ends the reception, resets the port, waits for the next token and starts the next reception.
   Only then does it check and copy the block that arrived.

Step 4 is the stream's whole overhead. On the wire the same place needs three bytes: the second CRC byte,
the idle byte and the token.

### 4.2 What is on record

| Fact | Figure | Source |
|---|---|---|
| The wire | 0.640 µs a byte | [`evidence/sci-async-speed-cmd18-2026-10-02.md`](evidence/sci-async-speed-cmd18-2026-10-02.md) L129-146 [console, 2 Oct] |
| This card under continuous clocking | "block, CRC, one 0xff, token, next block": 516 bytes a block, 330.2 µs, about 1,510 KiB/s. "Every gap was exactly 1 byte" over 31 blocks | the same |
| Today's stream, one block all in | 377.9 µs, 1,323 KiB/s: 87% of that limit (the record rounds to 88%). Of it 344.6 µs receiving (the 513 bytes are 328.3) and 30.4 µs between receptions; its check, 54.5 µs, overlaps the next block | [`evidence/sci-async-cmd18-stream-2026-10-02.md`](evidence/sci-async-cmd18-stream-2026-10-02.md) L185-195 [console, 2 Oct, K-UI's own test, a quiet bus] |
| The same gap in a game session | "The card's gap is one idle byte before the token in both notes, not two." | [`toy-wire-stream-test-69.md`](toy-wire-stream-test-69.md) item 5 [console] |
| Planned receptions of many blocks | SCI2's reader plans `514 + (blocks - 1) * (515 + gap)` bytes per reception and reads a rip back at 1,485 KiB/s, 98% of the limit | `src/experimental/sci2/reader.c` [code]; [`sci2-ripper.md`](sci2-ripper.md) L44-47 [console, 15 Dec, K-UI, a quiet bus] |
| A card restart | 2.0 ms until the card's first block, besides the commands | [`toy-wire-stream-test-76.md`](toy-wire-stream-test-76.md) item 6 [console] |
| Sorting a block that has arrived | 42 µs in November's stream reader (33.7 to take it, 8.4 to pass it on). This reader's own figure is not measured | [study, from Test 76, console, 15 Nov] |
| Lost bytes in Dead or Alive 2, stage 1's kind of reception | 764 of 90,925 blocks (0.84%), 397 of 66,165 (0.60%), 438 of 66,171 (0.66%) in three launches | [`sci3-stage1-result.md`](sci3-stage1-result.md), the two probe results [console, 20 and 21 Dec] |
| Long receptions in Dead or Alive 2 | 121 of 188 probes took a whole 64 KiB without a lost byte. 54 lost one in their first KiB after a GD call returned. Past the first KiB: one lost byte per 614 KB | [`run-probe2-result.md`](run-probe2-result.md) [console, 21 Dec] |
| Who delivers in Dead or Alive 2 | 15,843 blocks by the reader's interrupt in 16,271 entries, 50,500 by the game's GD calls, 2,788 of those calls waiting | the same |
| The game's reads | About 33 sectors each in October; the last request of stage 1's launch was 218 sectors | [study, from October's runs]; [`sci3-stage1-result.md`](sci3-stage1-result.md) [console] |

### 4.3 A run's reception [design; estimate]

A reception of n blocks stores `513 + (n - 1) * 516` bytes and then ends as a block's does, once. The
turn between two receptions is today's (49.6 µs between the last stored byte and the next first one, 47.7
more than the wire's three bytes) plus two things the run adds to it: a walk over what arrived and the
purge of a longer span, taken as 8 µs [estimate; 4 to 16 gives the ranges below].

| Blocks per reception | µs a block | Of the wire's limit |
|---:|---:|---:|
| 1 (today) | 377.9 | 87.4% |
| 2 | 358.1 | 92.2% (91.2 to 92.7) |
| 4 | 344.2 | 96.0% (95.4 to 96.2) |
| **8** | **337.2** | **97.9% (97.6 to 98.1)** |
| 16 | 333.7 | 99.0% (98.8 to 99.0) |

Whole reads do nearly as well, because the design's receptions are eight blocks long except at a read's
edges. Counted on the host model, each read following another as a game's do
([`counts.txt`](evidence/run-reader-spec/counts.txt), [`estimate.txt`](evidence/run-reader-spec/estimate.txt)):

| Read, 2352-byte image with 2048 bytes delivered | Blocks over the wire | Receptions | Blocks alone | Of the wire's limit |
|---:|---:|---:|---:|---:|
| 1 sector | 4 | 1 | 1 | 92.2% |
| 4 sectors | 18 | 3 | 1 | 96.4% |
| 8 sectors | 36 | 5 | 1 | 97.3% |
| 32 sectors | 147 | 19 | 2 | 97.6% |
| 250 sectors | 1,148 | 146 | 1 | 97.9% |

The counts are the model's [host]. The percentages are the estimate above applied to them.

### 4.4 On Dead or Alive 2 [estimate]

- **Lost bytes.** In the three launches 0.60 to 0.84% of blocks lost a byte, each costing a restart of
  2.15 ms and half a block: 14 to 20 µs a block on average. Today that makes 392 to 397 µs a block, 83 to
  84% of the limit.
- **With runs**, if as many bytes are lost per block as today: 351 to 357 µs, 93 to 94%. That is 10 to 12%
  more blocks per second.
- **Why the count of lost bytes should stay about the same** [inference]. The probes put most lost bytes
  in the first KiB after a GD call returns, and few later: one per 614 KB. A reception that is in flight at
  such a moment is cut whether it holds one block or eight, and what is lost is the block the byte hit,
  not the reception (section 6.5). What the probes could not see is the fight itself (section 16).
- **Attention.** While nothing else attends the stream it needs one interrupt entry per reception: every
  0.38 ms today, every 2.70 ms with receptions of eight. In the second probe's launch the interrupt was
  entered 16,271 times for 15,843 blocks.

### 4.5 What does not get cheaper, and what gets dearer [estimate]

- **The processor's work per block.** Checking and copying a block is the same work. A lifted block is read
  from the game's buffer through the uncached address, about 129 single word reads where today's check
  reads its receive area through the cache: an estimated 6 to 14 µs more per block. Not measured.
- **Fewer, longer interrupt entries.** Today an entry usually brings one block. With runs an entry brings a
  reception's eight, an estimated 0.4 to 0.5 ms in one piece every 2.7 ms, and never more than fifteen
  (section 6.7). The processor time per second is about the same; its grain is coarser.
- **The first blocks of a read and its last.** A read that has to start the card begins with a block alone,
  and every read ends with one (section 6.9).
- **Restarts.** As today, one per lost byte, about 2 ms each on this card, inside the visit that finds it.

### 4.6 What this says about the introductions [inference; owner]

The owner sees the lag in the five seconds before a fight, with the game loading while it animates. Three
causes are possible, and the records do not choose between them:

| If the lag is | Runs would | The stage's rows would show |
|---|---|---|
| The game waiting for data: calls that wait for blocks, or blocks that come too slowly between calls | Help, by about a tenth of the reading time, and by blocks that keep arriving while nothing attends | `WAIT` lower for about the same `CALL`, and the judgement of the scene |
| The processor time the reader takes from the game's frame | Not help. The coarser grain could make it more or less visible | `IRQ` and `INT` as section 4.5 says, and the judgement of the scene unchanged or worse |
| The game's own work on what it loaded | Change nothing | Everything as the control |

The Standard reader with SCI4 lags there too, and into the match besides [owner, 21 Dec]. That reader
reads only inside the game's calls, so its lag is the first or the third kind. It does not settle which.

## 5. The design [design]

The sketch is [`evidence/run-reader-spec/sketch.patch`](evidence/run-reader-spec/sketch.patch). Function
names below are the sketch's, in `src/experimental/sci3/sci3.c` unless a file is named.

### 5.1 In one view

The buffer of one read while a run is under way, lowest address on the left:

```
 destination                                                                      destination + bytes
 |<---- delivered ---->|  |<------- ended receptions ------->|<- reception in flight ->|   room   |
                       ^  ^                                   ^
                    edge  first line at or above the edge     T d d ... d C  (the channel is storing)
                          T d..d C C F T d..d C C F T d..d C C
                          ^ the run's next unread byte
 T token (0xfe)   d 512 data bytes, bits as the wire brings them   C CRC byte   F the card's idle byte
```

- A run starts on the first cache line at or above the **edge**, the address behind the last byte delivered
  to the game. It takes the card's stream as it comes: token, data, two CRC bytes, the idle byte, the next
  token.
- A **reception** is one job of channel 1 for two to eight blocks. It starts as a block's does today, with
  its token found by programmed bytes, and it ends as a block's does today: the channel stores up to a
  block's first CRC byte, the second stays in the receiver, and the idle byte's overrun stops the card.
- At a reception's end the driver looks whether the card stopped behind a block. If so it starts the next
  reception at once, behind the last, and only then are blocks taken out.
- A block is **lifted** from an ended reception: its 512 bytes are read through the uncached address,
  turned, checked against the CRC16 and written into the receive area that does not hold the block taken
  before. From there it goes the way every block goes today: the scheduler copies its bytes to their
  place, which lies at or below where the block's own wire bytes were.
- Delivered bytes follow the run from below and never reach its unread part: a block's wire form is 515
  bytes or more, and at most 512 of them are delivered.

### 5.2 The run's words

No new memory. The stream state's fields that SCI3 leaves zero outside its sliced waits
(`sci3-spec.md` 8.5) carry the run, read through aliases as the sliced waits read them:

| Name | Field of `struct kui_sci_stream_state` | Holds |
|---|---|---|
| `RUN_AT` | `lost[0..1]`, one 32-bit word | The console address of the run's next unread byte |
| `RUN_HAVE` | `hold[0..1]`, 16 bits | The bytes stored from there: those of ended receptions, and the token of the one in flight |
| `RUN_BYTES` | `held[0..1]`, 16 bits | The length of the reception in flight |
| `RUN_ROOM` | `wire[0..1]`, 16 bits | The bytes above the reception in flight that the run may still use |
| `RUN_FLAGS` | `unrepaired` | `RUN` (1): a run exists. `CLEAN` (2): its last reception ended where planned and none followed, so the card is paused behind the run's last block |
| `RUNS` | `stats.repaired` | Receptions started for runs |
| `LIFTED`, `RUN_STRUCK` | `stats.ahead`: low 24 bits, top byte | Blocks lifted; the score of receptions that ended elsewhere than planned |
| `PAUSES`, `RUN_GAP` | `stats.deferred`: low 24 bits, top byte | Receptions that ended where planned; the card's gap code |

The three counters are the ones stage 1 shows as zero on its return page (`SD FIX AHEAD DEFER`). The gap
code and the score live in their top bytes so that the page shows them and they survive from read to read.
A `_Static_assert` holds the fields' sizes and alignment.

Constants: `RUN_BLOCKS` 8, `RUN_SLACK` 4, `RUN_TOKEN` 65,536 (the bound of a reception's token wait, the
same as a block's), `RUN_MISS` 8, `RUN_LIMIT` 24, `RUN_NEVER` 0xff.

### 5.3 The plan: `plan(room)`

The **gap code** is 1 plus the card's idle bytes between two blocks: 2 for this card. 0 means no reception
has shown the gap yet, and it is then taken as 2. `RUN_NEVER` means the card's gap is not planned with.

- A block and what follows it up to the next block's first data byte is `514 + code` bytes: 516.
- A reception of n blocks is `513 + (n - 1) * (514 + code)` bytes: it ends on the last block's first CRC
  byte, as a block's reception does.
- `plan` returns the length for the most blocks, up to `RUN_BLOCKS`, for which
  `length + RUN_SLACK <= room`, and 0 for fewer than two blocks or with `RUN_NEVER`. The four bytes of
  slack are the token in front, the byte the receiver delivers behind, and two bytes that the last word
  read of a lift may reach behind that (section 6.2).
- So n blocks need `516 n + 1` bytes of room with this card's gap, and a reception is never one block: a
  block alone is cheaper as today's reception.

### 5.4 Starting a run: `kui_sci_stream_run(lba, to, room)` and `chain`

`kui_sci_stream_run` is new in `sci_stream.h`. It answers `PENDING` unless the stream is paused in front of
block `lba`; the caller then fetches the block alone. Otherwise it sets `RUN_AT = to`, `RUN_HAVE = 0`,
`RUN_ROOM = min(room, 65,535)` and calls `chain`.

`chain` starts one reception behind the run's last byte, at `to = RUN_AT + RUN_HAVE`:

1. `plan(RUN_ROOM)`. No length, or channel 1 not idle: `PENDING`, and nothing has been touched.
2. Select the card and wait for the token by programmed bytes, as a block's fetch does.
3. Purge every cache line from the line that holds `to` through the byte behind the reception's last
   (`(to & 31) + length + 2` bytes from `to & ~31`), then start channel 1 for `length` bytes at `to + 1`
   (`launch`, which is `receive`'s own sequence of register writes with the address and the count as
   arguments).
4. Write the token byte at `to` through the uncached address: the channel did not see it, and the stream
   has it there. `RUN_HAVE += 1`, `RUN_BYTES = length`, `RUN_ROOM -= length + 2`, `RUN_FLAGS = RUN`,
   one more in `RUNS`. No block alone counts as arrived (`arrived = 0`).

A token that does not come, or a port that fails, leaves the stream as after a failed fetch (`LOST`), and
the next fetch starts the card again.

### 5.5 A reception's end: `finish` and `follow`

`finish` is today's end of a reception with two values taken from the run instead of the receive area:
where the channel began (`RUN_AT + RUN_HAVE`) and how much it was to store (`RUN_BYTES`). Everything else
is today's sequence: the wait for the overrun where the channel is done, the receiver stopped, the check
that the channel is still ours, its registers given back, the receiver drained and reset. Then, for a run:

- **All stored and one byte delivered behind them**: that byte, the last block's second CRC byte, is
  written behind the reception through the uncached address. Result `OK`.
- **Anything else**: result `OVERRUN`. It is counted as a lost byte only if the receiver reports one; a
  reception that the driver stopped itself (section 5.7) lost none.
- Either way what the channel stored joins the run (`RUN_HAVE`), and the run stands again.

`kui_sci_stream_poll` calls `follow` after an `OK` end. `follow` reads the run's unread bytes from the
first: idle bytes, then a token, then 515 bytes on, and so on.

- **The bytes are whole blocks to the last byte**: the card is paused behind a block. One off the score,
  one more in `PAUSES`, and `chain` starts the next reception. If `chain` answers `PENDING` (no room for
  two more blocks, or the channel is not idle) the run gets `CLEAN`.
- **Anything else** (a block cut short, or a byte that is neither idle nor a token): the reception ended
  elsewhere than planned. `RUN_MISS` onto the score, at `RUN_LIMIT` the gap code becomes `RUN_NEVER`, and
  nothing is started. The whole blocks the run holds are still lifted; behind them the run ends and the
  card is started again (section 6.4).

`follow` is not called after an `OVERRUN`: a lost byte says nothing about the card's gap.

### 5.6 Taking a block: `whole` and the lift in `kui_sci_stream_take`

While a run exists, `kui_sci_stream_take(lba)` takes from it and from nowhere else.

1. The run is at another block than `lba`: the run is dropped (section 5.7) and the take goes on as today.
2. `whole`: idle bytes in front of the next block are passed for good. Then, with what is left:
   - a token and at least 515 bytes: the block is whole. If idle bytes lay in front of it, they are the
     card's gap between two blocks of one reception, and the gap code becomes that count plus 1 if it is
     the smallest seen (a longer gap is a wait of the card's and is not planned with);
   - fewer than 515 bytes and a reception in flight: `PENDING`, the block is still to come;
   - otherwise (a stopped run without a whole block, or a byte that is neither idle nor a token, which is
     counted as a token error): the run is dropped, and the take goes on as today.
3. The lift. The area is the one that does not hold the kept block (the block taken before). The two CRC
   bytes go to the places a received block has them (`area[512]`, `rdr`). The 512 data bytes are read as
   129 words from the word that holds the first data byte, shifted to the block's alignment, turned and
   written to the area while the CRC16 runs over them: one loop, shared with a received block, which reads
   its own area with no shift. `RUN_AT += 515`, `RUN_HAVE -= 515`, the stream's position moves to
   `lba + 1`, one more in `LIFTED`. If that was the last byte of a `CLEAN` run, the run is over and the
   stream is `PAUSED`, exactly as behind a block received alone.
4. From here the block is a received block: the CRC16 is compared, a failure is counted and answered
   `CRC`, a good block becomes the kept block.

### 5.7 Dropping a run: `halt`

`halt` stops a reception in flight with `finish` (the card is then inside a block, the state `LOST`, and
the next fetch starts the card again with CMD12 and CMD18) and clears the run. It is called:

- by a take for another block than the run's, and by `whole` where the run cannot go on;
- by `kui_sci_stream_stop`, before its own work;
- through the new `kui_sci_stream_halt()`, which the scheduler calls for a read that has ended or failed
  and for a read the game aborted (section 5.9).

`kui_sci_stream_fetch` answers `BUSY` while a run exists: nothing is fetched past a run. The scheduler never
asks that (section 6.9); it is the driver's own border.

### 5.8 The card's gap and the score

- The gap is **learned from the stream itself**, at lifts, as the smallest count of idle bytes between two
  blocks of one reception.
- It is **checked at every reception's end**, by `follow`, before anything is built on it.
- A reception that ends elsewhere costs a card restart of about 2 ms and the block it cut, which is more
  than the seven turns a good reception of eight saves (7 x 48 µs). So each miss adds 8 to a score and
  each planned end takes 1 off. At 24 (three misses in a row, or more than one in nine for long) the
  card's gap is not planned with again in this session: every block comes alone, as in stage 1.
- A card whose gap is steady but not one byte costs one miss, at its first reception, and is then planned
  with correctly [host, section 10.2].

### 5.9 The scheduler: `src/loader/retail_async.c`

**The edge.** `e.edge` (new in `struct kui_retail_async`) is the console address behind the last byte
delivered to the game: the destination when a read starts, and `destination + offset + count` after each
delivered write.

**The room.** At each pass of the visit's loop, for the block `lba` the read needs next:

```
to = (e.edge + 31) & ~31                    the first cache line at or above the edge
room = 0
if e.cursor.run > 1:                        consecutive card blocks still needed from lba
    end = (e.destination + request_bytes) & ~31
    if to < end:
        room = min(e.cursor.run * 516 + 4, end - to)
```

The run may use whole cache lines only, all inside the part of this read's destination that is still to be
delivered, and no more of it than the blocks the read still needs here take with this card's gap.

**The visit** (`deliver_work`, which the GD calls and the reader's interrupt both run). Five changes:

1. **The cap.** A visit that has delivered its limit (the call's target, or eight in the interrupt) ends
   only where a reception is in flight or the read is over. Otherwise it goes on until it has started one.
   Reason: the reader's interrupt comes only from a reception's end. Today the next block's reception is
   started before each block is copied, so one is always in flight; a run's last blocks are lifted with
   nothing in flight.
2. **Take before waiting.** A visit that finds a reception in flight no longer waits for it first. It
   takes what ended receptions brought, and waits (in a call, never in the interrupt, and only up to the
   blocks the visit still owes) when a take finds nothing.
3. **Run or alone.** Where nothing is in flight and the block is not there:
   `kui_sci_stream_run(lba, to, room)` if `room` is not 0, and the block alone on `PENDING`.
4. **The early start of a block alone** (today's "the next block starts before this one is checked") stays,
   except where a run can start behind the block in hand: `!(room > 516 && kui_sci_stream_runs(room - 516))`.
   The run then starts in step 3, one pass later, when the block is delivered and the edge is known.
5. **Halts.** `kui_sci_stream_halt()` at each pass for a read that is no longer active or has failed, and in
   `kui_retail_async_after`'s branch for an aborted or reset request. Nothing more is written to a
   destination whose read is over.

Everything else of the scheduler is untouched: the target of 20 or 25 blocks, the eight blocks of an
interrupt entry, the retry and failure rules, the programmed-bytes exit, `report`.

### 5.10 The room step: the launch-only function leaves low memory

`kui_retail_resident_init` runs once, called from the reader's `_start` by the stage, on the stage's stack,
before the game starts. In today's reader its 724 bytes stay in low memory for the whole session.

With `KUI_NATIVE_STANDALONE_COLD_INIT` (recipe variable `KUI_COLD_INIT=1`):

- The function goes to a section `.cold_init`, which a linker script of its own
  (`src/loader/retail_resident_async_low_cold.ld`) places at `0x8cfdf800`: the 2 KiB under the stage's
  memory end (`KUI_RETAIL_STAGE_MEMORY_END`, `0x8cfe0000`). Nothing in low memory changes place otherwise.
- The recipe cuts that section out of the resident's blob and gives it to the stage as a second blob. The
  stage copies it to its address in `install_resident`, before it calls `_start`, after checking its length
  against the generated symbols and its span against its own end and its memory end. It stops with
  `READER LAUNCH CODE BOUNDS FAILED` otherwise.
- The stage's linker script asserts that the stage ends below `0x8cfdf800` when this code is present.
- `tools/native_standalone_symbols.py` asserts that the span begins at `0x8cfdf800`, ends by `0x8cfe0000`,
  holds `kui_retail_resident_init`, and that no other symbol of the reader lies outside its low
  reservation.
- After `_start` returns nothing refers to that memory, and it is the game's, as all of the stage's is.

This is the Windows CE readers' `.native_dma_cold_init` idea (launch-only code in memory that is given up
after the launch) with the stage's own memory as the place.

### 5.11 The rows

- With `KUI_SCI3_RUN`, the return page's third SD row is `RUN REC BLK END` in place of `SD FIX AHEAD DEFER`:
  receptions started for runs, blocks lifted, receptions that ended where planned. The top byte of `BLK`
  is the score and the top byte of `END` the gap code (`02` for this card, `FF` once given up).
- With `KUI_SCI3_RUN_ROWS`, on the run reader and on its control: `RDR IRQ CALL WAIT LVL INT`, the row the
  second probe showed: blocks delivered by the interrupt and by GD calls, calls that had blocks to make
  sure of, SCI levels put back, interrupt entries. These five counters exist in the reader today
  (`reader.stats`); only the row is new.
