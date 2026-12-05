# Test 104 (spec): whose the timer is

Status: **passed on the console, 5 December 2026, on six of the seven
regression games: the measured baseline.** No difference reported; seven
reports from build `1693ca28a8cd` with no ring run dry, no play refused or
lost, no first error, no timer let go, no wait ended by the clock, and
rates inside Test 103's
([reading](evidence/cdda-background-test-104/console-2026-12-05/rates.txt)).
Six games leave TMU1 free and the reader used it for every stream; POD
SpeedZone leaves neither spare timer free, so its music has run without a
timer all along. Toy Commander was not run. Nasubi no Heya is slow and
locks up with CD music On and Off alike: not the timer, not the music;
parked. `CONTROL/` was not needed. Build `1693ca28a8cd`, module-only, against K-UI `8e1161da2808`;
`CONTROL/` is Test 103's delivered file. The spec below was written first,
the same day, with nothing built; it is kept as written, and
[As built](#as-built-5-december-2026) says what the build measured and
where it departs from the spec's wording. It is the timer rule of
[the coverage plan](cdda-coverage-plan.md) (1c, step 7) for the CD music
reader at
`KUI/apps/games/retail-native-cdda.kui` and the installed K-UI
`8e1161da2808`. The measured baseline is Test 103 (`f32be88a41f8`), which
made the room this rule needs ([spec and result](cdda-background-test-103.md)).

The owner, 5 December 2026: "Work on the written spec now."

Labels: [build] measured in Test 103's delivered files, [code] read in the
source, [record] taken from an earlier record, [manual] from the
processor's hardware manual, [inference] reasoned and not yet measured.

## Short answer

After a lost byte the reader lets the card rest for a moment (a *wait*) and
then reads on. Where the game leaves one of the console's two spare timers
(TMU1, TMU2) untouched, the reader borrows it to end each wait on time.
Today it treats a borrowed timer as its own for as long as one stretch of
reading (a *stream*) lasts. A game that uses the same timer in the meantime
can find it rewritten, or stopped, and a wait of the reader's can then last
without end. No game is known to do this; the plan asks for the rule before
the reader meets every CD music game.

The round is two source commits and one module-only delivery.

1. **The rule** (the one behaviour change, switch `TOY_WIRE_WHOSE`):
   - **Idle as found.** Between waits the timer holds exactly what the game
     left in it. The reader's own values are in it only while a wait runs:
     2.6 ms at a time for the music, 0.2% to 7% of the playing time in
     the regression games.
   - **A look before every write.** Before the reader arms, answers, stops
     or gives back the timer, it reads the timer and compares it with what
     it left there. If the game has touched it, the reader writes nothing
     the game wrote, gives the timer up, and does not borrow that timer
     again until the game is launched anew.
   - **A clock behind the wait.** A wait under a timer that does not end in
     twice its time is ended by the game's clock.
   - **The game's interrupt table is asked for again** before each use.
2. **The report**: `TEST 104` and two rows. They say, for the first time,
   whether the streams had a timer, which one, whether one was given up,
   why and what it held then, and what both spare timers looked like at
   the session's first stream. No change in what a game gets.

Reading the code and the manual for this spec found six things the plan
did not have:

- **The plan asked for a register check and a clock.** The register check
  sees a taken timer at the next look, sooner than a clock can. The clock
  stays as the last resort for the one case the registers cannot show.
- **Putting the timer back after every wait closes two cases without giving
  anything up**: a timer the game set up before a stream and starts during
  it, and a game that only reads a timer it never started.
- **A give-up must be remembered for the session.** A stream forgets
  everything at its next start, and the music begins many streams. The
  memory goes beside the kept counters and is shared by both users of the
  stream, the game's read-ahead and the music.
- **The order of two reads matters**: the count before the control.
  The other way round, a timer of the reader's own would now and then look
  like one the game wrote, and be given up for nothing: about once an hour
  in Toy Commander, far less often elsewhere [inference].
- **The rule compares with what the reader read back, not with fixed
  numbers.** How the console's timer registers read back cannot be tried
  on the computer; a rule built on fixed numbers could give the timer up
  in every game if one of them read back differently.
- **Today's report does not say whether the music's stream has a timer at
  all.** Every statement below about how often the timer is the reader's
  holds "if it has one". The new rows settle it per game.

What the console can and cannot show: the seven regression games must come
out as Test 103, and the new rows are read for each. The give-up paths
themselves run on the computer's model only: they need a game that touches
a borrowed timer, and none is known.

## As built (5 December 2026)

Three source commits, one commit of checks only, and one module-only
delivery. Nothing here is a
console result. Evidence: `docs/evidence/cdda-background-test-104/`
(`host-tests.txt` first).

| | Commit | File in the ZIP | Bytes | CRC32 | SHA-256 |
|---|---|---|---:|---|---|
| Test 104 | `1693ca28a8cd` | `KUI/apps/games/retail-native-cdda.kui` | 353,068 | `0BBC8915` | `b2e4db4a...` |
| Test 103, unchanged | `f32be88a41f8` | `CONTROL/KUI/apps/games/retail-native-cdda.kui` | 353,292 | `5283B16D` | `24464753...` |

The CRC32 is the one K-UI's Diagnostics shows (the payload's). Delivered as
`KUI-CD-Music-Reader-Test-104-04DEC2026-2138-CST-1693ca2.zip` (421,568 bytes, SHA-256 `d19e27f7db82e8858d545ab5f8397cc961f319ed8196086c77b423fbd6e41c66`), with a blank report file of
100 slots (ID `65c72f4ff3582fd5360053f8c101e796`). Copies of the module and of the package's
README, inventory and hash list are in the evidence folder.

**The commits**

