<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: the CD music's card stream without a spare timer

Written 11 December 2026 (CST). A documentation-only study. No reader or
K-UI was built. No code was changed. No console test was requested. No game
program was read. The owner: "Sure, do the study".

The question: in the CD music reader `e6a7c70c3103`, a game that holds both
spare timers (TMU1 and TMU2) makes the reader begin its card streams without
a timer. Its music ring then runs dry far more often. Why exactly, and what
can the reader do without a spare timer?

Inputs:
- The 11 December console result of `e6a7c70c3103`
  ([delivery](cdda-sci-route-rebind-round-1-delivery.md), "Console result";
  [decoded report](evidence/cdda-sci-route-rebind-round-1/console-2026-12-11/report-decoded.txt)).
- The two earlier On-line runs ([Monaco study](cdda-monaco-music-study.md)).
- POD SpeedZone under Test 104
  ([rates](evidence/cdda-background-test-104/console-2026-12-05/rates.txt)).
- The [dry-rings study](cdda-dry-rings-study.md) and its model.
- The source at this branch (`src/loader/toy_wire_stream.c`,
  `src/loader/toy_cdda_aux_card.inc`, `src/loader/toy_cdda_card.c`).

Evidence: [evidence/cdda-no-timer-stream-2026-12-11](evidence/cdda-no-timer-stream-2026-12-11/README.md).

How each statement is known:
- **[code]**: read in K-UI's source.
- **[count]**: a figure in a console report, or arithmetic on one.
- **[record]**: read in a repository document.
- **[model]**: the dry-ring model, as run for this study.
- **[inference]**: inferred from the above.
- **[design]**: a choice this study proposes.
- **[estimate]**: a rough size, cost or risk judgement.

## In short

- **The timer's job is to wake the reader, not to count.** TMU0 already
  counts. What a spare timer adds is an interrupt 2.62 ms after a lost byte.
  [code]
- **Without a timer the reader does not take Test 101's fixed wait at
  all.** It keeps Test 100's ladder. Behind a run of 128 bytes or more, a
  lost byte is followed by receiving on at once. [code]
- **Receiving on at once runs into the rest of the game's burst.** A second
  byte is lost in the same 516-byte block. The block cannot be rebuilt and
  is read again. [code, record]
- **A re-read costs about two heartbeats of supply.** The stream's buffered
  blocks are dropped, one heartbeat waits for the card, the next reads one
  block by programmed transfers, then a new stream refills for about 16 ms.
  A refill hit by the next burst gives the next re-read. Rows of them empty
  the 277 ms ring. [code, record]
- **The counts fit this.** Every "visit left one waiting" and every
  programmed read is a re-read or a stream start. On-line and Monaco US lose
  about 5.5 bytes per re-read, as the model's no-timer rule does. [count,
  model]
- **The game's own disc reads explain none of it.** No data read came
  during a play in any slot. [count] On-line's busy scenes most likely mean
  more sound commands, so more lost bytes. [inference]
- **Recommendation: candidate A.** Give a stream without a timer the same
  fixed 2.62 ms wait, ended by TMU0 at the next call that passes by. It is
  one line in the CD music reader, behind a new switch, and runs code the
  reader already has. In the model it removes On-line's dry rings and is
  never worse than today's rule. [design, model]
- **Fallback, not now: candidate B.** Use the serial port as its own timer:
  a "blank run" of 4,096 clocks with the card deselected. It ends by the
  interrupt the reader already owns. Larger, and untried on hardware.
  [design, estimate]

## 1. What the timer does for a stream [code]

### 1.1 The choice

1. At each stream start, `kui_wire_start` calls `timer_choose`
   (`toy_wire_stream.c`). It looks at TMU2, then TMU1.
2. A timer that counts, has UNIE set, has an IPRA priority, or whose table
   entry no longer holds the game's default is marked "not taken again"
   for the session.
3. With none free, `w->mode` stays 0. The stream still begins. This is not
   a decline.
