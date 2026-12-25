<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: CD music on SCI2, the card or the schedule

Written 18 December 2026, about 02:50 CST, for the owner's question: "What
are your thoughts on what would have to happen to utilize SCI2 for DC
CDDA? ... I think it could help with the smoothness of games. Reduce the
read-ahead necessity". Written on Opus at max effort, ultracode off. Docs
and host analysis only: nothing was built for delivery, and no source,
recipe or reader changed. **Not run on a console.** The evidence
(scripts, commands and outputs) is in
[`evidence/cdda-sci2-study/`](evidence/cdda-sci2-study/README.md).

It is the step before any spec. AGENTS.md (15 December) keeps CD music
on the old SCI driver and SCI2 behind its own switch; it calls a move to
SCI2 a reader change with its own spec. It builds on
[cdda-dry-rings-study.md](cdda-dry-rings-study.md) (why rings run dry),
[cdda-reader-room-note.md](cdda-reader-room-note.md) (the lease),
[cdda-small-lease.md](cdda-small-lease.md),
[lease-starves-pool.md](lease-starves-pool.md) and the SCI2 records
([sci2-ripper.md](sci2-ripper.md), [sci2-adpcm.md](sci2-adpcm.md),
[sci2-music.md](sci2-music.md),
[sci2-verify-retry.md](sci2-verify-retry.md)).

Tags: [console] the owner's console reports (73 STREAM.TXT files, 391
slots), tallied on the host here; [count] a host count of this study's
builds; [code] the S5 reader's source (`713ffc33`) for the old path, or
SCI2's at `a0f7cd0e`; [record] an earlier document; [estimate]
arithmetic on stated inputs (`outputs/timing.txt`); [inference];
[design] a choice made here.

## In short

- **No-go for SCI2 in the CD music reader.** SCI2 is fast and clean in
  K-UI's menus because K-UI holds its own audio and video work off the
  bus while it reads [record]. A game cannot be made to wait like that.
- **The card is not the limit.** Under the current rule the card's own
  faults are 1 in 67,952 blocks [console]. The music needs 11% of the
  wire's time [estimate]. Its card work takes 0.97 ms of each heartbeat,
  against a 3 ms budget [console].
- **Lost bytes are.** While the stream receives beside the game, the game
  holds the bus (reads of the sound chip) and the SCI's one-byte receive
  register overruns. One lost byte in a block is mended; two force a
  re-read; re-reads in a row empty the ring [record]. Re-reads follow lost
  bytes: 0.13 re-reads for each, across 56 slots (r = 0.91) [console].
  28 of the 32 rings run dry under the current rule were Star Wars
  Demolition's [console].
- **SCI2 has the same wire and the same one-byte register.** Same SCI,
  same 12.5 MHz clock [code]. On the same bus at the same moments it
  would lose the same bytes [inference]. It treats one lost byte during a
  burst as fatal: the port is quarantined until the console is reset
  [code]. Under the current rule every slot lost at least one byte every
  two seconds; the median slot lost 3.3 a second [console].
- **It also clashes with the reader's set-up.** It needs the SCI's
  interrupt priority at 0; the reader runs the SCI's interrupt at level 1
  and re-arms it when the game's SDK clears it [code]. It refuses to
  start while DMA channel 2 or 3 is busy in ways it does not expect
  [code]. It waits by spinning: at least 1.9 ms of each heartbeat for the
  music's bytes, and up to 210 ms for a slow card [estimate, code].
- **It does not fit.** Its read path is 11,976 bytes of code and
  constants. The S5 reader has 5,636 bytes free in its code areas
  [count]. The old code it would sit beside must stay: the same stream
  feeds the loading window [record].
- **Read-ahead would not shrink.** The wire is the same. The window
  serves the game's reads while the music holds the card [record]; a
  driver does not change why it is needed. The owner's 13 December words
  on shrinking it stand.