1. `27ea3895`: the rule, behind `TOY_WIRE_WHOSE`.
2. `6b64d005`: the report (`TEST 104`, the two rows, the tool, the fit
   check). The worker only.
3. `1693ca28`: **not in the spec.** The comparison with Test 103 showed
   that commit 1 had changed the code that receives blocks: the rule's six
   new words stood in the middle of the stream's state, so every field
   behind them had moved and the compiler wrote the receiving routines
   differently. The spec promises that code unchanged. The third commit
   puts the six words behind everything else in the state. The receiving
   routines are then Test 103's, instruction for instruction. Moving them
   exposed a fault the whole-reader test caught at once: a stream's start
   clears the state only up to its logs, and one of the six words (the
   armed control) now lay behind that point, in memory the reader uses for
   other data between two streams. The choice at a stream's start now
   clears it; the model starts every stream over memory filled with other
   bytes, and a mutant that removes the clearing is caught. The delivered
   file is built from this commit and carries its label.
4. `df32f521`: checks only (`tests/`), after the independent read: the
   scenarios and the 13 wrong versions it asked for. No byte of any build
   changes: the module built from this commit at the delivered label is
   the delivered file, byte for byte.

**Room, measured**

| Place | Test 103 free | Expected | Test 104 free |
|---|---:|---:|---:|
| Front page | 4,084 | about 2,700 to 3,200 | 2,600 (the rule is 1,484 bytes) |
| Main code | 15 | more than 15 | about 415: the code (22,356 bytes) and its 12 of constants end 416 bytes below the stack's line, Test 103's 16 |
| Kept block | 36 | 4 | 8 (1,016 of 1,024) |
| Stream's state | 324 | 300 | 300 (1,332 bytes) |
| Private stack | 1.62 times | at least 1.5 | 1.61 times (1,044 deepest, 1,100 with the gate, of 1,776) |
| Worker | 1,728 | about 1,500 | 1,600 |
| Report text | about 279 | about 171 | 181 at the widest (831 of 1,012 places) |

The module is 224 bytes shorter than Test 103's: the auxiliary's image is
384 bytes shorter (the rule's code fills part of the front page, which was
zeros, and 400 bytes left the main code), the worker's 128 longer, and the
fix-up tables 32 longer.

**What the build showed** (each line is a check the spec asked for)

- The switch off, at Test 103's label, in a clean checkout of the
  delivered commit: Test 103's delivered file, byte for byte.
- Beside Test 103 at one label: both low readers, the VMU profile and the
  worker's resident copy equal in every byte. Of the build's 120 compiled
  objects five differ: the stream, the auxiliary's glue, the worker's
  report, and the two that carry the embedded parts. The stage's own code
  is Test 103's.
- The auxiliary by function: the three routines of the rule in the front
  page behind the probe, `timer_release` gone, the six expected stream
  functions changed, the two take-overs and the reset changed (each is
  compiled into its caller: `toy_ahead_pump`, `toy_cdda_fill` and the
  dispatch), ten more glue functions changed by offsets only (departure 9
  below), and the other 58 equal, the whole receiving path among them.
- The fix-up table: 323 to 325 places. The rule's code in the front page
  holds no fixed-up word; six words in the main code name it, each a call
  from a function of the rule's. The built images pass the real loader's
  fix-up run at four places (240,448 checks).
- Commit 2 beside commit 1: the auxiliary, both low readers, the VMU
  profile and the stage's own objects equal in every byte; the worker
  differs in the report's two functions. Commit 1's worker beside Test
  103's: the one length, 772 to 800.
- The model: every scenario the spec lists passes. With the rule and
  without it, over 12 long courses in which no title touches a timer: the
  same 179,994 blocks and the same counters, and the two write logs differ
  only as the spec says (2,443 stream starts without the stop and the
  control; 414,809 wait ends with the put-back; 1,036 stream ends with
  nothing written; 1,407 under an armed wait with the put-back; 416,216
  armings and 9,772 other writes equal).
- The mutation list: 113 of 113 wrong versions of the rule caught, in a
  clean checkout of `df32f521`. 100 of them were written with the rule;
  13 came from the independent read.
- The whole reader's test and the music's card test pass with the switch
  on (468,386,124 and 93,678,284 checks). See departure 10 for what moved
  in the whole reader's counters.
- The report at its widest holds every row and its end mark, by a check
  of its own. The tool reads the new rows, and reads Test 103's console
  reports byte for byte as recorded.
- Linked, on the delivered file: every linked check with both stack
  audits, the VGA checks (64 profiles), the package check, the installed
  K-UI's admission, `check_gui_lines.py --installed-has 72ffad13`. Main
  has not moved from `31279870`.
- One independent read before packaging, of the three source commits
  against this spec: no fault found in the reader's code. It ran tests of
  its own (6,000,000 random looks against a second implementation
  written from the tables alone; 960,000 calls with a made-up game
  changing the timers at random) and reports no disagreement. It found
  13 wrong versions of the code that the scenarios let through. I
  confirmed each (0 of 13 caught), wrote the missing scenarios (13 of 13
  caught), and none of the new scenarios found a fault in the code as
  delivered. Its two observations about behaviour are under "Not
  established, added by the independent read" below.

**Departures from the spec's wording**

1. **The session's memory is seven words, not eight.** The computer's
   test build of the kept block is larger than the console's (two
   pointers of eight bytes) and had room for 28 more bytes, not 32. `with`
   and `without` share one word, `begun`: each half counts to 65,535.
   The report block is 800 bytes (the spec: 804), the kept block 1,016
   (1,020), and the two rows take 100 places (108). `ON` and `OFF` read at
   most `FFFF`.
