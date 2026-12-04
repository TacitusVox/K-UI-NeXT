# Study: why the CD music's ring runs dry, and the change for Test 101

Written 4 December 2026. The owner: "Do the study then stop before building".
No build was made and nothing here is a console result of the change.
Built afterwards as [Test 101](cdda-background-test-101.md), delivered
4 December 2026 and run on the console the same day: no ring ran dry, as
proposed here; Toy Commander's re-reads fell by half, not to the model's 0.5
a second (Against the console, at the end).

How each statement is known: **[measured]** the owner's console reports;
**[code]** read in K-UI's source at `07c48686`, the source of Test 100's
module; **[game]** read in the owner's PAL program, which stays outside the
repository (addresses only); **[model]** the model in
`docs/evidence/cdda-dry-rings-study-2026-12-04/`; **[inf]** inferred.

## Answer

The short cut-outs are the output's ring running dry: 192 times in Test 100's
long run, each a little over a tenth of a second of silence.

- **The ring runs dry when the card's supply is restarted several times in a
  row.** The audio gives its card stream up and begins it again about 7.5
  times a second in Toy Commander. One restart costs two heartbeats without
  supply and is made good at once. About four in a row use up the ring's
  0.22 s of music. [measured, code, model]
- **A restart happens when one card block arrives with two bytes missing.**
  One missing byte is rebuilt from the block's check sum. Two cannot be, and
  the block is read again. [code]
- **A byte goes missing when the game reads the sound chip while the stream
  is receiving.** Toy Commander sends its sound commands in bursts, one
  behind the other, each with such a read. [game]
- **The stream's rule makes the second byte follow the first.** After a lost
  byte it receives on at once. The burst's next command then costs another
  byte a few dozen bytes later, in the same block. [code]
- **A restart exposes the stream to exactly that.** A stream that has just
  begun again receives without a break for about 16 ms to fill its buffer, so
  the next burst hits it too. That is why restarts come in rows. [code, model]

The rule was written for the movie reader, which mends such blocks from the
disc sector's parity and needs the speed. Audio has no parity to mend with,
but it has time to spare: in steady play its stream receives about a tenth of
the time.

**The change for Test 101:** after a lost byte the audio's stream waits
2.6 ms by its timer before it receives on. One rule, 8 bytes of code, the
movie reader untouched. In the model the re-reads fall from 7.5 a second to
about 0.5 and no ring runs dry (The proposal).

## What the console counted [measured]

Test 100, PAL Toy Commander, module `07c486869f56`
(`docs/evidence/cdda-background-test-100/console-2026-12-04/reports.txt`).