- **One SCI2 idea carries over:** end each DMA run on the byte after a
  block, as SCI2's exact capture does. Today every run of the old stream
  ends by losing one byte, wherever it falls; about 6 blocks in 100 are
  mended for it [code, console]. Ending runs between blocks would remove
  that, a floor of 0.08 to 0.17 re-reads a second, and an unknown share
  of the re-reads in loud games [estimate]. It is a change inside the old
  driver, not SCI2: its own spec and console round, and the owner's
  decision (section 7).

## 1. Is the card or the schedule the limit?

### 1.1 What the reports say

All 73 reports decode. 294 slots carry music, 222 once each when a slot
saved twice counts once [console: `outputs/summary.txt`]. By the rule the
reader had after a lost byte:

| | A: no fixed wait (Tests 81 to 100) | B: fixed wait, spare timer only (Test 101 to 11 Dec) | C: fixed wait for every audio stream (11 Dec on; S5's rule) |
|---|---|---|---|
| Slots with music; titles | 58; 8 | 98; 36 | 66; 37 |
| Music | 182.9 min | 183.6 min | 72.6 min |
| Rings run dry | 747, 4.09 a minute | 81, 0.44 a minute | 32, 0.44 a minute |
| Slots with a dry ring | 25 of 58 | 10 of 98 | 6 of 66 |
| Blocks mended from their CRC16 | 7.01% | 7.47% | 7.21% |
| Blocks read again | 4.43 a second | 1.57 | 1.12 |
| Bytes lost inside a run | 37.40 a second (41 slots count them) | 11.21 | 8.87 |
| The same by slot: least, median | 0.45, 3.54 | 0.53, 2.56 | 0.53, 3.31 |
| The card's own faults (CRC16 failed, start token lost) | 1 in 31,880 blocks | 1 in 35,303 | 1 in 67,952 |
| A block by programmed transfers | 1.221 ms | 1.235 ms | 1.249 ms |
| Card work a heartbeat; the longest heartbeat | 1.081 ms; 2.999 ms | 0.965 ms; 3.002 ms | 0.974 ms; 3.022 ms |
| Wire time of the blocks handed on | 11.2% of the music | 11.3% | 11.3% |
| Streams ended by a read of the game's | 1.17 a minute | 0.71 | 0.62 |

Under rule C the dry rings are: Star Wars Demolition PAL 12 in 72 s and 7
in 47 s, US 9 in 94 s; Monaco GP 2 Online PAL (`T-45006D50`) 2; Sega
Extreme Sports 1; Monaco GP 2 PAL (`17701D`) 1. The other 60 slots ran no
ring dry [console].

### 1.2 What empties a ring

The dry-rings study traced it [record]:

1. The game reads the sound chip over G2. While it does, the bus is held.
2. The SCI's receive register holds one byte. Held longer than one byte
   time (0.64 µs), the next byte is lost and the SCI stops.
3. One lost byte in a block is mended from the block's CRC16. Two lost
   bytes, or one on a CRC byte, cannot be: the block is read again by
   programmed transfers (about 1.25 ms) and the stream begins again.
4. A stream that begins again receives without a break, so the game's
   next burst hits it too. Re-reads come in rows; about four in a row
   use up the ring's 0.22 s.

The reports agree. Re-reads a second against lost bytes a second, slot by
slot (30 s of music or more, weighted by music) [console]:

| Rule | Fit | Slots | r |
|---|---|---|---|
| A | 0.20 + 0.136 × lost bytes | 38 | 0.99 |
| B | −0.10 + 0.149 × lost bytes | 84 | 0.96 |
| C | 0.01 + 0.133 × lost bytes | 56 | 0.91 |

Slots losing under 3 bytes a second re-read 0.23 to 0.36 blocks a second
and mend 6.45 to 6.49% [console]. Games differ: under rule C, a lost byte
brings 0.02 re-reads in Godzilla Generations and 0.14 to 0.17 in Star
Wars Demolition [console: `outputs/timing.txt`].

### 1.3 The answer

- **Not the card.** It fails once in 68,000 blocks [console].
- **Not the wire's speed.** The music needs 344.5 blocks a second: 11.4%
  of the wire, 1.9 ms of each heartbeat [estimate]. The reports measure
  11.3% [console].
- **Not the heartbeat's budget.** The audio's card work averages 0.97 ms
  of 3 ms [console]. The longest heartbeat reaches the budget, which
  sets how fast a ring refills after re-reads; it does not empty one
  [inference].
- **What limits is when the stream receives.** It receives in the
  background while the game runs, so the game's bus holds cost bytes. And
  how a loss is mended: a second loss in one block costs a re-read. Both
  are the reader's schedule and recovery, not the driver [record,
  inference].