4. The 11 December report: Monaco US 161 streams, On-line 453 streams, all
   "without one"; "not taken again: TMU1 and TMU2". KOF and Doraemon: every
   stream had TMU1. [count]

### 1.2 With a timer (KOF, Test 101 and Test 104)

1. At the audio's take-over: `if(w->mode) w->backoff = KUI_WIRE_FIXED_WAIT;`
   (2,048 ticks, 2.62 ms; `toy_cdda_aux_card.inc`).
2. A lost byte inside a run ("a cut") reaches `wire_stopped`, usually in the
   serial port's error interrupt (ERI).
3. Every cut, after a long run or a short one, goes to `KUI_WIRE_WAIT`.
   `timer_look(w, BEGIN)` arms the timer as a one-shot for 2,048 ticks.
4. The timer's interrupt comes 2.62 ms later, wherever the game is. Its
   visit (`kui_wire_timer`) ends the wait and arms the next run.
5. So the stream rests through the game's burst of sound commands, and
   restarts 2.62 ms later, between heartbeats.
6. A run that reached its count is received on at once, as before.

### 1.3 Without a timer (Monaco US, On-line, POD SpeedZone)

1. The take-over leaves `w->backoff` at `KUI_WIRE_BACKOFF_MIN` (64 ticks).
   The fixed wait is not set.
2. On a cut, `wire_stopped` takes Test 100's ladder:
   - behind a run of 128 bytes or more (`KUI_WIRE_GOOD_RUN`): the backoff
     goes back to 64, and the stream receives on at once (`wire_arm`), in
     the same interrupt;
   - behind a shorter run: `KUI_WIRE_WAIT` for 64 ticks (82 us), doubling
     to 1,024 (1.31 ms).
3. Nothing wakes a waiting stream. The serial port is stopped, so no ERI
   comes. There is no timer.
4. `kui_wire_service` ends the wait only when called, through
   `wire_waited`: TMU0 shows the wait's ticks have passed
   (`KUI_TOY_WIRE_TITLES`, on in the recipe). The calls are:
   - the heartbeat's card visits (`toy_cdda_fill`), 3.2 to 3.3 a heartbeat,
     back to back within about 1 ms, 60 times a second;
   - a delivery visit for a GD call of the game's (`toy_cdda_claim`). Their
     rate in a race is not reported.
5. The heartbeat runs the audio only while TMU0 is on the 781,250 Hz
   profile (`clock_now`, `toy_cdda_card.c`). So wherever the music plays,
   TMU0's ticks are the ticks the waits assume.

### 1.4 The difference that matters

- With a timer, a cut always means a 2.62 ms rest, ended on time.
- Without one, a cut behind a long run means no rest at all. A cut behind
  a short run means a rest that ends at the next call, often the next
  heartbeat.
- The first is the harmful one. The [dry-rings study](cdda-dry-rings-study.md)
  showed it on Toy Commander under Test 100, which had a timer but this
  same ladder. [record]
- Test 101 left the no-timer stream on the ladder on purpose: "its waits
  end only when a call passes by, which may be a frame later". The model's
  "hold" rule then collapsed for a burst just behind every heartbeat.
  [record] Section 4 shows today's no-timer rule collapses in those same
  rows. [model]

## 2. Where the re-reads and waiting visits come from [code]

1. **A re-read.** A block with two lost data bytes, or a lost CRC byte, is
   not handed on (`++m->rereads; toy_cdda_halt()`). The stream stops. The
   blocks it held behind the bad one, up to 63, are dropped.
2. **The waiting visit.** The next heartbeat's visit asks the low reader
   for that block. The card has not answered yet, so the visit ends with
   the read waiting (`++m->seek_waits`).
3. **The programmed read.** The heartbeat after that reads the block by
   programmed transfers (`++m->seek_blocks`), about 1.22 ms, and the stream
   takes over again.
