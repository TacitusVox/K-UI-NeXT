<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: a call never waits on a run, and the intro recorder

Status: draft for review (21 December 2026, CST). Design only: nothing here is built. Written on Fable
at max effort with the owner's go-ahead (21 December, 18:10 CST). The build is for Opus at high effort.
Branch `claude/project-thread-qsv5bl`, on `e2adb85`.

Tags as in the run spec: [console] measured on the owner's Dreamcast, [code] read in this tree, [count]
counted from records, [estimate] arithmetic or the desk model on stated inputs, [design] what this spec
decides, [inference] reasoned but not measured, [host] checked on the host.

## In short

- **The fix [design].** One rule in the shared scheduler (`src/loader/retail_async.c`): while a run is
  bringing blocks, a game's GD call never waits for it. The call sorts the blocks the run has already
  stored (up to 64) and returns. Today such a call waits with interrupts masked until 20 blocks have
  arrived, about 7 ms; with the rule it costs about 55 µs (42 to 83 assumed) for each block that is
  already there. The run itself needs no processor, so the data keeps coming while nobody waits.
- **Why the wide build froze the intro, most likely [inference].** DOA2 calls the reader twice each
  frame while a read is out, and once more right after it asks for a read. Each of those calls waits for
  its 20 blocks unless the reader's interrupt brought them in between. That interrupt is the lowest in
  the machine. Once the game's frame handler runs late, it runs back to back, the reader's interrupt is
  never let in, and every call waits its full 20 blocks: 13.9 ms for the pair, 21.9 ms when a new read
  starts. The handler stays late, the main thread gets no time, and the picture stands still until the
  reads stop. The reads themselves go at full wire speed, which is why the wide build read faster and
  looked worse. Today's reader sits just short of that state; the wide rule's longer tail call pushes it
  over. A desk model built from the measured block times and the code's rules reproduces both return
  pages and sub-second freezes on the wide build only (section 3.3). It is a model, not a measurement.
  One count against it: by the same arithmetic October's 25-block build on the old reader was shut out
  whenever it read, and the owner found that build the most fluid (section 3.4).
- **What to measure to prove it [design].** An intro recorder on the return page: one word for each
  168 ms (ten frames) of the last 10 to 12.6 seconds before the return, holding the time inside GD
  calls, the blocks the calls and the interrupt delivered, the long calls entered with interrupts open
  and the reads started. One launch on today's reader and one on the wide build, same opponent, return
  pressed at "GET READY". If the explanation is right, the wide build's frozen stretches show calls
  taking nearly all the time and the interrupt delivering nothing, and the baseline's same stretch
  does not (section 4).
- **What the fix should give [estimate].** In the model no frame is lost while reading. A call that
  meets a run costs at most 3.3 to 5.5 ms, against 7.0 ms, and the time inside calls falls from about
  60% of the reading time to about 11% where the game calls once a frame. Reads take between 6% less
  and 4% more time where the reader's interrupt is let in, and up to 18% more where the game keeps it
  out. Single blocks keep today's floor, so a stretch that falls back to single blocks can still show a
  call near the baseline's 7.97 ms.
- **The gate [owner, 21 December].** No call over 8 ms, and an intro clip against the same opponent with
  no hold longer than the baseline's. This spec adds validity checks, and reports read time beside the
  gate: reads more than 10% slower go to the owner as a trade, not as a pass (section 9.3).
- **Every Background game.** The rule is shared code with no title switch. It acts wherever the run
  reader is built in, which today is one family: the stand-alone New reader on SCI3. The other
  Background families get it the day they get runs. Section 10 gives the order.