2. **The third commit**, above. The stream's state is still 1,332 bytes.
3. **`kui_wire_timer` stays in the main code** (60 bytes) and calls the
   look in the front page. It is the routine the table's entry point
   calls; the spec listed it among the routines that move. The put-back
   and the let-go are parts of the look, not routines of their own.
4. **The front page holds 1,484 bytes of the rule**, 84 above the
   expected range. 2,600 are free.
5. **Under an armed wait with the level found at 0**, the level is
   restored and the clock is asked in the same look (the spec's table has
   two rows; a wait could otherwise outlast its clock by one look).
6. **The callback's event stands for the flag only where the timer runs
   with the reader's control and the reload all ones**, as the spec's
   paragraph says in words; the table's row did not carry the condition.
7. **At the stream's end the level goes back before the entry.** At
   arming the first of the five writes is the stop, as before.
8. **With the vector base moved the entry is not read for the judgement**
   (the spec: "not judged"). At the give-back the admitted table's word is
   read, and given back only if it still holds the reader's callback, as
   the spec says.
9. **Ten more functions of the auxiliary differ from Test 103's than the
   spec named.** They read or write fields of the kept block that lie
   behind the report, which is 28 bytes longer. A control build (Test
   103's source with seven unused words at the report's end and nothing
   else) differs from Test 103 in exactly those ten and the three
   take-over callers, and is equal to the delivered build in each of the
   ten, instruction for instruction (`compare-whose.txt`).
10. **In the whole reader's model the clock ends some armed waits.** That
    model's clock moves only when it is read, and its timer runs out when
    the model says so, not by counting. The rule's look reads the clock,
    so in that model the clock reaches twice a wait's length before the
    timer's moment, in every course. The counters of those courses differ
    from Test 103's for that reason (for example 2 answers of the timer
    become 1 in the first course), and the test's check of the session's
    memory allows the count. With the clock's question answered "no"
    without a read, every counter of every course is the rule-off run's,
    and with the test's own 14 added statistics visits taken out as well
    the traffic fold is Test 103's `6c237de7` (`fold-experiment.txt`). On a
    console the clock and the borrowed timer count the same ticks, so the
    flag stands before the clock says twice; the report's count of waits
    ended by the clock says if that ever fails.
11. **The module is 224 bytes shorter than Test 103's.** The spec gave no
    size for it.
12. **The fit check has two cases.** With the verified title's five movie
    rows the widest report leaves three movie rows out whole (one already
    without the new rows, by the same arithmetic). Every CD row and the
    end mark hold. Test 103's console reports carry no movie rows.
13. **A look outside a wait that is not the callback's cannot happen**, so
    the count of callback entries outside a wait has no test of who
    looked.

**Not established, added by the independent read** (by reading; neither
is a departure from the tables, and neither is new with the rule)

- **A game cut between its own two steps.** A game that reads the timer
  start register or the priority register, changes a bit and writes it
  back can be cut by a visit of the reader's between the read and the
  write. Its write then puts back what the reader had changed, and the
  next look reads that as the game's hand: the timer is barred for the
  session, in a game that never uses it. Before the rule the first case
  was a wait without end. It would show in the rows as a timer barred
  with first let-go reason 2 or 5. No game is known to do this.
- **After a let-go in the music's stream**, the rest of that stream's
  waits run the fixed 2.62 ms without a timer: each ends at the first
  visit after its time. No wait without end. What the music does then on
  a console is the open point the spec already lists.

## Baseline [build]

Test 103's delivered file: 353,292 bytes, CRC32 `5283B16D`, SHA-256
`24464753a3a267118d7b4bfad3c925a8c61a73b3ef2bfbc8cfe0d4540669affe`. Its
recipe is in its inventory
(`docs/evidence/cdda-background-test-103/package-INVENTORY.json`).

| Place | Size | In use | Free |
|---|---:|---:|---:|
| Auxiliary, front page (code only) | 4,096 | 12 (the probe) | 4,084 |
| Auxiliary, main code | to the stack at 0x8C427900 | 22,756 and 12 of constants | 15 |
| Auxiliary, private stack | 1,776 usable | 1,040 deepest, 1,096 with the gate | 1.62 times (the check asks 1.5) |
| Kept block in the arena (the report's counters and what goes with them) | 1,024 | 988 | 36 |
| Stream's state in the arena | to the block buffer's line | 1,308 | 324 |
| Worker | | | 1,728 |
| Report text | 1,012 places | about 733 at full width [inference] | about 279 |

The timer's code today, in the main code: `timer_release` 128 bytes,
`kui_wire_timer` 100, `kui_wire_overdue` 80, `wire_fault` 68,
`kui_wire_stop` 332, `kui_wire_service` 596, `kui_wire_start` 808 (it holds
the timer's choice), the table's entry point `kui_toy_wire_timer_callback`
36.

## What the reader does with a timer today [code]

All of it is in `src/loader/toy_wire_stream.c`, shared by the two users of
the stream in this reader: the game's read-ahead window
(`toy_wire_take_over`, `src/loader/toy_wire_ahead.inc`) and the music
(`toy_cdda_take_over`, `src/loader/toy_cdda_aux_card.inc`). Only one of
them has the card at a time; they use one stream state.

- **At a stream's start** (`timer_select`, `kui_wire_start`): TMU2, then
  TMU1, is taken if the game's vector base is the one the launch admitted,
  the timer is stopped, has no underflow interrupt, no priority level, and
  its entry in the game's interrupt table holds the game's default
  callback. The reader keeps the timer's reload, count and control as it
  finds them, puts its callback into the entry, **stops the timer and
  writes its control to 0x0002**, and sets priority level 1.
- **At a wait** (`wire_stopped`): if the entry still holds the reader's
  callback and the timer is stopped, it is armed: reload all ones, count
  the wait's length, control 0x0022 (underflow interrupt, 781,250 ticks a
  second), started. Nothing else of it is looked at.
- **At the wait's end** (`kui_wire_timer`, from the timer's interrupt or
  from any look that finds the flag set): stopped, control 0x0002. Reload
  and count stay as the wait left them.