| | Long run | Repeat |
|---|---|---|
| Music | 1,187.8 s | 144.2 s |
| Rings run dry | 192, 9.70 a minute | 13, 5.41 a minute |
| Blocks read again | 9,215, 7.76 a second | 1,070, 7.42 a second |
| Why the stream ended at a block | lost bytes not mended 9,194; CRC16 failed 6; start token lost 15 | 1,069; 1; 0 |
| Blocks rebuilt | 28,020 of 399,846, 7.01% | 3,319 of 48,608, 6.83% |
| Overruns inside a run | 65,535 and more (the count's top) | 7,675, 53.2 a second |
| Runs not started again for want of room | 26,765, 22.5 a second | 3,241, 22.5 a second |
| Heartbeats whose visit left the card seeking | 9,398 of 72,602, 12.9% | 1,084 of 8,721, 12.4% |
| Card visits a heartbeat | 3.30 | 3.32 |
| Longest heartbeat's card work | 2.92 ms | 2.97 ms |
| A block by programmed transfers | 1.22 ms | 1.22 ms |
| Reads of the game's own during a play | 0 | 0 |

- So 7.2 overruns inside a run for each block read again (repeat).
- Heartbeats at 60 a second against the music taken give about 22 s of
  silence in the long run's 20 minutes, 1.8%: 0.11 s a dry ring. [inf]

Two other games under the same rule, from earlier rounds:

| | Mr. Driller (Tests 91, 92) | KOF Dream Match 1999 (Tests 91, 92) |
|---|---|---|
| Blocks read again | 0.17 to 0.20 a second | 9.9 a second, "as under every build" |
| Blocks rebuilt | 6.4% | 6.0% |
| Overruns inside a run | 0.6 to 1.4 a second | 73 a second |
| Runs not started again for room | 21.7 a second | 25.4 a second |
| Rings run dry | none | **none**; the least lead 49 and 58 ms |

KOF reads again more often than Toy Commander and never ran dry. Its 1,482
re-reads in 8,840 heartbeats are one every 5.97 heartbeats: a steady beat,
not rows. The count of re-reads alone does not empty the ring; rows of them
do.

## How the music is supplied [code]

1. **The ring.** The output keeps at most 9,871 frames (224 ms) ahead of the
   sound chip and takes at most 2,048 frames (16 card blocks) a heartbeat.
   Music needs 5.74 blocks a heartbeat. With less than 241 frames ahead the
   ring has run dry (`toy_cdda_output.c`: `MARGIN`, `FILL_FRAMES`,
   `++O.underruns; restart()`).
2. **A dry ring** is begun again as a new piece of the play, from where the
   drive stands: the card stream is given up and sought anew, and 4,410
   frames are primed before the key-on. Six heartbeats, a tenth of a second,
   when nothing disturbs it.
3. **The card stream** (`toy_wire_stream.c`) receives runs of at most 8,192
   bytes into a buffer of 32,768, and begins a run only with 8,192 bytes of
   room (`wire_arm`). Every run's end loses one byte, by design. In steady
   play the buffer is full, a run begins when three heartbeats have made room
   for it and lasts 5.2 ms: the stream receives about 11% of the time.
4. **A block** is 516 bytes on the wire. With one lost data byte it is
   rebuilt from its CRC16 and checked. With two, or a lost CRC byte, the
   audio does not take it (`toy_cdda_aux_card.inc`: `++m->rereads;
   toy_cdda_halt()`).
5. **A re-read:** the stream is given up and everything it had ready, up to
   63 blocks, is dropped. The next heartbeat's visit leaves the card seeking
   (no block). The one after reads the block by programmed transfers (one
   block) and begins a new stream. That stream then receives three runs on
   end, 15.7 ms, to fill the buffer.
6. **A lost byte inside a run.** The receiver holds one byte. A bus hold
   longer than about a byte's time (0.64 microseconds) while a run receives
   loses the next byte and stops the receiver until it is served. A read of
   the sound chip is such a hold
   (`docs/evidence/cdda-normal-use-study-2026-11-29/card.md`).

## What goes wrong

**The rule after a lost byte** (`wire_stopped`, [code]). If the run had
reached 128 bytes, the stream receives on at once. If not, it waits 82
microseconds, doubling to 1.31 ms at most, and a run of 128 bytes resets
that. "Only a long run shows the bus is quiet again."

**In steady play a burst costs one byte.** After the lost byte there is no
room for a new run, so the stream stands until the next heartbeat makes
some. One lost byte: rebuilt. [code, model]

**While the stream refills, a burst costs two.** The buffer is empty, so the
stream receives on at once. The interrupt that serves it returns into the
game's burst, whose next command reads the sound chip again some tens of
microseconds later. Two lost bytes within one block of 0.33 ms: read again.
[code, model]

**So one re-read begets the next.** Each restart puts the stream into 16 ms
of unbroken receiving, where any burst is fatal again. If the bad block lies
early in the refill, that round supplied next to nothing. Four such rounds
are twelve heartbeats, and the ring's lead is thirteen. [model: before every
dry ring stand at least 3 and on average 4.3 re-reads in the quarter second
before it; 37.5% of all re-reads follow the one before as closely as they
can]

**KOF is the same fault in step.** A burst that comes once a frame, late in
the refill, kills every refill once: one re-read every six heartbeats, with
enough good blocks ahead of the bad one each time. No ring runs dry, the lead
dips to 50 ms. The model gives this beat for a burst 12 ms behind every
heartbeat: 10.4 re-reads a second, none following another closely, no dry
ring. [model, inf]

**Who holds the bus.**
- [game] Every sound command of Toy Commander's goes through one routine
  (`0x8c083d34`, behind each `acDigi` call). It masks interrupts for its
  length and reads the next place in the driver's command queue, in the sound
  chip's memory, twice. One command: one lost byte.
- [game] Once a frame the game's commit (`0x8c04a268`,
  `cdda-toy-commander-port-study.md`) goes through its 64 ports and sends
  each one that changed its commands one behind the other: rate, volume, pan.
  A burst a frame, made of short trains.
- [game] Reading a port's position (`0x8c068418`) is two masked reads on end.
  AUDIO64's own interrupt routine (`0x8c0699fe`) reads the chip under one
  mask: one byte at most.