4. **The refill.** The new stream receives about 16 ms without a break to
   fill its 32 KiB buffer. A burst of the game's in that time can cut it
   twice in one block again.
5. So each re-read costs one waiting visit, one programmed read and about
   two heartbeats with little or no supply. Music needs 5.74 blocks a
   heartbeat. The output ring holds 12,224 frames, 277 ms.
6. Rows of four to five re-reads empty the ring, and it is begun again.
   The [dry-rings study](cdda-dry-rings-study.md) found rows before every
   dry ring. [record]

## 3. The reports

### 3.1 The counts [count]

From `counts.txt` (reader `e6a7c70c3103`, 11 December):

| | KOF (timer TMU1) | Monaco US (none) | On-line PAL (none) |
|---|---|---|---|
| Music | 85.7 s | 93.6 s | 69.6 s |
| Re-reads | 29, 0.34 a second | 135, 1.44 a second | 335, 4.81 a second |
| Lost bytes inside a run ("overruns") | 132, 1.54 a second | 744, 7.95 a second | 1,826, 26.2 a second |
| Overruns per re-read | 4.6 | 5.5 | 5.5 |
| Runs not begun for room, a second | 21.5 | 23.2 | 21.7 |
| Blocks rebuilt | 6.5% | 6.8% | 6.7% |
| Programmed reads | 33 | 139 | 344 |
| Visits left one waiting | 33 | 139 | 344 |
| Programmed reads minus re-reads | 4 | 4 | 9 |
| Key-ons | 4 | 4 | 9 |
| Rings run dry | 0 | 1 (0.64 a minute) | 8 (6.90 a minute) |
| Programmed read time | 40.4 ms | 170.5 ms | 421.7 ms |
| Per programmed read | 1.225 ms | 1.226 ms | 1.226 ms |

Earlier, with reader `2169b7ca8619`: On-line 4.41 re-reads a second with
9.52 dry a minute, and 3.89 with 4.64. [count, record]

POD SpeedZone (Test 104, no timer, 152 s): 0.51 re-reads a second, 1.97
overruns a second, no ring dry. [count, record]

### 3.2 What they show

- **Waiting visits and programmed reads are the re-reads.** In each slot
  they are equal. They exceed the re-reads by the key-ons exactly: one
  stream start per key-on (On-line: 1 play plus 8 dry rings). [count,
  code] They are a consequence, not a separate cause.
- **The programmed-read time is the re-reads' cost too.** 1.226 ms a block,
  as everywhere. [count] On-line spends 0.6% of its time there. It does not
  starve the heartbeat: 60.6 heartbeats a second, none skipped, the longest
  2.95 ms. [count]
- **The timer is not the only factor; the game's load is the other.** POD
  has no timer either, and almost no lost bytes: no dry ring. [count] A
  game without a timer runs dry only where it also loses many bytes.
  [inference]
- **The no-timer counts match the model's no-timer rule.** With trains of
  game commands at random times (`results.txt`, N1) [model]:

  | | Model, today's rule without a timer | Console |
  |---|---|---|
  | 50 trains a second | 8.1 overruns/s, 1.36 re-reads/s, 6.0 per re-read, 0.04 dry/min | Monaco US: 7.95, 1.44, 5.5, 0.64 |
  | 100 trains a second | 21.2, 4.54, 4.7, 3.1 dry/min | On-line: 26.2, 4.81, 5.5, 6.90 |

  - The re-reads and lost bytes match. [count, model]
  - The console runs dry two to sixteen times as often as random times
    give. Monaco US's figure is one event. [count]
  - That fits re-reads that come in clusters, not spread out. [inference]
- **The game's own disc reads explain none of it.** [count]
  - On-line: 1 PLAY, 0 PAUSE; 0 plays ended by a data read; 0 streams
    ended for a read of the game's; 0 yields. Monaco US: 0 and 0 too.
  - So no data read came while the music played. On-line's 85 read-ahead
    windows were all outside the play. [count, inference]