- **Under a wait** (`kui_wire_service`): a look tests the entry, then the
  flag. A wait whose timer never underflows has no other end.
- **At the stream's end, a fault, or when the entry or the start bit shows
  the game has the timer** (`timer_release`): the three registers are
  written back as found if the reader was the last to start or stop the
  timer; the entry and the level go back if they are still the reader's.
- **The vector base** is asked once, at the stream's start.

Every look runs inside a visit of the auxiliary, with interrupts blocked
(`src/loader/native_readahead_aux_entry.S`, SR mask 0x100000F0). The game
cannot come between a look and the write behind it. The timer itself keeps
counting.

**How long the timer is the reader's** [record: Test 103's overruns a
second times 2.62 ms; it holds if the music's stream has its timer]:

| Game | Share of the playing time under an armed wait |
|---|---:|
| POD SpeedZone (two sessions) | 0.45%, 0.54% |
| ChuChu Rocket | 0.89% |
| Toy Commander (two sessions) | 7.0%, 4.8% |
| King of Fighters DM 1999 | 0.41% |
| Mr. Driller | 0.17% |
| Tetsuman | 0.67% |
| Sega GT | 0.25% |

Today the timer holds the reader's values for the whole stream instead:
most of the time music plays.

## What can go wrong today [record]

[Test 81's record](toy-wire-stream-test-81.md) lists it (Known limits 2 to
5, 7, 8; its review's first finding). A game that drives a spare timer by
its registers alone, with no handler in its table, and leaves it stopped
between uses:

- set up before a stream and started during it: it starts with the
  reader's reload and clock in it;
- set up during a stream and left stopped: written over at the reader's
  next wait or at the stream's end;
- started and stopped between two waits: armed by the next wait;
- started anew under an armed wait: the wait has no end, and the stop that
  ends the stream stops the game's timer;
- only read, never started: it reads the reader's counts.

And: the vector base is not asked again after a stream's start; a wait
with a timer has no clock behind it; the report says which timer the last
window stream took, not whether a stream gave one up, and nothing for the
music's stream.

Test 81: "What would see them, the registers compared with what the stream
last left in them and a clock behind an armed wait, does not fit the
auxiliary's remaining 32 bytes. Owed before the reader is anyone's
default." The room is there since Test 103.

## What the processor's manual says [manual]

Hitachi SH7750 hardware manual, timer unit (TMU): the control register's
description and the usage notes 12.5.1 and 12.5.2, read in public copies.

- The underflow flag is cleared by writing 0 to it. Writing 1 does not
  change it. A program cannot set it.
- The flag may be cleared while the timer counts. No other bit of the
  control may be changed while it counts.
- Reload, count and control are written with the timer stopped by its
  start bit.
- Reading the count while it counts gives a correct value.

What follows for the rule: every put-back stops the timer before it writes;
a flag the game left standing cannot be restored once a wait has cleared
it and ended without an underflow.

## The rule

Words used below. **As found:** the timer's reload, count and control as
the reader read them at the stream's start, before it wrote anything.
**Entry:** the timer's place in the game's interrupt table. **Level:** the
timer's interrupt priority (the reader's own is 1). **A look:** the reader
reads, in this order, the vector base, the entry, the timer's start bit,
its reload, **its count, then its control**. **Let go:** the reader stops
using the timer for the rest of the stream; its waits then end as waits
without a timer do, at the first look after their time (unchanged code,
`wire_waited`). **Barred:** not borrowed again in this session, by either
user of the stream.

### Idle as found

- At a stream's start the reader writes nothing of the timer's three
  registers. (Today: stopped, control 0x0002.) It keeps them as found,
  puts its callback into the entry and sets level 1, as today.
- At every wait's end, and whenever it lets the timer go with its own
  values in it, the reader stops the timer and writes back the control,
  the reload and the count ("The put-back", below).
- After each put-back the reader reads the three registers back and keeps
  that picture. The next look compares with the picture, not with what
  the reader meant to write. The same at arming: the control is read back
  once, and "the reader's control" below is that value, with or without
  the underflow flag (0x0022 and 0x0122 by the manual; the tables use
  those numbers for it).

So between waits the timer is stopped and holds what the game left in it.
A game that starts it then gets its own set-up.

Why pictures and not constants: the model on the computer cannot show how
the console's registers read back. If one read back other than written,
a rule that compared with constants would give the timer up in every game
at its first wait. With pictures the rule holds on whatever the registers
return, and two marks in the report say if a read-back ever differed from
what was written.

### A look before every write

**Idle, as left:** stopped, and reload, count and control exactly as in
the picture of the last put-back; before a stream's first wait, as found.
**Armed, as left:** started; reload all ones; the reader's control (0x0022
or 0x0122); count at most the wait's length, or the flag set.

The reader looks before it arms the timer, when its callback is entered,
at every look at an armed wait, at the stream's end and at a fault. The
timer's interrupt and every other look at an armed wait run the same
routine.

**Outside a wait.** Rows are tried from the top.

| The look finds | Reason | The three registers | Entry, level | Barred |
|---|:-:|---|---|:-:|
| The vector base is not the admitted one | 6 | nothing written | the reader's callback, if the admitted table still holds it, back to the default; level 1 back to 0 | no, unless 2 or 3 applies |
| A handler of the game's in the entry | 1 | nothing written | nothing written (as today) | yes |
| The timer runs | 2 | nothing written | callback back to the default; level 1 back to 0 | yes |
| Stopped, but reload, count or control not as left | 3 | nothing written | the same | yes |
| The game's default in the entry (its table was set up anew), registers as left | 7 | nothing written: they are as found | level 1 back to 0 | no |
| The reader's callback was entered, all as left | | nothing written | nothing written: the timer stays the reader's, and the entry is counted | |
| All as left, a wait begins | | armed, as today | | |
| All as left, the stream ends | | nothing written: they are as found | callback back to the default; level 1 back to 0 | |