- [code] The stream's interrupt is at level one. The game's ordinary code
  lets it in between two commands; an interrupt routine of the game's does
  not.
- [inf] That the commit runs in the game's ordinary code is taken from where
  it is called (two long rows of calls, at `0x8c0191d4` and `0x8c0192c8`),
  not proved.
- [code] K-UI's own output reads the chip at the head of its heartbeat, under
  one mask: one byte when the stream is receiving, never two. Its writes
  come behind the card visits and cost nothing (Mr. Driller: 0.6 to 1.4
  overruns a second in all).
- [inf] Which command comes when was not measured on the console. That the
  bursts are short and dense follows from the counts (The model).

## The model [model]

`sim.py` models the stream, the audio's card visits, the output ring and the
rule after a lost byte from the source, with the measured times: 0.64
microseconds a byte, 1.22 ms a programmed block, 0.35 ms a visit of two
blocks, 60 heartbeats a second. The game is an assumed load: commands of 15
microseconds under mask, 30 apart, in trains at random times.

**With no game load it gives Mr. Driller**, with nothing fitted:

| | Model, quiet | Mr. Driller |
|---|---|---|
| Blocks read again a second | 0.18 | 0.17 to 0.20 |
| Blocks rebuilt | 6.30% | 6.4% |
| Runs not started again for room, a second | 21.7 | 21.7 |
| Rings run dry | none | none |

(The 0.18 a second is a run's end falling on a CRC byte.)

**With trains of two to four commands, fitted to the re-reads alone, it gives
Test 100:**

| | Model, 123 trains a second | Test 100, long / repeat |
|---|---|---|
| Blocks read again a second (fitted) | 7.3 | 7.76 / 7.42 |
| Overruns inside a run a second | 50 | 53.2 (repeat) |
| Overruns for each re-read | 6.9 | 7.2 (repeat) |
| Blocks rebuilt | 6.87% | 7.01% / 6.83% |
| Runs not started again for room, a second | 23.4 | 22.5 / 22.5 |
| Heartbeats without a block | 13.6% | 12.9% / 12.4% |
| Card visits a heartbeat | 3.13 | 3.30 / 3.32 |
| Rings run dry a minute | 10.5 | 9.70 / 5.41 |

**Which loads fit** (`fit.txt`: each shape at the rate that gives 7.5
re-reads a second):

| The game's commands | Overruns a second | Rebuilt | Overruns a re-read | Fits |
|---|---|---|---|---|
| Test 100 measured | 53 | 6.8 to 7.0% | 7.2 | |
| Trains of 2 | 49 | 6.8% | 6.4 | yes |
| Trains of 4 on average | 50 | 6.9% | 6.9 | yes |
| Trains of 8 on average | 59 | 6.8% | 7.9 | yes |
| Trains of 22 (1.5 ms) | 75 | 6.7% | 9.8 | nearly |
| Half single commands | 67 | 8.5% | 9.0 | no |
| Single commands only | 151 | 19.6% | 20.0 | no |
| 12 commands 0.3 ms apart | 238 | 17.8% | 31.9 | no |
| 42 commands 0.1 ms apart | 296 | 7.1% | 38.5 | no |

Single commands at any rate, and commands spread out over milliseconds, do
not give the console's counts. Short dense trains do.

**More game load, steeply more dry rings** (the present rule, `results.txt`
T2): 2.8 re-reads a second, 0.4 dry rings a minute; 4.8, 2.8; 7.5, 11; 10.4,
29. Test 99 measured 6.2 re-reads a second with 4.5 dry rings a minute, Test
100 7.4 to 7.8 with 5.4 to 9.7: the same steep rise, at a half to three
quarters of the model's numbers.

## Ruled out

- **Heartbeats missing or late:** 61.5 and 60.7 a second of music, 3.3 visits
  each, none skipped. [measured]
- **The time budget:** the longest heartbeat's card work is 2.92 and 2.97 ms
  of 3 ms; the average is 1.2 ms. [measured]
- **The clock:** no ring begun again for a count the clock did not bear out.
  [measured]
- **The game's own disc reads:** none during a play; no stream ended for one.
  [measured]
- **The card:** 7 CRC16 failures and 15 lost start tokens in 448,454 blocks.
  [measured]
- **K-UI's own reads of the sound chip:** one byte a heartbeat at most,
  rebuilt. [code]
- **The channel takes:** 0 in Test 100. [measured]

## The proposal: Test 101

One behaviour change against Test 100 (`07c486869f56`, the measured
baseline), in the CD music reader only.

**The rule.** The audio's card stream answers every lost byte inside a run
with one fixed wait of 2,048 ticks (2.62 ms) by its timer, then receives on.
No run resets the wait and it does not grow. A run that reaches its count is
received on at once, as before.

- **Only the audio's stream.** The movie window keeps its rule to the byte.
- **Only with a timer.** A stream that found no free timer keeps Test 100's
  rule: its waits end only when a call passes by, which may be a frame
  later. Toy Commander's stream has TMU1 (`TMR 1` in every window report of
  Tests 81 to 84). The audio's own streams do not report it.