## 2. SCI2's transfer time and size against the old driver

### 2.1 Time

| | Old SCI path (S5) | SCI2 |
|---|---|---|
| Clock | BRR 0: 12.5 MHz, 0.64 µs a byte [code] | the same [code] |
| A block on the wire | 516 bytes: token, 512, CRC16, one idle byte; 0.330 ms [estimate; record: the card's gap is one idle byte] | the same |
| How bytes move | DMAC channel 1 from the receive register, in the background; runs of up to 8,192 bytes into a 32 KiB ring; the SCI's interrupt at level 1 serves each run's end [code] | DMAC channel 1 from the receive register; bursts of 2 to 128 blocks into two slots; the CPU polls until the burst ends [code] |
| Rate on the console | 0.87 to 1.12 MB/s (850 to 1,094 KiB/s) beside a running game, feeding a movie that needed 0.81 to 0.94, for 1.15 to 1.31% of the CPU in its handler (Test 67) [record] | reading back (Verify) 1,413 to 1,485 KiB/s, in the menu, with K-UI's own audio taking turns [record] |
| The wire's ceiling | 1,514 KiB/s of block data [estimate] | the same |
| One block alone (a re-read) | programmed transfers, 1.22 to 1.25 ms [console] | programmed transfers too (`sci2_read_pio`) [code]; its time is not recorded |
| A lost byte | logged; mended from the CRC16 if alone, else the block is read again [code] | the port is quarantined until a console reset [code] |
| The CPU while it receives | free, but for the interrupt | spinning, for the whole burst [code] |

- **SCI2 is not faster at the wire.** Its menu rates are 93 to 98% of the
  ceiling because it reads alone, in long bursts [record, estimate]. The
  music uses a ninth of the wire. A faster driver does not help a stream
  that is idle most of the time.
- **In the foreground it would cost the game time.** The music's bytes
  take at least 1.9 ms of each 16.7 ms heartbeat on the wire, against
  0.97 ms of card work today: about 5.5% more of the game's time, before
  any command, token or decode time [estimate].
- **A re-read would cost about the same.** In both it is a command, the
  card's access time and programmed transfers [code, inference].
- **Where a game's own data needs more than the wire carries**, as a
  movie's densest second did (1.57 MB/s against 1.56; Test 67, Test 75)
  [record], no driver helps.

### 2.2 Size

| | Bytes | |
|---|---|---|
| SCI2's read path, linked at -Os: `sh4.c` 5,746 and 728 of constants, `card.c` 2,146, `reader.c` 3,356 | **11,976** | [count] |
| The same at -O2 | 14,260 | [count] |
| Its state: reader 800, card 68, port 84, owner 4 | 956 | [count] |
| Its slots for 6-, 16- and 64-block bursts | 6,336; 16,640; 66,368 | [estimate] |
| S5's free code room: the auxiliary's front page 1,860, its code area 320, the worker 3,456 | **5,636** | [count] |
| The old path's card code in S5: `sci_stream.c` 3,774 and `sci_sd_bus.c` 1,094 (low resident); `toy_wire_stream.c` 6,456 and `toy_cdda_aux_card.inc` 2,080 (auxiliary) | 13,404 | [count] |

The rebuilt S5 reader equals the delivered one byte for byte [count:
`outputs/s5-rebuild.txt`]. Of the old code only the music's fill
(`toy_cdda_aux_card.inc`, 2,080) is the music's own. The stream and its
ring also feed the loading window, and the low resident serves the
game's reads [record: small-lease study; code]. So SCI2 would add about
10 KB to a reader with 5.6 KB free. The lease can be rearranged by a
reader file alone, as Tests 84 and 103 did [record]. But the room would
come from the arena: the window or the ring.

## 3. Conflicts beside a running game

| Resource | SCI2's rule [code] | The CD music reader today [code, record] | Beside a game |
|---|---|---|---|
| The bus | "No concurrent serial/SD or video DMA." In the menu, its reads and K-UI's own audio take turns by a semaphore [record] | Counts and mends lost bytes | The game's holds cannot be held off: 0.5 to 149 lost bytes a second by slot under rule C, median 3.3 [console] |
| A lost byte | An early stop of DMA is "DMA short": the port is quarantined; "Reset the console before any further use" | One mended, two read again | The first loss stops the music, and the card, until a reset |
| SCI and PA7 | One foreground owner, exclusive until close; registers checked at every start | Shared by hand-over between the low resident and the stream (module reset) | Two drivers would hand over between them; SCI2 refuses any register it did not expect |
| DMAC channel 1 | Exclusive; checked at finish | The stream's | The same channel |
| Other DMA channels | Refuses while channel 2 runs other than on external request, or channel 3 is on; DMAOR must not change | Leaves the game's DMAC alone | Whether games keep channel 2 or 3 busy at the heartbeat: not read |
| SCI interrupt priority (IPRB) | Set to 0 at open, checked 0 at every start | Set to level 1 through the game's table; re-armed when the SDK clears it (`syHwInit` clears IPRB) [record] | A direct clash: the stream's interrupt needs level 1 |
| Timers and waits | None; waits are loop counts. A token wait may run 327,680 bytes: 210 ms, 12.6 heartbeats [estimate] | A spare TMU, or TMU0 by polling. The stream takes the card's idle bytes by DMA; a seek's wait is cut into slices, and one that ends without its block is taken up at the next heartbeat | A slow card would freeze the game's heartbeat |
| Interrupt blocking | SR.BL around each start and finish | Heartbeats skipped while the game holds SR.BL | Short; not a main conflict [inference] |
| After a fault | "Keep the port and all buffers reserved until reset" | Read again, and carry on | A game cannot ask the player to reset |

## 4. Go or no-go

**No-go.** The reasons, most decisive first:

1. **A lost byte quarantines SCI2.** Beside a game, every reported game
   lost a byte at least every two seconds [console, code].
2. **It needs the bus alone.** In the menu K-UI arranges that. A game
   cannot be paused for it without giving up its time (2.1) [code,
   estimate].
3. **Its set-up contradicts the reader's:** SCI interrupt priority 0
   against 1; refusing busy DMA; waits that spin [code].
4. **It does not fit** in the room left [count].
5. **It would not shrink the read-ahead** (section 5).

What would have to happen to use it here, each step taken from the old
stream:

1. Resume after a lost byte: log the hole, mend from the CRC16, read a
   block again when two are lost.
2. Receive in the background: an interrupt through the game's table at
   level 1, re-armed when the SDK clears it.
3. Accept the game's DMA and interrupt state instead of refusing it.
4. Wait by timer; slice token waits across heartbeats.
5. Find about 10 KB of code room in the lease.
6. Pass the console again on every title heard with CD music (69 on
   the 18 December roadmap) [record], one change a round.

After those steps SCI2 would be the old stream under another name
[inference].

The outline's sketch, step by step:

| Step | What stops it |
|---|---|
| SCI2 behind a switch in the CD music reader | Not fit to run beside a game as written (section 3) |
| Ring and lease unchanged first | 12 KB of code against 5.6 KB free (2.2) |
| One console run on 2 or 3 games with dry rings | The port would be quarantined within seconds of music [estimate: the least loss under rule C is one byte every two seconds] |
| Then shrink the ring and read-ahead | No basis: same wire, same card times (section 5) |

## 5. Read-ahead

- **The loading window** (62 slots, 145,824 bytes) serves the game's
  whole requests from memory while the music holds the card. Without it
  every read takes the low reader's miss path [record: small-lease
  study], and a read of the game's ends the music's stream [code; the
  reports count them]. Its need comes from one card serving both,
  and from the card's command and seek times. Neither depends on the
  driver; the wire's speed is the same in both [inference, code].