Reasons 6 and 7 let the timer go without barring it. The registers are
still judged by the rows below them, and what they show can bar it. With
reason 6 the entry is not judged: the admitted table is no longer the one
the game's interrupts go through.

The callback entered outside a wait, with the timer stopped and all as
left, shows no hand of the game's: a timer the game had started would run
(reason 2). Today that entry costs the stream its timer; under the rule it
costs nothing and is counted, so the report shows whether it ever happens.

**Under an armed wait.**

| The look finds | Reason | The three registers | Entry, level | Barred | The wait |
|---|:-:|---|---|:-:|---|
| The vector base is not the admitted one | 6 | by the registers alone: as rows 4 and 5 where they apply, the put-back where the registers are as armed | the reader's callback, if the admitted table still holds it, back to the default; level 1 back to 0 | no, unless 4 or 5 applies | ends by the clock |
| A handler of the game's in the entry | 1 | nothing written | nothing written (as today) | yes | ends by the clock |
| A control that is not 0x0022 or 0x0122 | 4 | nothing written | callback back to the default; level 1 back to 0 | yes | ends by the clock |
| The reader's control, but stopped, or the reload not all ones, or the count above the wait's length with the flag clear | 5 | the put-back, register by register | the same | yes | ends by the clock |
| The game's default in the entry, registers as armed | 7 | the put-back | level 1 back to 0 | no | ends by the clock |
| All as armed, the flag set | | the put-back | | | ended: the reader reads on |
| All as armed, the flag clear, the level 0 | | | level back to 1 (the SDK rewrites the register for its own devices; as today) | | goes on |
| All as armed, the flag clear, the clock says twice the wait's length has passed | | the put-back | | no | ended and counted; the timer stays the reader's |
| All as armed otherwise | | | | | goes on |

At the stream's end or a fault under an armed wait the same look runs, and
where the table lets the wait go on or ends it, the timer is put back and
the entry and the level go back.

**When the reader's callback is entered under an armed wait, the event
stands for the flag.** With the timer running, the reader's control and
the reload all ones, it is the wait's end whatever the flag and the count
say, as today. The game's table calls that callback for this timer's
underflow and for nothing else; whether the SDK's own code has touched the
flag on the way is not known, and the rule does not depend on it.

Why a handler of the game's in the entry means hands off, whatever the
registers hold: a game that installs a handler has taken the timer whole,
and it may well run it in the reader's own mode (underflow interrupt, and
the clock setting the game's own clock has on the profile). The control's
content then says nothing about whose it is. Without a handler a control
with the underflow interrupt on is of no use to a game, so 0x0022 and
0x0122 are taken for the reader's.

Why a moved vector base is answered by the registers: the reader's armed
timer would otherwise underflow into a table the reader knows nothing of,
whose default callback answers no event it does not know (Test 81's limit
4).

### The put-back

Interrupts are blocked throughout, as in every look. The values are the
look's own; nothing is read twice.

1. If the control is not 0x0022 or 0x0122: nothing is written. End.
2. If the timer runs: stop it.
3. Write the control as found, and read it back. The interrupt request
   goes with it before interrupts are let in again.
4. If the reload read all ones: write the reload as found.
5. If the count was the reader's (the flag set, the callback's event, or
   the count at most the wait's length): write the count as found.
6. If the timer ran and the count was not the reader's: start it again.
   The game set a count of its own and started the timer under the wait;
   it runs on with the game's count and the control and reload it expects.
7. Where the timer stays the reader's: read the three registers back.
   That is the picture the next look compares with.

A wait's ordinary end is this procedure with everything the reader's:
stopped, control, reload and count written back, not started, the picture
taken.

**Why the count is read before the control.** The timer counts while the
reader looks. If the control were read first (flag clear) and the timer
underflowed before the count was read, the count would read near all ones
with the flag "clear": the picture of a count the game wrote, reason 5,
and the timer barred for nothing. With the count first, an underflow
between the two reads shows a small count and a set flag: the wait's end.
A host test places the underflow between every two reads of a look.

### The clock behind an armed wait

The game's clock (TMU0) is trusted only on the profile the reader's other
timings already ask (`kui_toy_pilot_clock_profile`: running, reload all
ones, 781,250 ticks a second). On that profile, a wait whose timer is as
armed with its flag clear after twice the wait's length is ended as at any
wait's end, and counted. The timer is not barred: a false alarm costs one
wait. `kui_wire_overdue`, which tells the read-ahead's pacing that a look
is due, says so in the same case.

The registers leave one case to the clock: a game that rewrites the count
under an armed wait with a value no larger than the wait's length. Off the
profile there is no clock behind the wait, as today.

### Barred for the session

- Reasons 1 to 5 bar the timer. So does a timer seen in the game's use at
  any stream's start: running, with an underflow interrupt, with a level,
  or with an entry that is not the default, while the vector base is the
  admitted one. A game that is ever seen to use a spare timer does not
  have it borrowed again until it is launched anew.
- The choice at a stream's start looks at both timers every time and skips
  a barred one. Its four conditions for a free timer are today's.
- Reasons 6 and 7 do not bar: the game has moved its vector base or set
  up its table anew, and a timer that looks free at a later stream's start
  is free.
- The memory is zeroed at the reader's start, once per launch, and at no
  other time. The statistics reset the report's gesture makes
  (`toy_wire_reset(false)`) keeps it.