- **Every title** that takes the CD music reader, not Toy Commander alone.

**Why this length** [model, `results.txt` T3, `fit.txt`]. At the fitted load
every wait from 0.33 to 10 ms gives the same: 0.45 re-reads a second, no dry
ring. Longer trains want a longer wait (22 commands: 0.84 re-reads a second
at 1.31 ms, 0.60 at 2.62). A much busier bus wants a shorter one (400 trains
a second: no dry ring at 2.62 ms, 0.09 a minute at 5.24). 2.62 ms is the
middle.

**Why not the others** [model]:

| Rule | Fitted load | A burst behind every heartbeat (T4) |
|---|---|---|
| Test 100's | 7.3 re-reads a second, 10.5 dry a minute | up to 574 dry a minute |
| Stand until the next heartbeat's visit | 0.37, none | **the supply collapses** (164 to 543 dry a minute for a burst within 1.5 ms) |
| **Wait 2.62 ms** | **0.45, none** | **none at any time behind the heartbeat** |

**The code.** `proposed-change.diff` in the evidence folder is the reference.
- `toy_cdda_take_over` (`toy_cdda_aux_card.inc`), after `kui_wire_start`
  succeeds: `if(w->mode) w->backoff = 2048u;`.
- `wire_stopped` (`toy_wire_stream.c`): a `backoff` above
  `KUI_WIRE_BACKOFF_MAX` is the fixed wait. With it, only `!cut` receives on
  at once; a cut goes to the existing wait (`KUI_WIRE_WAIT`, the timer, the
  count of waits). The ladder's doubling already leaves a value above its top
  alone. With `backoff` at or below the top the routine does what it does
  today.
- Give the number a name in `toy_wire_stream.h` and put the change behind a
  new switch in Test 100's recipe. With the switch off the auxiliary must be
  Test 100's bytes.

**Room** (`size-probe.txt`). The auxiliary has 23 bytes free. A new field for
the wait does not link (1 byte over). The form above costs 8 bytes and leaves
15: the worker is not touched but for the test's number.

**The report** is not changed (the worker has no room). It already answers
the test: re-reads, streams ended, overruns inside a run, runs not started
for room, blocks rebuilt, rings run dry.

**Before the console.**
1. `tests/test_toy_wire_stream.c`: on a stream with a timer and the fixed
   wait, a cut behind a long run and a cut behind a short one both wait 2,048
   ticks and count a wait; the timer's end receives on from the lost byte; a
   run's end receives on at once; a second cut waits 2,048 again, not 4,096.
   The window's stream gives its present results unchanged.
2. The card's test (`toy-cdda-card-host-test`): the audio's take-over sets
   the fixed wait with a timer and leaves the ladder without one. A burst of
   two holds 30 bytes apart on a refilling stream: Test 100's rule reads the
   block again, the new rule rebuilds it. Each must fail with the rule taken
   out (`toy-cdda-card-mutation-check`).
3. Test 100's checks again: `toy-wire-host-tests`,
   `toy-wire-integration-host-test`, `toy-cdda-card-quiet-check`,
   `toy-wire-linked-check` with the stack audit, `check_native_test_vga.py`,
   `make test-game-vga`, `check_gui_lines --installed-has 72ffad13`, the
   installed K-UI's admission of the module and of the control.
4. The package as Test 100's: module only for K-UI `8e1161da2808`, Test 100's
   module in CONTROL/.

**The console test** answers: with the wait, do the re-reads and the dry
rings go?
- PAL Toy Commander, the long run with the same missions and a short repeat,
  as Test 100.