- **The music's own lead** is the 224 ms ring in sound memory (not in
  the lease) and the 32 KiB wire ring (in the lease, shared with the
  window's stream). A smaller ring "is a console question" [record]. Fewer
  re-reads would make it a safer one (section 6).
- The owner, 13 December: "I don't like shrinking the read-ahead. It
  risks slower gameplay and lag in games we have perfected" [record].
  Nothing here changes that.

## 6. What carries over: runs that end between blocks

**What SCI2 does** [code: `reader.c`, `sh4.c`]. In a running CMD18 it
captures exactly `514 + (n − 1)(515 + gap)` bytes. The last CRC byte lands
in the receive register and is kept; the overrun falls on the first idle
byte after the block. Before the next burst it reads the idle bytes and
the token by programmed transfer, so each burst starts on a known token.
It learns the gap from eight checked blocks. When the spacing changes it
stops and falls back.

**What the old stream does** [code: `toy_wire_stream.c`]. A run is up to
8,192 bytes, wherever it falls. Behind it the receiver holds one byte
(kept) and loses the next: "Every run ends in one more lost position."
So about 6.3 blocks in 100 carry such a loss [estimate]. Quiet slots mend
6.45 to 6.49% of blocks [console].

**The change** [design, a sketch only]. In `wire_arm`, choose each audio
run's length so that its lost byte falls between blocks. Start runs on a
known token, as SCI2 does. Keep today's rule as the fallback: when the
spacing is not as learned, at the ring's end, and for a waiting
position. Audio streams only, as the fixed wait is (`TOY_CDDA_WAIT_ALL`);
the window's stream unchanged. Behind its own switch, off in every other
recipe.

**What it would remove:**

| | Today | After | |
|---|---|---|---|
| Blocks mended for a run's end | about 6 in 100 | none, where the fallback is not taken | [estimate] |
| Re-reads when a run's end falls on a CRC byte or the token | 0.13 a second by an even spread; 0.18 by the dry-rings model [record]; 0.08 to 0.17 left in quiet slots after their lost bytes' share, by rule [console] | none | [estimate] |
| Re-reads when a game's lost byte falls in a block a run's end already holed | not known | none | see below |

The last row is the one that would matter for Star Wars Demolition. If
lost bytes spread evenly over the time the stream receives, 3.1 to 6.3%
of them fall in such a block: a quarter to a half of the 0.133 re-reads
each brings. For Star Wars that is 1.1 to 2.8 of its 5.5 to 6.4 re-reads
a second [estimate]. But the spread is not even everywhere. Godzilla
Generations and Suzuki Alstare re-read less than its low end allows
[console]. The reports do not record where a lost byte falls against a
run's end. Only a console run can say.

**What it would not remove:** two of the game's lost bytes in one block,
when a burst outlasts the fixed wait [record: Test 101's result].

**Risks a spec must settle:**

- On the owner's card the gap between blocks was one idle byte (Test
  69's notes) [record]. So there is no slack: a block that comes one
  byte later than planned puts the loss on its last CRC byte, the worst
  place. Aiming the loss at the token, which the stream already recovers
  by position, may be safer [code, design].
- Test 69 saw run ends where the byte counted as lost arrived after all
  (17 in 28,062) [record].
- Whether the gap stays one byte after the long pauses between runs is
  not known [inference].

It is the dry-rings study's later step 4, "Run ends kept off the CRC
bytes", widened to the whole block [record, design]. Its code goes in the
auxiliary, which has 320 bytes in its code area and 1,860 on its front
page [count]; its size is not known until written.

**The console run, a proposal only.** Reader-only, with the installed
K-UI unchanged. One launch per game with music on, about two minutes of
music each (longer for Monaco):

- Star Wars Demolition PAL and US, and Monaco GP 2 Online PAL: the slots
  that still run dry.
- One control: Dave Mirra Freestyle BMX PAL, accepted, with steady
  music and a moderate loss (about 11 bytes a second, no dry ring). It
  checks that nothing new fails where nothing failed. Runs that start
  after a seek are already exercised by the three games' re-reads.
- Baseline: S5 (`713ffc33dbcf`). If S5's auxiliary card code equals that
  of the builds behind the 14 and 15 December reports (`005d600b1889`,
  `ccc4bb8af0f3`, `40a75f064390`, `75805fbde542`; not checked here),
  those reports serve and the run is 4 launches. Otherwise 8.
- It answers: do re-reads per lost byte and dry rings fall, and by how
  much? The sign that the change works is the mended share falling by
  about 6 points.
- Cost: one spec (high), one build (high), the owner's 4 to 8 launches
  (about 20 to 45 minutes), one recording (medium) [estimate].

## 7. Decisions for the owner

1. **The no-go.** CD music stays on the old SCI driver, as AGENTS.md
   already says. Nothing to do.
2. **The run-end change of section 6:** after the CD music title work,
   now, or never. The owner said SCI2 work could come after CD music is
   finished; this change is in the same place.
3. **If wanted, measure first or change first.** A round that only
   counts which re-reads had a run's end in their block would give the
   share before any design. It costs a console round too. The change's
   own round answers the same question with the fix in hand.

## 8. Not established

- No console run of anything here.
- How many re-reads the run-end change would remove in the games that
  still run dry: the reports do not record where a loss falls against a
  run's end.
- Whether the card's one-byte gap holds after the stream's pauses, and
  on other cards.
- How long the card takes to send a first token after CMD18; the
  reports give the programmed block's 1.22 to 1.25 ms whole.
- Whether games keep DMA channel 2 or 3 busy, or change DMAOR, at the
  heartbeat; SCI2 would refuse to start even where no byte is lost.
- Whether receiving only inside the heartbeat, with the game's own code
  paused, would avoid most lost bytes. Not measured, and it is a change of
  schedule usable with the old driver too. It would cost at least 1 ms
  more of each heartbeat [estimate]. Not proposed.
- SCI2's cost in the foreground beside a game: estimated from the wire
  time alone.
- SCI2's sizes without LTO, behind a harness that is never run.
- `resident-legacy`'s code was not attributed.

## 9. Model and effort, per step

| Step | Effort | Ultracode | Why |
|---|---|---|---|
| The run-end change: spec | high | off | extends the accepted wire stream with framing SCI2 has run on the console |
| Its build, from the spec | high | off | a build from a written spec |
| A counting round instead, if wanted first: spec and build | high | off | counters in accepted machinery |
| Console results, recording | medium | off | recording |
| SCI2 in the CD music reader (not proposed) | max, with the owner's go-ahead, if ever | off | no accepted precedent: SCI2 beside a running game |

No step here is judged to need the strongest model.

## The owner's decisions, 18 December 2026

- **The block-boundary change** (ending each audio DMA run between blocks,
  inside the old driver, behind its own switch) waits until the CD music
  title work is finished. Then a spec at high effort.
- **An SCI2 review** also waits until after the CD music titles. The
  owner: "SCI2 is ours, so if we fully implement it then we can remove
  legacy code that SWAT wrote." Its aim is an SCI2 that can replace the
  older SCI driver code: recovery after a lost byte instead of locking
  the port, timer waits instead of spinning, sharing DMA and interrupts
  with a running game, and smaller code. First uses to weigh: the
  Windows CE readers and K-UI's launch preparation. A read-only review at
  Opus high effort comes first; any change to a game reader is a reader
  change with its own spec, switch and console runs (AGENTS.md, 15
  December).