## Commit 1: the rule (`TOY_WIRE_WHOSE`)

A new switch, `TOY_WIRE_WHOSE=1` (`KUI_TOY_WIRE_WHOSE`). The Makefile
refuses it without `TOY_CDDA_PAGE=1` (its code lies in the front page) and
`TOY_WIRE_TIMER=1`, and with `TOY_WIRE_TICK=1` (that build arms the timer
outside waits). The build's switch stamp names it, as it names every
other. The recipe is Test 103's with the switch added. With the
switch off the source builds Test 103's delivered file byte for byte, and
Main's text stands in the other branch of every `#if`
(`tests/test_toy_test_switches.py`).

**The stream** (`src/loader/toy_wire_stream.c`, `.h`):

- The look, the put-back, the choice at a stream's start, the let-go and
  the timer's interrupt answer, as "The rule" has them.
- `kui_wire_start` takes one more argument, the session's memory. The
  stream's state gets six words: that pointer, the admitted vector base,
  the put-back's picture and the armed control (1,308 to 1,332 bytes).
- `wire_waited` and the wait's ladder are not changed. A wait let go of
  keeps its length.

**The session's memory** (`include/kui/toy_wire_report.h`): a new
`struct kui_wire_timers` of eight words, the last member of
`struct kui_toy_wire_report`. Both `toy_wire_take_over` and
`toy_cdda_take_over` hand it to `kui_wire_start`. `toy_wire_reset(false)`
clears the report up to it.

| Word | Holds |
|---|---|
| `with`, `without` | Streams begun with a timer; without one |
| `state` | Bits 0 to 3: barred timers (bit 1 TMU1, bit 2 TMU2). 4 to 7: timers a stream has had. 8 to 11: the first let-go's reason. 12 to 15: its timer, plus 8 if a wait stood armed. 16 to 23: let-goes, to 255. 24 to 27: waits ended by the clock under a timer, to 15. 28 to 31: entries of the callback outside a wait with all as left, to 15 |
| `lost[3]` | At the first let-go, as the look read them before any write: start bits and the control shifted left by 8; the reload; the count |
| `first[2]` | At the session's first stream start. A: the start bits; the priority register shifted left by 8; bit 24 TMU1's entry is not the default; 25 TMU2's; 26 the vector base was not the admitted one (the entries are then not read); 27 the chosen timer's reload read all ones; 28 its count read all ones; 31 recorded. Two marks for the whole session: 29 a control read back at arming was not 0x0022; 30 a put-back's picture was not as found (the underflow flag aside). B: TMU1's control, and TMU2's shifted left by 16 |

**Where the code goes.** The timer's routines (the look, the put-back, the
choice, the let-go, `kui_wire_timer`) are linked into the front page. The
probe stays the page's first twelve bytes; a check holds its address. The
entry point the game's table calls and the entries the worker and the low
reader call stay in the main code, as Test 103's spec asks. The page is
code only: the rule keeps no data there. Its code is cold, once per wait
and per look, never per byte or per block, which is what Test 103's cache
note asks of code in that page.

### What does not change

- What a game gets while no game touches a borrowed timer: the same
  blocks, the same waits, the same music. The differences are in what the
  timer holds between waits and in what the reader reads before it writes.
- Both low readers and the stage: byte for byte.
- The worker: the report block's length where it handles that block (772
  to 804), and nothing else [inference until built].
- The arena's layout, the lease, the map, every offset another part
  holds.