- **The console session [design].** One game, three launches: today's reader with the recorder
  (control, and the gate's reference clip), the call rule (the change), and the wide build with the
  recorder (second control; it is the launch that explains the freeze). The third is the owner's call.
- **The build.** Two independent parts for one Opus session at high effort: the call rule (a few
  small source changes; the run reader has 52 bytes to spare) and the recorder (test-only). Section 11.

## 1. Base and scope

- **Base.** `e2adb85` ("Frame-cost row: the owner adopts the frame gate for later reader changes"). The
  reader is SCI3 stage 1's stand-alone New reader with runs, as built for the read timer pair:
  `Makefile.native-standalone-bgtime-test` with `KUI_BG_RUN=1`. Its control is the same recipe with
  `KUI_BG_RUN=0`.
- **In scope.** The scheduler's rule for a GD call that meets a live run; what ends a run that has
  stopped moving; one more word on the timer's row and, if it fits, one on the run row; a test-only
  recorder for the baseline and the wide build; the console test.
- **Out of scope, unchanged.** Every delivered recipe (SCI3 stays off in all of them). The single-block
  stream and its 20-block floor, which still serve small reads, tails, the rate rule's back-off and
  reads a run cannot take. How a run is armed, sorted and ended. The VMU readers, Plain Background, the
  CE readers. No title-specific switch anywhere.

## 2. What the console has measured [console; count]

| Measure | Value | Source |
|---|---|---|
| One frame | 16.68 ms | 59.94 Hz |
| One block on the wire (516 bytes at 0.64 µs) | 330.2 µs | run spec |
| One block of today's stream, start to start | 347.4 µs | bgphase |
| The floor: 20 blocks | 6.95 ms | arithmetic |
| Longest GD call, baseline / wide | 7.97 ms / 10.23 ms | bgframe |
| Calls over 8 ms, baseline / wide | 0 / 412 | bgframe |
| Calls over 4 ms a read, baseline / wide | 4.54 / 5.49 | bgframe (3,424 / 754; 4,231 / 771) |
| Time inside GD calls, share of the time reads are waited for: baseline / wide / run reader as built | 61% / 81% / 68% | bgframe, bgtime |
| Blocks delivered by the interrupt, baseline | 33% (34,704 of 105,551) | bgphase |
| GD calls while a read is out, a read: baseline / wide | 8.0 / 7.4 | bgends, bgwide |
| Reads whose last block the interrupt took: baseline / wide | 57% / 5.5% | bgends, bgwide |
| Blocks a read, on average | 137 (30 sectors) | bgframe |
| Wait per sector: baseline (four pages) | 1,373 to 1,400 ticks | bgtime, bgframe, bgphase, bgends |
| Wait per sector: wide / run reader as built | −7.8% / −2.6% | bgframe, bgtime |
| Time inside calls per sector: baseline / run reader as built / wide | 841 / 907 / 1,032 ticks | bgframe, bgtime |
| Run reader as built: blocks by runs, blocks a run, short runs | 76%, 45, 16% | bgtime |
| Intro, frames held: baseline (Bass) / wide (Leon) | 10% / 48% | bgframe clips |
| Intro, longest hold: baseline / wide | 117 ms / 717 ms | bgframe clips |
| One interrupt of today's stream; its latency | 126 µs; 20.8 µs | bgphase |
| A stream restart (`CMD12`, `CMD18`, first token) | 744 µs | bgphase |
| October, old driver (378 µs a block): blocks the interrupt delivered at a floor of 10 / 20 / 25 / 30 blocks a call | 28% / 7.5 to 12% / 13 of 68,044 / 20 of 91,726 | games-background-reader.md, sixth to ninth runs |
| October, how the same floors looked | 10: lagged more than 20 (the record). 20: "A lot less lag", "very doable" (the owner). 30: "I think X was superior to Y this time" (the owner; X was 20), and the record's reading: "the game's frames stall more". 25: "I think the Y build was the most fluid" (the owner); it became the preferred DOA2 setting on the old reader | the same |
| October, at most one block a call | 30 s of intro lag against 6 to 7 s: "the intro lag is the game waiting for data" | the same, fifth run |

A tick is 1.28 µs. "Baseline" is SCI3 stage 1 with the read timer, the control of every bg* run.

## 3. Why the intro stalls [inference]

### 3.1 What the code does [code]

- An EXEC or a CHECK ("a topping call") waits until `e.target` (20) blocks have been delivered since the
  previous topping call: `wait = e.target - e.since` (`kui_retail_async_call`). `e.since` counts every
  delivered block, the interrupt's too, and is set to 0 at the end of every topping call
  (`kui_retail_async_after`). So a topping call that follows another at once always waits for a full 20
  blocks, and one that comes after the interrupt has delivered 20 or more does not wait at all.
- The reader works with the game's interrupts masked for the whole call.
- The reader's interrupt is the SDK's SCI event at level 1, the lowest. It runs only when the game is at
  interrupt mask 0, that is, when no handler of the game is running.
- Only a GD call reports a read done (`report()`); the interrupt never does.
- The scheduler's own note says Katana follows each REQUEST with an EXEC at once, with interrupts
  masked (`retail_async.c`, in `kui_retail_async_after`: "Katana submits REQUEST and its first EXEC with
  IMASK15"). That note was written for Toy Commander. That DOA2 does the same is inferred, not
  measured. Two page facts fit it and neither proves it: the longest baseline call is 7.97 ms, which is
  20 blocks (6.95 ms) and about 1 ms more, the size of a stream's start (a restart measures 744 µs);
  and a 137-block read sees 8.0 calls, which is REQUEST, EXEC, then EXEC and CHECK in each of its
  three frames. (A game that called without pause would also make about 8 calls a read, 20 blocks
  each.) The third support is the desk model, which reproduces both pages with that EXEC and a game
  that calls once a frame (3.3). A mix of the two ways of calling could give similar page totals
  without it, so the pages do not settle it.

### 3.2 The latch [inference]

| One pass of the game's frame handler | Masked time |
|---|---|
| Healthy: the interrupt delivered 20 blocks or more since the last pass. EXEC waits for nothing, CHECK for 20 blocks | 6.95 ms |
| The interrupt was not let in since the last pass. EXEC and CHECK each wait for 20 blocks | 13.9 ms |
| The same, and the read ends in this pass, so the next REQUEST and its EXEC follow | up to 21.9 ms |
| Wide rule, at a read's end: the tail call takes up to 30 blocks, then the next REQUEST and its EXEC | up to 10.2 + 8.0 ms, beside the pass's other call |

A pass that takes longer than what is left of the frame finds the next vertical blank already waiting,
so the handler runs again at once. Between two such passes the main thread and the reader's interrupt
get nothing. Then no block arrives between calls, `e.since` stays 0, and every call waits for its full
floor. The state holds itself up for as long as reads follow one another: 13.9 ms of waits plus the
handler's own work is a whole frame once that work reaches 2.8 ms, and every read boundary adds up to
8 ms more.

In that state all blocks come through calls and the wire never idles, so reads are fast. That fits the
wide page: reads 7.8% faster, 81% of the waiting spent inside calls, 5.5 long calls a read, and almost
no read finished by the interrupt.

Today's reader is close to the same state. Two floors a frame are 13.9 ms (15.1 ms on the old driver).
The wide rule lengthens the pass at every read's end, where the next read's first call already follows.

October's counters on the old driver fit this arithmetic [console]. As two floors went from 7.6 ms
(a floor of 10) to 15.1 ms (20), 18.9 ms (25) and 22.7 ms (30), the interrupt's share of the blocks
fell from 28% to 7.5 to 12%, then to 13 blocks of 68,044 and 20 of 91,726: once two floors are longer
than a frame, the interrupt is shut out for good. What October does not show is that the picture gets
worse in step with that (3.4).

### 3.3 The desk model [estimate]

`docs/evidence/background-call-spec/bg_call_model.py` plays one processor (main thread, frame handler,
reader's interrupt, GD calls) against the wire, using the block times of section 2 and the rules of
3.1. Nothing was fitted. Three things about the game are not measured and were varied: the handler's
own work (1 to 3 ms), the work a frame needs (6 ms), and whether the handler or the main thread asks for
the next read. Sixty reads of 40 to 234 blocks follow one another. Full output:
`bg_call_model.txt` beside it.

| | Baseline, console | Baseline, model | Wide, console | Wide, model |
|---|---|---|---|---|
| Time inside calls | 61% | 56 to 63% | 81% | 71 to 89% |
| Calls over 4 ms a read | 4.54 | 3.6 to 4.3 | 5.49 | 4.5 to 6.0 |
| Calls over 8 ms a read | 0 | 0 | 0.53 | 0.22 to 0.33 |
| Longest call | 7.97 ms | 7.03 ms | 10.23 ms | 10.42 ms |
| Blocks by the interrupt | 33% | 27 to 38% | not measured | 3 to 24% |
| GD calls a read | 8.0 | 7.8 to 8.2 | 7.4 | 7.4 to 7.5 |
| Read time against the baseline | | | −7.8% | −4% |
| Longest stretch without a new frame | 117 ms (intro clip) | 151 to 504 ms | 717 ms (intro clip) | 230 to 2,750 ms |

(Model ranges: handler's own work 1 and 2 ms, next read asked for by the handler or by the main thread.
The model's baseline longest call lacks the card's first-token wait.)

Without the EXEC that follows each REQUEST the model's baseline spends 33% of the time in calls, not
61%, and neither reader latches. With it, both pages come out, and while reads follow one another the
wide rule loses 72 to 97% of the frames, where the baseline loses 55 to 68%. Where the handler itself
asks for the next read, the wide rule draws 10 frames of 168.

### 3.4 What this does not settle

- Whether the game's EXEC and CHECK come from its frame handler. The reader's record says "DOA2 calls
  EXEC from its vertical-blank interrupt" (games-background-reader.md); its evidence is October's
  `EXEC INT` (80 to 99%), which counts EXECs entered with a nonzero interrupt mask, and Katana may mask
  around its own calls. The latch needs the calls to come from a handler. If the main thread makes
  them, masked calls still take the frame's time, but the state does not hold itself up.
- The model's frame figures are for sixty reads in a row. The real intro's reads, their sizes and
  their spacing are not recorded, so the model's freeze lengths are not predictions of the clip's.
- **October's 25-block build counts against the latch as the whole story.** By the arithmetic of 3.2
  that build was shut out whenever DOA2 read (13 blocks of 68,044 by the interrupt), and the owner
  called it "the most fluid". The 30-block build, shut out as much, was judged worse than 20. The
  10-block build, where the interrupt brought 28%, lagged more than 20. So on the old reader the
  picture did not simply get worse as the interrupt was shut out. (One confound: in the ninth run the
  20-block build restarted the card 268 times and the 25-block build 4 times.) Read with the fifth
  run, October says that how soon the data is in matters to DOA2's intro as well as how long its frames
  are held. The call rule is meant to serve both: a run brings data at wire speed whether or not a
  call waits for it.
- Two other explanations stay open until measured:
  - **The game waits for data.** October's one-block-a-call build gave 30 s of intro lag ("the intro
    lag is the game waiting for data"). The wide build read faster over the session (−7.8%), which
    speaks against it, but the session's figure says nothing about the intro alone. If the wide rule
    delivered the intro's data later, the frozen stretches would show few blocks moving.
  - **The opponent.** The two 60 fps clips are Leon (wide) and Bass (baseline): different animations.
    A weaker reading supports the reader as the cause: two earlier hand-held videos at 24 frames a
    second, read in this thread after correcting for the camera's shake and scored in no record. The
    first wide run (`20261221_161706110.mp4`) holds its first intro for 0.2 to 0.5 s at a time; the
    control of the run reader's round (`20261221_114935129.mp4`) shows no such hold in the two intros
    that could be read. That makes the opponent less likely. It does not exclude it, which is why the
    gate's clip is against the same opponent.

### 3.5 What each explanation predicts [design]

On the recorder of section 4, in the bins that the clip shows frozen:

| Explanation | Time in calls (`CC`) | Blocks by calls (`BB`) | Blocks by interrupt (`II`) | Long calls entered open (`M`) | Same stretch on the baseline, same opponent |
|---|---|---|---|---|---|
| The latch | `D0` or more (81% of the bin and up) | `C0` or more (wire speed is `F1`) | `10` or less | 0 | clip smooth; `II` `30` or more, or `CC` under `B0` |
| The game waits for data | low or middling | `BB` + `II` well under `F1` | any | any | clip smooth; more blocks a bin |
| The game blocks in a read of its own (open code calling without pause) | `D0` or more | `C0` or more | `10` or less | high, unless the library masks its own calls | **clip frozen there too**, about as long |
| The opponent's intro | any | any | any | any | **clip frozen there too** |
| Not the reader (the game is busy elsewhere) | near 0 | near 0 | near 0 | 0 | not decided by the ring |

The latch and a blocking read can look alike on the ring. The baseline clip against the same opponent
tells them apart: a read the game blocks on freezes the baseline for about as long. The mask the long
calls were entered with (`M`, and the levels in `LV`, section 4.1) helps where it can: calls from open
code come with the mask at 0 unless the library masks them itself.

Whatever the cause, a bin with `CC` at `D0` or more leaves the game less than a fifth of the processor
(about 3 ms a frame) for everything else, its own handlers included. A hold in the clip over such bins
is the reader's doing; a hold over bins with low `CC` is not the reader's calls. A bin is ten frames,
so a hold has to last about a third of a second to cover one whole bin; the wide clip of 21 December
had two such holds (717 and 484 ms). Shorter holds are read from the bins around them, with less
weight.

## 4. The intro recorder [design]

A test-only module on the two single-block builds. The run reader has 52 bytes to spare and cannot
carry it (section 5.5).

### 4.1 What it records

Time is cut into bins of 131,072 ticks of TMU0 (167.77 ms, ten frames), by the timer the read timer
already reads (bin number: the inverted count shifted right by 17). A ring of `BINS` words holds the
newest bins, one word each. At the end of every GD call, in the timer's own after-wrapper:

1. If the bin has changed, the ring steps on once for every bin that has passed and clears each word
   it steps to (a bin without a call stays 0; more than `BINS` passed bins clear the ring). The bin's
   sums start again.
2. The call is added to the current bin's word, in place. A call belongs to the bin it ends in, whole:
   a call that crosses a bin's edge can put up to its own length (10 ms, `0F` in `CC`) in the later
   bin.

The word, most significant digit first:

| Hex digits | Name | Meaning | Full value |
|---|---|---|---|
| 1–2 | `CC` | ticks inside GD calls ÷ 512 (0.655 ms each) | `FF` = the whole bin |
| 3–4 | `BB` | blocks delivered inside GD calls ÷ 2 | the wire brings 483 a bin: `F1` |
| 5–6 | `II` | blocks delivered by the reader's interrupt ÷ 2, counted at the next call's end | `F1` |
| 7 | `M` | calls longer than 4 ms (3,125 ticks) entered with interrupts open (caller's SR & `0x100000f0` is 0) | `F` = 15 or more |
| 8 | `R` | reads accepted (a PIOREAD or DMAREAD pending at the call's end with a new token) | `F` = 15 or more |

Every field stops at its full value. Blocks are the scheduler's own counts (`engine.stats.call_blocks`,
`irq_blocks`), taken as differences. Two examples:

- `FDEB0003`: 166 ms inside calls, 470 blocks by calls, none by the interrupt, no long call entered
  open, three reads started. This is what the latch would look like.
- `94876A03`: 97 ms inside calls, 270 blocks by calls, 212 by the interrupt, three reads started. This
  is the healthy pass of 3.2 with reads all through the bin.

The number of long calls is not stored. On these readers a call is long because it waits for blocks, so
their number is close to the blocks by calls ÷ 20.

One more word is kept for the whole session, `LV`: bit *n* (0 to 15) is set when a GD call longer than
4 ms was entered with the caller's interrupt mask at level *n*, and bit 16 when one was entered with
`SR.BL` set. It says at which levels DOA2 makes its long calls. Level 0 is open code. A level from 1
to 14 is most likely a handler running at its interrupt's level [inference]. Level 15 can be a handler
or the library masking its own call, and does not tell them apart.

The bins assume that TMU0 runs down freely over all 32 bits at 781,250 ticks a second, as DOA2's has
on every timer page (`TCR` 2, and waits that add up to the session's length).

### 4.2 Where it lives [count; design]

- New file `src/experimental/bgtime/bg_intro.c`, switch `KUI_BG_INTRO`, linked only by a new recipe
  `Makefile.native-standalone-bgintro-test`: the read timer's control (`KUI_BG_RUN=0`) plus the module,
  with `KUI_BG_TAIL_WIDE` 0 or 1 as in `Makefile.native-standalone-bgframe-test`. The timer calls it from
  its after-wrapper, as it calls `kui_bg_bound_after`. Its state is ordinary BSS. The ring's page is
  drawn from `retail_resident.c`, where the display's state is.
- Room [count]: the timer's control ends at `0x8c007b20`, 896 bytes under the limit `0x8c007ea0`. The
  wide rule takes 32 of them (the frame-row pair ended at `0x8c007e80` and `0x8c007ea0`). So the
  recorder has 864 bytes on the wide module, and that module decides.
- A sketch of the module is in `docs/evidence/background-call-spec/bg_intro_sketch.c`. Compiled with
  the host's `sh4-linux-gnu-gcc -Os` (not the project's compiler, not linked, never run), it is 461
  bytes of code and 40 + 4 × `BINS` of state, or 429 of code without `LV` [count on the sketch]. The
  calls into it, the row and its legend are about 70 bytes more [estimate]. On that count `BINS` = 70
  fits with `LV`.
- This is the second form of the recorder. The first had a finer word (84 ms bins, the long calls
  split by mask, the number of calls) and 90 to 125 bins. Its sketch came to 697 bytes of code and was
  some 300 bytes over at its shortest ring. The form above is what the room allows, and its longer
  bins cover a whole intro of seven seconds, which 84 ms bins could not in that room.
- `BINS`: the largest multiple of 5 from 60 to 75 with which **both** modules fit and pass the stack
  check, the same number in both: 10.1 to 12.6 seconds. 75 fills one page. If 60 does not fit, `LV`
  is left out of both modules (the row becomes `IN AT MARK NOW`) and `BINS` is chosen again from 75
  down. **Stop rule:** if 60 does not fit without `LV`, stop and report the overflow; do not thin the
  word further.
- The recorder never writes a timer, never touches the card, and changes nothing the reader does. With
  the switch off the tree builds every existing module byte for byte.

### 4.3 The pages

The return page stays up 15 seconds as today, with one more row. Then one more page follows for 15
seconds before the console restarts.

- Page 1: today's page of the timer control, and one row, `IN AT MARK NOW LV`: the ring position of the
  newest bin, TMU0 at the last GD call's end (the timer's own `MARK`), TMU0 as the row is drawn, and
  the levels word of 4.1.
- Page 2: the ring and nothing else, five words a line, in stored order from word 0: at most 15 lines.

Lines without a legend: `retail_display_values` already leaves out an empty legend for the OCRAM
profile; the recorder's switch joins that condition. The second page is `retail_display_restore`, the
lines and `retail_display_pause(900)`, in the return path only. The stop page shows page 1 alone.

Reading it: the newest bin is word `AT`; the one before it is `AT` − 1, wrapping to `BINS` − 1; the
oldest is `AT` + 1. The newest bin began (`~MARK` & `0x1ffff`) ticks before the last call's end, and
that call ended (`MARK` − `NOW`) ticks before the row was drawn. Each earlier bin is 167.77 ms. A bin
in which the game made no GD call is 0.

### 4.4 Host checks

- `tests/test_bg_intro.c`, in the style of `tests/test_bg_time.c` (scripted TMU0 and GD service, ASan
  and UBSan): each field's count and its stop at the full value; a call that crosses a bin edge; bins
  skipped; more than `BINS` bins skipped; TMU0 passing zero; the ring's wrap; `AT`, `MARK`, `NOW` and
  each bit of `LV`.
- The report check in the SH model (`tools/check_bgtime_report.py`'s way): both pages' lines, no MMIO
  besides the display and TMU0, the ring and the timer's words unchanged by the report.
- Fit and stack on both modules; off builds byte for byte.

## 5. The call rule [design]

### 5.1 The rule

In `deliver_work`, the run branch (`retail_async.c`, lines 1066 to 1074 at `e2adb85`):

```c
        const uint8_t *block = run_take(lba, &r);
        if(block) ++harvested;
        else if(kui_sci_run_held()) {
            /* The run still brings this block: a call waits for the floor,
             * the interrupt returns (the run's end calls it back). */
            if(e.in_irq || delivered >= wait) return;
            if(++polls >= RUN_POLLS) (void)run_end();
            continue;
        } else block = kui_sci_stream_take(lba, &r);
```

becomes

```c
        const uint8_t *block = run_take(lba, &r);
        if(block) ++harvested;
        else if(kui_sci_run_held()) {
            /* The run still brings this block and needs no one to wait for
             * it: a call returns here as the interrupt does
             * (docs/background-call-spec.md 5.1). */
            return;
        } else block = kui_sci_stream_take(lba, &r);
```

`polls` and `RUN_POLLS` go. Nothing else in the scheduler changes. `run_take` returns no block with the
run still held only when the run's next block is not wholly stored yet [code], so this is the one place
a call waited on a run.

Checked against the callers [code]: a GD call delivers once and then reports (`deliver(wait)`,
`report()`), so returning early is all it takes. Two other places wait without a limit
(`deliver(UINT32_MAX)`): the byte-stream bridge and Windows CE's part reader. Neither meets a run. A
byte stream is never given one (`run_plain`), a held run is ended by any call that is not EXEC, CHECK
or DRIVE before a new read starts, and the Windows CE reader is built without runs.

### 5.2 What a call does now [code; design]

| The call finds | It does | Masked time [estimate] |
|---|---|---|
| A live run, nothing new stored | returns | the call's own entry and exit |
| A live run with k blocks stored | sorts k, at most 64, and returns | k × 42 to 83 µs: 2.7 to 5.3 ms at 64 |
| A run that has ended, blocks left | sorts them (at most 64); when the last is out, ends the run and arms the next, or starts the single-block tail | as above, plus about 0.2 to 0.3 ms to arm |
| The tail, a small read, the back-off or a read no run can take (single blocks) | today's floor, unchanged: waits for at most `wait` − `delivered` blocks, where blocks sorted from a run in this call count as delivered | a tail of 10 blocks or fewer: at most about 4.5 ms with its restart. A back-off stretch or a read no run can take: up to the full 20 blocks, as today |
| REQUEST | starts the read; the run is armed in REQUEST's own after-work, as today | about 0.2 to 0.3 ms |

- The floor stays where calls are what moves the data: on single blocks. On a run the DMA moves the
  data, so the floor has nothing to protect.
- A read's last blocks always come by single blocks: a run cannot hold a read's last blocks, because
  its raw bytes need more room than the output they become [code, run spec 3.1]. So a read still ends
  the way it ends today, and the two tail rules the console rejected are not brought back.
- The reader's interrupt is unchanged. At a run's end (`ORER`) it sorts what is left, at most 64 blocks,
  ends the run and arms the next. The run spec's text says "at most 8 blocks"; the code as built and
  console-run allows 64 sorted blocks beside 8 single blocks, and that stays: stopping at 8 would leave
  the wire idle until the game's next call. This spec corrects that sentence of the run spec.
- **What can still make a long call.** Only single blocks under the floor. After two short runs in a
  row a read goes on by single blocks for 64 blocks (the rate rule), and a call there can wait for the
  full 20, like the baseline's longest call (7.97 ms). A game whose reads no run can take stays on
  single blocks altogether. DOA2 has none of the second kind (`SKIP` 0 on both run pages) and had 270
  and 351 short runs in its two sessions; how many came two in a row is not on the page. This step
  does not change that floor (section 11). `MAXC` shows whether it matters.

### 5.3 A run that stops moving

`RUN_POLLS` ended a run that a call had polled 200,000 times without a block. With no call waiting, that
guard is gone, and a run whose reception stood still without saying so would leave a read pending for
ever. A healthy run cannot stand still: the reader clocks the card itself and the channel stores a
32-byte line every 20.5 µs, and every way a reception ends (count reached, a lost byte, the channel
taken or switched off) is already seen by `run_running` and `run_stored`. The guard is for the case
nobody has seen.

In `kui_sci_run_next` (`src/experimental/sci3/sci3.c`), where a live run's stored count is refreshed:

```c
    if(r->state == RUN_LIVE) {
        uint32_t have = run_running(dmac) ? run_stored(r, dmac) : ~UINT32_C(0);
        /* A reception that takes bytes stores a line every 20 us. One that
         * shows the same count at 256 looks in a row (the byte wraps) has
         * stopped without saying so, and is ended like any other
         * (docs/background-call-spec.md 5.3). */
        if(have != r->have) r->still = 0;
        else if(!++r->still) have = ~UINT32_C(0);
        if(have != ~UINT32_C(0)) r->have = have;
        else if(!run_finish(s, r)) { *result = KUI_SCI_STREAM_RESET; return NULL; }
    }
```

with `uint8_t still` in `struct kui_sci_run`, cleared at arming. The code above shows the intent; the
builder writes it as the file's style and size allow. The limit is the byte's own wrap, 256 looks,
because a compare against another number costs 16 bytes more on the sketch (5.5). A look is one call
of this function. A moving run shows a new count every 20.5 µs (its first after 41 µs, since
`run_stored` holds back the first line), and 20.5 µs is 4,100 processor cycles. So 256 looks at one
count would have to cost 16 cycles each, 32 at a run's start; one look reads five registers of the
channel and the port (`run_running`, `run_stored`) and costs several times that [estimate]. A healthy
run therefore cannot trip the guard however fast it is looked at. With the rule the looks that find
nothing new are a GD call apart, and 256 of them span milliseconds. A game calling twice a frame ends
a still run after 2.1 s. An ended run keeps what it stored; the block falls to the single-block stream
by the rate rule, which has its own token limits.

### 5.4 The page: the longest call

The owner's gate needs one number: no call over 8 ms is `MAXC` ≤ 6,250 ticks. The frame row that showed
it costs 864 bytes and cannot go on the run reader. The timer has one spare word.

- `bg_time.c`, after-wrapper, unless `KUI_BG_FRAME` (which keeps the scanline in that word):
  `if(w[START] - now > w[SPARE]) w[SPARE] = w[START] - now;`
- `retail_resident.c`: the timer's row becomes `TM SECT WAIT CALL TCR MAXC`, five words (the row's
  words are already in that order in `vector400`). With `KUI_BG_FRAME` the row stays as it is: that
  build has its own `MAXC`.

A call here is what the frame row measured (`call_start - now` in `bg_bound.c`): from the reader's
start of the call to the end of its after-work. So this `MAXC` compares with the baseline's 6,225.

**If room allows, and only then:** a fifth word on the run row, `RUN ARM SHORT BLK SKIP IRQ`: the
blocks of runs that the reader's interrupt sorted (a count beside the run's four, raised in `run_take`
when the interrupt is the caller). Against `BLK` it says how much the reader's interrupt is let in at
runs' ends, which is what a slow result would turn on (section 9.5). With the timer on, the page has no
other word for it. It is last in the order of 5.5.

### 5.5 Room and stack [count; estimate]

- The run reader with the timer ends at `0x8c007e6c`: 52 bytes to spare [count].
- The changes, counted on small extracts with the host's `sh4-linux-gnu-gcc -Os` (not the project's
  compiler, not linked; the module's own figures will differ) [count on extracts]: the rule, about 40
  bytes less; the still guard, about 44 more (36 of code, 4 of state, 4 to clear it at arming); `MAXC`,
  about 13 more (8 of code, 5 of legend). A net of about 17 bytes. `IRQ` is about 28 more (20 of code,
  4 of state, 4 of legend): 45 of the 52 in all, so it may fit and may not.
- Order when room is short: the rule with its still guard first (one behaviour), then `MAXC`, then
  `IRQ`. Leaving `IRQ` out needs no question; the record says that it was left out.
- **Stop rule:** if the rule, the guard and `MAXC` do not fit together, stop and report the overflow.
  Do not drop the still guard, `MAXC` or an `SD` row to make room without asking.
- Stack: no new call level. `check_retail_stack.py` decides.

## 6. What it should give [estimate]

From the desk model (sixty reads of 40 to 234 blocks; handler's own work 1 ms; all scenarios in
`bg_call_model.txt`):

| The game calls | Reader | Read | In calls | Longest call | Frames drawn | Longest without a new frame |
|---|---|---|---|---|---|---|
| once a frame from its handler | baseline | 48.8 ms | 55.7% | 7.03 ms | 78 of 175 | 173 ms |
| | wide | 46.7 ms | 88.9% | 10.42 ms | 10 of 168 | 1,520 ms |
| | run reader as built | 45.8 ms | 60.8% | 8.32 ms | 95 of 164 | 162 ms |
| | **call rule** | **50.9 ms** | **10.9%** | **3.30 ms** | **183 of 183** | **22 ms** |
| the same, reader's interrupt never let in | baseline | 53.0 ms | 82.3% | 7.03 ms | 51 of 190 | 199 ms |
| | **call rule** | **62.6 ms** | **15.7%** | **3.69 ms** | **225 of 225** | **22 ms** |
| without pause from the main thread | baseline | 46.5 ms | 93.5% | 7.03 ms | | |
| | **call rule** | **44.3 ms** | **68.2%** | **4.37 ms** | | |
| every 1.5 ms, interrupt never let in (a boot) | baseline | 54.3 ms | 79.5% | 7.03 ms | | |
| | **call rule** | **46.9 ms** | **21.4%** | **4.59 ms** | | |

- The run reader as built comes out like the baseline for frames: its calls still wait 20 blocks each,
  on the run. That fits its console result: no gain, and 8% more time inside calls.
- With the rule a call's cost is the sorting. Sorting a block was estimated at 42 µs (run spec) and
  has never been measured on the console for a run; at 70 µs the model's longest call is 4.35 ms, at
  83 µs (the single-block check and copy) 5.47 ms, both with every frame drawn.
- Where the game calls without pause, "in calls" stays high because the game is doing nothing else: it
  makes about 1,800 short calls a read instead of 8 long ones. Its interrupts are then held off for
  tens of microseconds at a time, not 7 ms.
- Read time: between 6% less and 4% more where the reader's interrupt is let in (the 6% is one read of
  2,122 blocks, DOA2's largest). Where the game calls once a frame **and** keeps the reader's
  interrupt out, the model reads 18% slower than the baseline, because a run's end waits for the next
  call. The baseline is fast there only because it is latched.

Expected on the page [estimate]:

- `MAXC`: 2,600 to 4,300 ticks (3.3 to 5.5 ms) if no call of the session meets a long stretch of
  single blocks. If one does (the back-off of 5.2), a full floor with a stream start: about 5,400 to
  6,200 ticks, as on the baseline. The gate's line is 6,250, which is 25 ticks above the baseline's own
  longest call.
- `CALL` / `SECT`: about a fifth of the baseline's 841 ticks for reading done at one pass a frame.
  About the baseline's for reading done by calling without pause, where many short calls take the
  place of a few long ones. How DOA2's reading divides between the two is not measured, so this number
  is reported and not ruled on.
- `WAIT` / `SECT`: within about 5% of the baseline's where the reader's interrupt is let in at runs'
  ends; up to about 18% over where the game calls once a frame and keeps it out.
- `RUN BLK`: about three quarters of the blocks, as before. `RUN IRQ`, if it is on the page: about a
  quarter of `BLK` where the game calls once a frame and lets the interrupt in (26 to 28% in the
  model, `bg_call_irqshare.txt`); near 0 where the game calls without pause or keeps the interrupt
  out. `CALL` / `SECT` tells those two apart: high in the first, low in the second.

## 7. Host checks for the call rule [to build]

- **Scheduler half** (`tests/bgrun_demand.c`, `tests/run_bgrun_demand.py`, UBSan and ASan+UBSan). Every
  existing check still passes: the byte-exact requests, the CRC retry, the foreign channel, the route
  losses, the cancellations. The proof's request loops may need more calls, since a call no longer
  waits; no check is weakened. New checks:
  1. A topping call that owes the whole floor and meets a live run with nothing new stored returns
     without a block and without ending the run.
  2. The same call with three blocks stored delivers exactly three.
  3. With more than 64 blocks stored, one call delivers exactly 64.
  4. On the single-block tail, a topping call waits as today: at most `wait` less what it delivered.
  5. Across a whole request, no call makes more than one look that finds the run's next block missing.
- **Driver half** (`tests/test_bgrun.c`, `tests/run_bgrun.sh`, `tests/bgrun_faults.py`). A new
  scenario: a live run whose channel stops storing while it still reads as running is ended at the
  256th look in a row that finds the same count, not at the 255th; it keeps the blocks it stored, and
  the request completes byte-exact through the stream. A run that stands for 255 looks and then stores
  a line is not ended. A healthy run looked at 10,000 times in a row with the model's wire moving
  never trips the guard. Two new deliberate faults, both caught: the guard removed, and the guard
  tripping at the first look that finds the same count. The run's state grows by a byte, and the
  scheduler test's copy of it (`tests/bgrun_demand.c`) with it. An existing check that looks at a
  stopped wire 256 times or more now meets the guard by design: it is changed to move the wire or to
  expect the ended run, and the record lists each such change.
- **Timer** (`tests/test_bg_time.c`): the spare word holds the longest call and never shrinks; the row
  has five words. `tools/check_bgtime_report.py` for the row.
- **Gates.** Fit and stack. Off builds: with `KUI_BG_RUN=0` and no timer the tree rebuilds SCI3 stage 1
  byte for byte, and no delivered recipe's bytes change. With `KUI_BG_RUN=1` the module changes by
  design.

## 8. Risks [inference]

| Risk | What it would look like | Answer |
|---|---|---|
| The reader's interrupt now sorts more at a run's end: up to 64 blocks with every interrupt blocked, about 3 ms in the model (0.13 ms today). Today's calls already hold the game's interrupts off for up to 8 ms, but this can fall just before a vertical blank | a new hitch in a fight or an intro, or sound trouble | watch the clip; the next single change would be a lower limit for the interrupt (at the price of an idle wire until the next call) or sorting in slices |
| Reads slower where the game calls once a frame and keeps the reader's interrupt out: a run's end then waits for the next call. October's fifth run hints that DOA2's intro may be such a stretch (3.4) | `WAIT` / `SECT` up with `RUN IRQ` near 0 and `CALL` / `SECT` low; the loading screen or the intro longer | the read-time line of 9.3; launch 1's ring shows how much the interrupt brings in the intro today (9.4); candidates in section 10 |
| A read of 3 or 4 sectors (11 to 20 blocks). Today the EXEC that follows its REQUEST finishes it inside one masked call. With the rule it ends in the background and is seen done one pass later, if DOA2 makes that EXEC and looks once a frame | many small reads in a row take a frame longer each: `WAIT` / `SECT` up with `RUN IRQ` healthy | the same line; launch 1's ring shows the intro's read sizes (`R` against the blocks); the prepared single change is in section 10 |
| The still guard trips on a healthy run | `RUN SHORT` and `SD OVR` far above the earlier pages (270 and 351 short runs, 860 to 1,381 overruns) | the host checks of section 7; the page |
| A full single-block floor in a back-off stretch meets the 8 ms line (5.2) | `MAXC` between about 6,000 and 6,400 | over 6,250 it is a fail of the gate as written, reported with this note; the owner decides; a change to that floor would be a separate step |
| The stall is not the latch | the call rule passes its page and the intro still holds | launches 1 and 3 say which explanation holds; no further guess here |
| The recorder does not fit | the build meets 4.2's stop rule | `BINS` down to 60, then without `LV`; below that the owner is asked |

## 9. The console test

### 9.1 Modules

| | Module | Why |
|---|---|---|
| 1 | Baseline with the recorder: SCI3 stage 1, timer, `KUI_BG_INTRO` | control; the gate's reference clip against the same opponent; shows how close today's reader is to the latch, and what the intro reads |
| 2 | The call rule: SCI3 stage 1, timer, runs, this spec's rule | the change |
| 3 | Wide with the recorder: as 1 with `KUI_BG_TAIL_WIDE=1` | second control; the launch that explains the freeze |

One game (DOA2), one launch each. Launch 3 is a build the owner has already rejected: its only use is
to explain the freeze. Without it the fix can still pass or fail its gate, and launch 1 still shows the
game's calling pattern, but why the wide build froze stays an inference.

### 9.2 What the tester does

Every launch: the same mode and fighters, so that the first fight's intro shows the same two fighters
on the same stage. The owner's gate asks for the same opponent; how to get it is the tester's choice.
If it is easy, take the pair of the wide clip of 21 December (Leon as the opponent, on that stage): its
intro is the one that froze. Film at 60 frames a second from the loading screen before the first fight.

- **Launches 1 and 3.** When "GET READY" of the first fight appears, press A+B+X+Y+Start. A few
  seconds late does no harm: the ring holds ten seconds or more. Two pages follow, 15 seconds each.
  Keep filming until the second page has gone, and photograph each page if that is easy.
- **Launch 2.** Do not press at the first fight. Play the three fights as on 21 December, then return
  and photograph the page.

### 9.3 The rule for launch 2

| Part | Rule |
|---|---|
| The owner's gate, calls | `MAXC` ≤ 6,250 (`0000186A`) |
| The owner's gate, intro | the first intro's longest hold is no longer than the longest hold in launch 1's intro, same opponent, measured as in `bgframe-result.md` (60 fps, frame differences, the same threshold on both clips) |
| Validity | `SD CRC` and `SD TOK` 0; `TCR` 2; `SECT` ≥ 5,000; `RUN BLK` at least 60% of `SD DMA` |

All three hold: **PASS**.

Beside the gate, one line on read time: `WAIT` / `SECT` ≤ 1,540 ticks (10% over the highest of the four
baseline pages, 1,373 to 1,400). The owner's gate does not name read time, so this line does not turn
a pass into a fail. Over it, the result is reported as **PASS, READS SLOWER** and goes to the owner as
a trade between smoother frames and that load time.

Also reported, not part of any rule:

- `CALL` / `SECT` against 841, `RUN SHORT`, `SD CMD`, `SD OVR`, and `RUN IRQ` against `BLK` if it is on
  the page.
- The share of held frames in the first intro against launch 1's.
- From the clips of launches 1 and 2: the time from the loading screen's first frame to the intro's
  first frame, and from there to "GET READY". These say whether the load before the fight or the
  intro itself got longer.

If the opponents do not match, the intro part is not scored and the launch is repeated only if the
owner wants to.

### 9.4 Reading launches 1 and 3

1. In each clip find the frame where the game's picture gives way to the return page, and place the
   ring by 4.3. Mark the clip's held runs of 5 frames or more on the ring.
2. For each hold that covers a whole bin, read those bins against the table of 3.5, and the same
   stretch of the other launch. For a shorter hold read the bins it touches, with less weight.
3. Say which row of 3.5 the pages show, with the words quoted. If none fits, say that.
4. From launch 1 alone, over the intro's bins: the blocks by calls and by the interrupt, the reads
   started, and so the blocks a read. This says how long the intro's reads are and how much of their
   data the reader's interrupt brings today. Two things follow for the call rule. Reads of 10 blocks
   or fewer never meet a run, so the rule leaves them as they are. And if the interrupt brings almost
   nothing in an intro whose reads are longer than one call's 20 blocks, the call rule's reads there
   are the slower kind of section 6.
5. `LV`: the levels the long calls came at, against 4.1.

Validity for a ring: `TCR` 2, and at least one bin in the intro with blocks. (`MARK` − `NOW`) is
reported with the ring; it has no limit, because a game that stops calling leaves the ring ending at
its last call.

### 9.5 What follows

| Result | Next |
|---|---|
| Launch 2 passes, reads inside the line | the rule stays in the run reader; the owner picks the next step of section 10 |
| Launch 2 passes, reads slower | the owner's choice. `RUN IRQ` near 0 with `CALL` / `SECT` low: runs' ends wait for calls (section 10, 5a). `RUN IRQ` healthy: small reads are the suspect (5b). Without `IRQ` on the page the two are not told apart, and that is said |
| `MAXC` over 6,250 | fail by the gate as written. `RUN SHORT` and `SD CMD` say whether a back-off stretch is behind it (5.2); a change to that floor is a separate spec |
| The intro holds longer than launch 1's | fail; the rings of 1 and 3 say what the intro's reads look like; the next spec starts from them |
| The ring shows the latch on wide and not on the baseline | the explanation stands [console]; today's single-block readers on other games can be checked with the same recorder, one launch each |
| The ring shows something else | recorded as found; the fix's own result is not changed by it |

## 10. Every Background game [design]

- **Where the rule acts.** In the shared scheduler, behind the run switch, with no title condition. It
  acts on every plain read into main memory of every game whose reader has runs.
- **Where runs exist today.** Only the stand-alone New reader on SCI3 (Background New without the
  virtual VMU), in test recipes. SCI3 stage 1 passed on the console on 20 December; turning it on in the
  delivered recipe is the owner's pending decision. So today the rule reaches one of the four
  Background families, and no delivered build.
- **What a game needs to gain.** Reads of 5 sectors or more into main memory gain fully; reads of 3 or
  4 sectors use a run but may be seen done a pass later (section 8). Reads into video or sound memory
  and byte streams stay on single blocks, as today.
- **What the recorder gives the other families.** They share the single-block floor that the latch is
  about. If launches 1 and 3 show the latch, that finding holds for their reader too, on every game
  that calls the way DOA2 does, and the recorder can be built on them to look.

The order I recommend, one change and one gate at a time:

1. This spec on DOA2.
2. On a pass: the same pair of launches (baseline, call rule) on one or two more stand-alone Background
   games of the owner's choice, under the same gate. No new code.
3. The owner's decision to deliver SCI3 with runs and the rule in `Makefile.native-standalone-general`.
4. Runs for the Background module that lends its port (Background New with the virtual VMU, Background
   Legacy) and for Plain Background. Each needs its SCI3 stage first, and runs there need what the
   scheduler's own `#error` names: sliced waits, revival and the loan. A spec of its own; its room is
   not counted yet.
5. Tuning, each a single change under the same gate, chosen by what the pages show. None is designed
   here:
   - a. where runs' ends wait for calls: fewer run ends a read (no short second run), or the next run
     armed above the one being sorted, which only reads over 64 KiB of raw bytes have room for;
   - b. a read that one call's floor can finish (20 blocks or fewer) left on single blocks, where the
     first call finishes it as today;
   - c. the short second run and its extra restarts (2,529 `CMD18` starts against 1,042);
   - d. the interrupt's share at a run's end (a lower limit, or slices);
   - e. the sorting cost, and the report of a finished read.

If the recorder shows the latch on today's reader, a rule for the single-block floor itself becomes
worth designing for the families that have no runs yet. It is not designed here: October's runs show
that a smaller floor makes the game wait for data, so it is a trade that needs the recorder's numbers.

## 11. Steps and who should do them

| Step | What | Model, effort |
|---|---|---|
| 1 | Build the call rule: commits A to D below, host checks of section 7, the module | Opus, high |
| 2 | Build the recorder: commit E, host checks of 4.4, modules 1 and 3 | Opus, high (same session) |
| 3 | Package the three modules with the tester's steps of 9.2; record `docs/bgcall-test.md` | Opus, high (same session) |
| 4 | The owner's three launches | |
| 5 | Read the pages and clips by 9.3 and 9.4; record `docs/bgcall-result.md` | Opus, high |
| 6 | Only if the result fits no row of 9.5: a diagnosis | ask the owner first |

Source commits, one behaviour each, tests with their change, records apart:

- **A.** `bg_time.c`, `retail_resident.c`: the longest call on the timer's row (test-only module).
- **B.** `retail_async.c`, `sci3.c`: a call never waits on a run, and the still guard that replaces
  `RUN_POLLS`. One behaviour: who waits for a run. Behind `KUI_BG_RUN` only.
- **C.** Only if the module then fits (5.5): `retail_async.c`, `retail_resident.c`: the `IRQ` word on
  the run row. A count; no behaviour.
- **D.** The host checks of section 7 that are not already in A to C.
- **E.** `bg_intro.c`, its recipe, the row and the ring's page, `retail_display_values`' empty legend
  for the switch (test-only).
- **F.** Records and evidence.

Not to do in this step: no change to the single-block floor, to `RUN_MIN`, `RUN_MAX`, the 64-block
limits, the rate rule or which reads get a run; no delivered recipe; no measurement beyond section 9.

Evidence beside this spec, in `docs/evidence/background-call-spec/`: the desk model and its output
(`bg_call_model.py`, `bg_call_model.txt`), the model's reading of the interrupt's share
(`bg_call_irqshare.py`, `.txt`), the recorder's size sketch (`bg_intro_sketch.c`) and the size counts
with their extracts (`size_extracts.txt`).

## 12. Left unmeasured

- The cost of sorting one block of a run on the console (42 to 83 µs assumed).
- How long the reader's interrupt runs at a run's end with the rule (about 3 ms in the model). The run
  reader's page has no room for it. How often it is let in is on the page only if `IRQ` fits.
- Whether DOA2 makes an EXEC straight after each REQUEST, and whether its EXEC and CHECK come from its
  frame handler. `M` and `LV` narrow the second; nothing here measures the first.
- How many of DOA2's reads are 3 or 4 sectors long (the session's average is 29 sectors; the sizes
  were never counted).
- The call rule's own intro, bin by bin: the recorder does not fit on the run reader, so launch 2 is
  judged by its clip and its page.
- The run reader's intro as built on 21 December: its video (`20261221_113816163.mp4`, hand-held, 24
  frames a second) was not scored.
- The sizes of the linked modules: every byte count here is from a sketch or an extract on another
  compiler.
- Any game but DOA2.