- **The busy scenes.** The owner hears the skips "usually when a lot of
  cars had bunched together on the track". [record] More cars near the
  camera most likely means more sound commands a frame, each a read of the
  sound chip that can cost a byte. That gives clusters of cuts and rows of
  re-reads. [inference] Not measured: the report has no time line, and
  Monaco's programs were not read for this.
- **The re-bind is not involved in On-line.** It shows no re-bind line.
  Its rate lies between its two earlier runs. [count]

## 4. The model with the no-timer rules [model]

`rules.py` adds two rules to the 4 December model, unchanged otherwise:
- `nowpoll`: today's no-timer rule (section 1.3);
- `poll`: candidate A, every cut waits 2.62 ms, ended at a heartbeat's
  visit at or after that time.

The model's `wait` (ended by an interrupt) stands for a timer, and for B.
Each row is 5 seeds of 1,200 s. Figures: re-reads a second, rings dry a
minute.

| Load | Today, no timer | A: polled wait | Timer, or B |
|---|---|---|---|
| 50 trains/s at random times | 1.36, 0.04 | 0.24, 0 | 0.26, 0 |
| 100 trains/s | 4.54, 3.1 | 0.32, 0 | 0.39, 0 |
| 123 trains/s (Test 100's fit) | 6.95, 10.3 | 0.37, 0 | 0.45, 0 |
| One train 0.3 ms behind every heartbeat | 322, 551 | 317, 543 | 1.37, 0 |
| 1.0 ms behind | 110, 509 | 0, 360 | 1.37, 0 |
| 1.5 ms behind | 326, 559 | 0, 164 | 0.43, 0 |
| 2.5 ms behind | 82, 449 | 0.35, 0 | 0.43, 0 |
| 4.0 ms behind | 17, 129 | 0.47, 0 | 0.35, 0 |
| 8.0 ms behind | 16, 82 | 0.18, 0 | 0.18, 0 |
| 12 ms behind | 10.4, 0 | 0.18, 0 | 0.18, 0 |
| A 2.8 ms burst every second heartbeat | 4.09, 0.10 | 0.74, 0 | 1.26, 0 |

- At random loads, A does what the timer does. [model]
- A burst within 1.5 ms behind every heartbeat starves A's supply: the
  stream only restarts at heartbeats. Today's rule starves in the same
  rows, and worse. [model]
- So in the model A is never worse than today's rule. A title that plays
  well today without a timer is not in those rows. [model, inference]
- Only an interrupt-ended wait (a timer, or B) holds in every row. [model]
- The model has no GD-call visits. On the console those can end A's wait
  sooner, closer to the timer's. [code, inference]

## 5. Options without a spare timer

Room today: the front page uses 0x77C of 0x1000 bytes; the stage ends at
8CED4FC8 [record]. The low reader and the worker have 4 bytes each
[record]. The lease's size and place stay as they are in every option
below.

| Option | What it needs | Room | Risk to the game | Reach | Accepted readers | Verdict |
|---|---|---|---|---|---|---|
| **A. Polled fixed wait** | Set the fixed wait for every audio stream, not only one with a timer | One line in the auxiliary; front page untouched | None new: no register of the game's is read or written beyond TMU0's count, as today | Every no-timer stream of the CD music reader | Only the CD music reader changes; switch off gives `e6a7c70c3103`'s bytes | **Recommended** |
| **B. The serial port as its own timer** | After a cut: deselect the card, receive 4,096 bytes into one fixed word (channel 1, destination fixed), and resume at that run's ERI; a cut in it re-arms the rest | About 250 to 400 bytes in the front page; 3 or 4 call sites in the stream's code; the stage moves | Low for the game; unknown for the card (32,768 clocks with CS high) | Every stream, with or without a timer | Only the CD music reader | **Fallback**, if A's console run shows starving |
| Busy-wait in a visit or interrupt | Spin 2.62 ms after a cut | Small | High: most cuts are served in the ERI; spinning there takes the game's CPU (On-line: up to 7%) | All | | **No.** The game's burst is paused while the reader spins, so the spin does not wait it out |
| TMU0 read-only | Already read | | | | | Already the clock; gives no wake-up. It is what A uses |
| SH4 RTC periodic interrupt | A new interrupt route (table entry, IPRA field), 3.9 ms steps at best | Low reader/stage: no room | Unknown use by games | All | Low reader changes for every reader | **No.** New route, and whether the Dreamcast's SH4 RTC runs is not known |
| SH4 performance counters | Read-only counting | | | | | **No.** No interrupt, nothing TMU0 lacks |
| AICA (G2) timers | Reads and writes of the sound chip | | High: each access is a bus hold, the very cause of lost bytes; the sound driver owns them | | | **No** |
| Vblank or heartbeat count | Already the heartbeat | | | | | **No gain.** A polls at the heartbeat already; a mid-frame line interrupt belongs to the game's display |
| Share TMU1 read-only | | | | | | **No.** Counting only; the Ubi engine's clock; no wake-up without writing it |
| Chain into the game's TMU2 interrupt | Write the game's TMU2 entry with a trampoline | Front page | High: a game-owned entry; TMU2 is stopped in Monaco US (start bits 03) | Titles whose TMU2 ticks | | **No** |
| Larger ring or read-ahead | A larger output ring in the driver's spare sound memory, or a larger stream buffer | Stream buffer is in the lease | Lease change against AGENTS.md | All | | **Not now.** It treats the symptom; rows longer than the ring still run dry |
| Mend two lost bytes from the CRC16; keep the blocks behind a bad one | The dry-rings study's later steps 1 and 2 | Some front page | No check left on a mended block (mending) | All titles, with or without a timer | | **Not this question.** They cut the cost per re-read, not the cause; the share of re-read blocks with exactly two lost bytes is not known |

Notes on B [design, inference]:
- A run that reaches its count ends with an overrun, and that overrun is
  the ERI the reader already owns. A blank run of 4,096 bytes at 0.64 us
  ends 2.62 ms later. No timer and no new interrupt route.
- The stream already leaves the card deselected between runs, and the card
  resumes its CMD18 when selected again (`wire_handoff`, `wire_arm`).
- SD cards in SPI mode should ignore the clock while CS is high. That
  32,768 clocks leave the card's place unchanged is not tried.
- A bus hold during a blank run cuts it. Re-arming the remainder keeps the
  wait near 2.62 ms. Each such cut costs one ERI and one module reset.
- It needs a new state in the stream's hot code, its own capture and stop.
  That is the reader's most exercised code.

## 6. Recommendation: candidate A

### 6.1 The change [design]

One behaviour change against `e6a7c70c3103`, in the CD music reader only.

- New switch, for example `TOY_CDDA_WAIT_ALL`. In
  `toy_cdda_take_over` (`toy_cdda_aux_card.inc`), with it on:
  `w->backoff = KUI_WIRE_FIXED_WAIT;` for every audio stream, in place of
  `if(w->mode) ...`.
- Nothing else changes. `wire_stopped` already treats a backoff above the
  ladder's top as the fixed wait. `kui_wire_service` already ends a
  no-timer wait through `wire_waited` and TMU0.
- The same path already runs today for a stream whose timer was let go in
  the middle of a stream (`timer_look` sets `mode` 0). The console has
  never shown one ("timers let go: 0"). [code, count]
- The movie window's stream keeps its rule. A stream with a timer behaves
  exactly as now.
- Every title the reader starts without a timer gets it. No list. [design]

### 6.2 Checks before the console [design]

- The host scenario `cd_burst(false)` (`tests/test_toy_cdda_card.inc`) says
  today that a no-timer stream "keeps the ladder, and the block is read
  again". Under the switch it must say the block is rebuilt.
- The mutation list (`tests/test_toy_cdda_card_mutations.py`) holds this
  exact change as a mutation to kill ("the fixed wait set for a stream
  without a timer"). Under the switch the mutation becomes the rule, and
  the opposite (the `if(w->mode)` put back) must be caught.
- A no-timer wait must end through `wire_waited` and never arm a timer.
- With the switch off, the reader is `e6a7c70c3103`'s bytes.
- `e6a7c70c3103`'s recipe and checks: the readers' identity
  (`readers.sh`), VGA and `make test-game-vga`, K-UI `70cec325e38a`'s
  production admission, `runtime_package.py verify`, the linked checks,
  and the stage placement of the 426 programs if the stage moves.
- Size [estimate]: the auxiliary shrinks by a few bytes or stays; the front
  page is untouched.

### 6.3 Cost [estimate]

- Implementation and checks from this study: high effort. It does not need
  the strongest model.
- Records and packaging: medium effort.
- One manual-copy ZIP: the CD music reader only, `e6a7c70c3103` in
  `CONTROL/`. K-UI stays `70cec325e38a`.

### 6.4 The console round [design]

Background New, CD music On, Virtual VMU Off. The owner confirms the
Diagnostics first line as always.

1. Monaco GP RS2 On-line (PAL): a race with bunched cars, as long as the
   earlier runs or longer. The question.
2. Monaco Grand Prix (US): intro, a race, back to the menu.
3. POD SpeedZone: the no-timer control that plays well today. It must not
   get worse.
4. KOF Dream Match 1999: the timer control. Expected unchanged.

| In the report | Today (On-line) | A acts as the model says |
|---|---|---|
| Re-reads a second | 3.9 to 4.8 | under 1 |
| Overruns per re-read | 5.5 | 20 and more |
| Blocks rebuilt | 6.7% | about 7.5% to 9% |
| Rings run dry a minute | 4.6 to 9.5 | none, or one or two |
| Streams "without one" | all | all (the rule needs no timer) |

Reading the result:

| The report shows | It means | Then |
|---|---|---|
| Re-reads and dry rings down | A works | A is the baseline |
| Re-reads down, dry rings not; heartbeats with no block up | The burst follows the heartbeat: A starves (section 4) | Back to `e6a7c70c3103`; B is the next study |
| Re-reads as today, overruns per re-read as today | The rule did not act | Read the timer rows; no new rule |
| Re-reads down to about 3 a second, not lower | Another kind of loss, as Toy Commander kept under Test 101 | Dry rings should still fall; the mending steps are the owner's later decision |
| POD worse | Its load is in a starving row | Back to `e6a7c70c3103` |

## 7. Not established

- **Nothing of A or B is built or measured.** The model is the only
  support. It assumes the game's load shape; it was fitted to one game.
- **Why the console runs dry more often than the model at the same
  re-read rate.** Clustering in busy scenes is the inference. The report
  has no time line.
- **What Monaco's sound commands look like.** Their timing against the
  heartbeat was not read from the programs. If a burst falls within 1.5 ms
  behind each heartbeat, A starves there.
- **How often a race's GD calls visit the reader.** They can end A's wait
  sooner. Not reported.
- **Which share of re-read blocks has exactly two lost bytes.** Not
  reported.
- **Whether a deselected card ignores 32,768 clocks**, and whether the
  serial port receives into a fixed address as B needs. Untried.
- **Whether the Dreamcast's SH4 RTC runs.** Not checked.
- **How many CD music titles have no spare timer.** Known: POD SpeedZone,
  Monaco GP (US), On-line; 17701D most likely, as it holds the same engine
  [inference]. No corpus count was run;
  A applies to every such title and does not depend on the number.
- **17701D on the console**, the Doraemon start-again, and why play felt
  better in the Monaco games: still open from the
  [delivery](cdda-sci-route-rebind-round-1-delivery.md).
- **The earlier On-line rates** are from `2169b7ca8619`. On-line takes no
  re-bind, so they are taken as comparable. [inference]