- Optional, 2 to 3 minutes: KOF Dream Match 1999. Its 9.9 re-reads a second
  should fall the same way. It would confirm the cause in a second game.

| In the report | Test 100 | Test 101 expected [model] |
|---|---|---|
| Blocks read again a second | 7.4 to 7.8 | about 0.5; under 1.5 |
| Overruns inside a run a second | 53 | 13 to 17 |
| Runs not started again for room, a second | 22.5 | 27 to 28 |
| Blocks rebuilt | 6.8 to 7.0% | 8.6 to 8.9% |
| Heartbeats whose visit left the card seeking | 12.4 to 12.9% | about 1% |
| Rings run dry a minute | 5.4 to 9.7 | none, or one or two in the long run |

**Reading the result.**

| The report shows | It means | Then |
|---|---|---|
| Re-reads under 1.5 a second, dry rings gone or nearly | The rule works | Test 101 is the baseline |
| Re-reads and overruns as Test 100 | The rule did not act: the audio's stream had no timer | Report the timer; no new rule |
| Re-reads down, but still 3 a second and more, 6 to 11 overruns each | The game's bursts outlast the wait (4 ms and more) | Mending (below); 4,096 ticks gains a third at most [model] |
| Re-reads not down, or up, while the other counts moved | The rule acts, but the game's load is not the model's (commands spread over milliseconds would do it) | Back to Test 100's rule; mending |
| Re-reads down, dry rings not | Another stall stands beside this one | Read the seek and visit rows first |

## Later steps, not in Test 101

1. **Mend instead of reading again** (the owner's decision). A block with two
   lost data bytes can be solved from its CRC16: exact while nothing else in
   the block is wrong, but then nothing checks it. Or the two bytes are
   taken from the samples beside them: a click of one sample at worst. Either
   ends the restart for such blocks. The auxiliary has 15 bytes left, so
   something must come out first.
2. **A shorter way back from a re-read:** the card's seek in one heartbeat
   instead of two, or the blocks behind the bad one kept.
3. **A shorter silence after a dry ring:** it is begun again from the drive's
   place with a tenth of a second primed.
4. **Run ends kept off the CRC bytes:** the 0.18 re-reads a second left when
   nothing disturbs the bus.

## Limits

- No console measurement of the game's commands: when they come and how long
  a burst lasts is inferred from the program and from the counts.
- The model's game is random in time. A real level has its own rhythm; the
  model was also run with bursts at fixed and random times in the frame
  (`results.txt` T4, T5): the wait held in each.
- The model has one excluded load where the wait is worse than Test 100's
  rule: commands 0.3 ms apart for milliseconds on end (17 dry rings a minute
  against 11). Test 100's counts rule it out (it gives 18% rebuilt and 238
  overruns a second), and the report would show it (Reading the result).
- Whether the audio's stream has its timer is taken from the window's
  reports, not from its own.
- The size probe compiled the change; nothing ran it.
- How long one read of the sound chip holds the bus is not measured.
- The US copy is not routed to the CD music reader yet.

## Against the console (Test 101, 4 December 2026)

Added after the test; the study above stands as written
([result](cdda-background-test-101.md), Console result).

| | Said here [model] | Measured |
|---|---|---|
| Rings run dry, Toy Commander | none, or one or two in the long run | 0 in 18.6 minutes |
| Blocks read again a second, Toy Commander | about 0.5 | 3.56 and 3.69 |
| Overruns inside a run a second | 13 to 17 | 23.2 and 23.8 |
| Runs not started again for room, a second | 27 to 28 | 22.2 and 22.0 |
| Blocks rebuilt | 8.6 to 8.9% | 8.5% and 8.3% |
| Heartbeats whose visit left the card seeking | about 1% | 6.0% and 6.2% |
| KOF's re-reads "should fall the same way" | from 9.9 | 0.32 |

- **Held:** rows of restarts empty the ring, and a wait behind the lost byte
  ends the rows. KOF behaves as the quiet model does.
- **Did not hold:** that short trains at random times are all of Toy
  Commander's load. The fit was to one number, Test 100's re-reads, and it
  took all of them for one kind. About three a second are of another kind
  that the wait does not end, at a rate that does not follow the play.
- **Not known:** what that kind is. The report's counts do not tell a burst
  longer than the wait from a hold that follows the stream's start. A
  measurement would, not a new fit: where in a run the lost bytes fall.
  Nothing calls for it while no ring runs dry.