- A game's handler in the entry under an armed wait: nothing is written,
  as today, and one underflow of the reader's arming can reach that
  handler (Test 81's limit 3, first half).

## Commit 2: the report

`TEST 104`, and two rows behind the music's rows
(`src/loader/toy_suite_report_save.inc`), each a label line and a line of
hexadecimal values:

- `CD T ON OFF ST LS COR CNT`: `with`, `without`, `state`, and the three
  words of `lost`.
- `CD TF A B`: the two words of `first`.

At full width the two rows take 108 places. `tools/toy_cdda_report.py`
reads them and says them in words, and still reads Test 103's reports
without them. The worker only; the auxiliary, both low readers and the
stage are commit 1's byte for byte.

## Test 81's limits after this round

| Limit | After Test 104 |
|---|---|
| 2: set up before a stream, started during it | Closed outside waits: it starts with its own set-up. Under an armed wait, a start by the start bit alone is not seen, and the wait's end stops the timer (stays, for 0.2% to 7% of the time) |
| 2: set up during a stream and left stopped | Closed: seen before the next write; nothing of it is written |
| 2: started and stopped between two waits | Closed, unless the game leaves all three registers exactly as it found them |
| 2: only read | Closed outside waits; under an armed wait it reads the reader's count (stays) |
| 3: taken by a handler under an armed wait | Stays: one underflow can reach the game's handler |
| 3: taken by its registers under an armed wait | Closed where the registers show it: seen at the next look, the wait ends by the clock, only the reader's own values are replaced. A count no larger than the wait's length is taken for the reader's (stays; the clock ends that wait) |
| 3: no clock behind an armed wait | Closed on the clock's profile |
| 4: vector base not asked again | Closed at every look. An underflow that comes between the move and the next look still goes where the game's table sends it (stays) |
| 5: a standing flag is gone after a stream | Smaller: it stands after every wait that ends by its underflow, and is gone after one that is cut short, until the next that underflows |
| 7: a game interrupted between its own steps | Stays. The put-back replaces only values that are the reader's by their content, so the game's later steps find what they expect or write over it |
| 8: the report does not say | Closed by commit 2 |

## Room expected [inference until built]

| Place | Now free | Expected after |
|---|---:|---:|
| Front page | 4,084 | about 2,700 to 3,200 (the rule: 900 to 1,400 bytes) |
| Main code | 15 | more than 15: `timer_release` and `kui_wire_timer` leave it (228 bytes) and the choice leaves `kui_wire_start` |
| Kept block | 36 | 4 (1,020 of 1,024) |
| Stream's state | 324 | 300 |
| Private stack | 1.62 times | at least 1.5 times: the deepest path may grow by 88 bytes at most |
| Worker | 1,728 | about 1,500 after both commits |
| Report text | about 279 | about 171 |

No check is loosened to make any of these fit. If the stack's bound falls
under 1.5 times, the routines are flattened, not the bound. The kept block
has 4 bytes left afterwards: the next round that needs kept memory needs a
plan for it first.

## What the build must show

**The switch off.** Test 103's delivered file, byte for byte, at its label.

**Commit 1 beside Test 103, at one label.**

- Both low readers and the stage equal in every byte. The worker differs
  in the one length.
- The auxiliary function by function: which functions differ, each named
  and expected (`kui_wire_start`, `kui_wire_stop`, `kui_wire_service`,
  `kui_wire_overdue`, `wire_fault`, the timer's routines,
  `toy_wire_take_over`, `toy_cdda_take_over`, `toy_wire_reset`), which page
  each lies in, and that every other function is equal, compared in the
  compiled objects as Test 103's comparison did.
- The probe at the front page's first address; the fix-up table's new
  places all in the new code or pointing to it.
- Room: every row of the table above, measured.

**The model on the computer** (`tests/test_toy_wire_stream.c`, the stream's
source against modelled registers), one scenario each at least:

- the registers as found after every wait and after the stream's end;
  nothing of them written at a stream's start;
- every row of both tables, with what was written, what was not, and the
  bar;
- Test 81's orders: set up before and started during; set up during and
  left stopped; started and stopped between two waits; started anew under
  an armed wait with a control of the game's, with a count alone, and
  stopped alone;
- a game's handler in the entry under a wait: nothing written;
- the vector base moved, outside and under a wait;
- a flag found standing: kept through a wait that underflows;
- the bar across streams of both users and across the statistics reset;
  a timer in the game's use at a start is barred and skipped later;
- the first start's record and the first let-go's record, word for word;
- the callback entered outside a wait with all as left: nothing written,
  the timer kept, the entry counted;
- an underflow placed between every two reads of a look: no let-go;
- the callback entered with the flag already cleared by other code: the
  wait ends, no let-go;
- a control that reads back with another bit set, and a put-back that
  does not read back as written (options of the model): no let-go, the
  mark set;
- the clock's end, on and off the profile, and `kui_wire_overdue` with it.

The existing scenarios pass, with each changed expectation listed in the
commit. The model built with the switch off and on, over the same long
runs in which no game touches the timer: the same blocks and counters, and
a comparison of both write logs in which the timer's writes differ only by
the missing writes at a stream's start and end and the put-back at each
wait's end. The mutation list (`tests/test_toy_wire_stream_mutations.py`)
is extended so that each new comparison, each row's writes and the read
order are each killed by a scenario. The whole auxiliary's test
(`tests/test_toy_wire_integration.c`) and the music's card test pass with
the switch on.

**Commit 2 beside commit 1.** The auxiliary, both low readers and the
stage equal in every byte. The report with every counter at its widest
still holds every row and its end mark, by a check of its own. The tool
reads the new rows and Test 103's reports. (The older report test still
expects Test 95's rows; that gap is not this round's.)

**Linked, on the delivered file.** `toy-wire-linked-check` with both stack
audits; `tools/check_native_test_vga.py` and `make test-game-vga`;
`toy-wire-package-test`; the loader's fix-up run over the built image
(`tests/test_toy_cdda_page_relocate.c`); the installed K-UI's admission of
the module; `python3 tools/check_gui_lines.py --installed-has 72ffad13`;
Main merged first if it has moved from `31279870`. One independent read of
both commits against this spec before packaging. Evidence in
`docs/evidence/cdda-background-test-104/`.

## Package

A manual-copy ZIP, module-only, named
`KUI-CD-Music-Reader-Test-104-<DDMMMYYYY>-<HHMM>-<CST|CDT>-<build>.zip`
with America/Chicago time.

- `KUI/apps/games/retail-native-cdda.kui`: both commits, built from commit
  2 and labelled with it.
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: Test 103's delivered
  file, its exact bytes (hashes under Baseline). It reports TEST 103.
- A blank `KUI/SURVEY/STREAM.TXT`, README.txt, INVENTORY.json with the
  changed and retained files, SHA256SUMS.txt. No KUP, no bank, no user
  data.
- The README tells the owner to confirm first that Diagnostics' first line
  reads K-UI build `8e1161da2808`, and to boot cold from the CD.

## Console test

The decisions it answers: does the reader with the rule leave every
regression game as Test 103 left it, and what do the spare timers look
like in each game?

- The delivered file on the seven regression games: POD SpeedZone, ChuChu
  Rocket, Toy Commander (PAL, a real VMU in A, nine or ten minutes), The
  King of Fighters Dream Match 1999, Mr. Driller, Tetsuman (its VMU in
  before the launch), Sega GT. Three to five minutes each but Toy
  Commander, the report saved in each.
- Virtual VMU Off, Background loading New (X), CD music On: Test 103's
  options.
- **Nasubi no Heya** (T14305M), if it is at hand: once with CD music On
  and once with it Off, with a word on its speed each time, and the report
  saved after the On run. In Test 88 it "ran really badly, was pretty
  slow", with 1.5 s of music played and nothing in the report to say why
  [record]; the plan names a game that runs at the wrong speed with CD
  music On, and not with it Off, as this rule's kind of finding. With CD
  music Off, K-UI starts the game with the installed `f8807cb16561`
  reader, not this file.
- `CONTROL/` only if something differs.

Test 103's numbers for the same games [record]:

| Game | Run dry | Blocks read again /s | Overruns /s | Rebuilt | Seek |
|---|---:|---:|---:|---:|---:|
| POD SpeedZone (two sessions) | 0 | 0.39, 0.49 | 1.73, 2.05 | 6.47%, 6.50% | 0.76%, 0.92% |
| ChuChu Rocket | 0 | 0.36 | 3.40 | 6.83% | 0.83% |
| Toy Commander (two sessions) | 0 | 3.67, 2.41 | 26.89, 18.44 | 9.49%, 8.22% | 6.15%, 4.04% |
| King of Fighters DM 1999 | 0 | 0.29 | 1.55 | 6.47% | 0.59% |
| Mr. Driller | 0 | 0.18 | 0.63 | 6.40% | 0.38% |
| Tetsuman | 0 | 0.20 | 2.54 | 6.85% | 0.42% |
| Sega GT | 0 | 0.26 | 0.97 | 6.46% | 0.52% |

What counts: every game starts and plays as before by ear and at its
speed; no ring runs dry; no play is refused or lost; no first error. The
rates are read beside the table as in Test 103: only a shift in the same
direction in most of the seven, or one beyond Toy Commander's own spread,
is followed up, with `CONTROL/` on two games first. In the new rows: no
timer barred, no let-go, no wait ended by the clock, no entry of the
callback outside a wait, neither read-back mark.

| The owner sees, the report shows | It means | Then |
|---|---|---|
| All seven as Test 103; no timer barred, no let-go | The rule holds where no game touches the timer | Test 104 is the baseline; next by the plan (the EDC rule, the sweep's fixes) |
| A game's rows show no stream with a timer (`ON` 0) | That game leaves no timer free; its music has run without one all along | No fault. The first start's row says which condition fails; it goes into the plan |
| A regression game shows a let-go or a barred timer | That game uses the spare timer; the rows say how and what it held | A diagnosis (strongest model, max): is the game right to have it, and does the music hold without it |
| The rates are clearly worse and no timer is barred | The put-back or the moved code costs more than estimated | `CONTROL/` on two games before anything is concluded |
| A game freezes or runs at the wrong speed with the delivered file and not with `CONTROL/` | The put-back leaves that game's timer other than it expects | `CONTROL/` to go on; a diagnosis from the rows |
| A wait ended by the clock is counted | A timer that looked armed did not underflow in time | A diagnosis from the rows; the game plays on meanwhile |
| An entry of the callback outside a wait is counted, or a read-back mark is set | The console's timer does not behave as the model has it. Nothing is lost by it: the rule was written to hold then | The model is corrected from the rows before the next rule builds on it |
| Nasubi no Heya is slow with CD music On only, and a timer is barred or let go | The borrowed timer was that game's | Its rows say what the game does with it; the rule has then stopped the reader from writing it, and the speed says whether that is enough |
| Nasubi no Heya is slow with CD music On only, and no timer is touched | Not the timer | The slowness stays open under its own diagnosis |
| Nasubi no Heya is slow with CD music Off too | Not the music | Outside this reader's CD music work |

## Not established

- Whether the music's stream has a timer in any game. The rows will say.
- What an untouched spare timer holds, which timer is free in each game,
  and why TMU2 was not free in Toy Commander's runs (Test 81: "not
  recorded"). The first start's row will say.
- That any game touches a spare timer the reader has borrowed. None is
  known.
- The let-go paths on a console. They run on the computer's model only.
- That the timer's registers read back on the console as the manual says.
  The rule compares with what it read back; the two marks say if a
  read-back differed.
- Whether a regression game's own code rewrites a spare timer without
  using it, as a start-up routine that sets all timers might. Today that
  passes unseen. Under the rule it bars the timer and shows in the rows.
- What the music does without a timer on a console, where a timer is
  barred.
- A game that starts its timer by the start bit alone under an armed
  wait, one whose set-up equals the reader's armed values, one that reads
  the timer under an armed wait, one interrupted between its own steps,
  and an underflow between a table's change and the next look: the limits
  in the table above that stay.
- What shifting the main code by the moved routines does to timing. The
  rates table is the check.
- Every size, until built.
- Anything on a console. Nothing was built.

## Left out on purpose

- **A drill build** that plays the game's part on the console (a build of
  the reader that touches its own borrowed timer on purpose) to run the
  let-go paths there. It is a second build and a second console round for
  paths the model covers. On request.
- **A stricter choice at a stream's start** (by the control's other bits,
  the input-capture bits of TMU2, a standing flag). The first start's row
  gives the data first.
- **Arming with the game's own clock setting** in place of the reader's.
- **The shared stream in the other readers.** The FMV reader's plan owes
  the same rule ([plan](fmv-stream-reader-plan.md)); the code is shared and
  the switch can serve it in a round of its own.
- **Bringing the older report test up to date.**

## Scope (AGENTS.md)

Games loading paths only: one reader file, its build and its checks. No
K-UI, menu, updater, startup or branding change; `f8807cb16561` and every
installed reader stay as they are. Two source commits, one behaviour
change (commit 1), one module-only manual-copy delivery against K-UI
`8e1161da2808`, Test 103 as the measured baseline. Evidence and records in
commits of their own. The owner's game programs are read in place for the
linked checks and never copied.

## Effort for each step

| Step | Effort |
|---|---|
| This spec | strongest model, max (done) |
| The two commits and their checks, from this spec | high |
| The independent read before packaging | high |
| Packaging, the record, the delivery | medium |
| Reading the console result | medium if all seven are as Test 103 and no timer is barred; strongest model, max for a diagnosis if anything differs |
| Ultracode | off throughout |
