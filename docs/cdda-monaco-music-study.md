<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Study: the two Monaco results with CD music reader 2169b7ca8619

Written 11 December 2026. This is a read-only study. No reader or K-UI was
built. No code was changed and no console test was requested. The inputs are
the 11 December round's console report
(`docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/`), K-UI's source at
this branch, and the owner's two Monaco programs. The programs stay outside
the repository. Only addresses and a few short instruction excerpts appear
here. Scripts and their outputs are in
[evidence/cdda-monaco-music-2026-12-11](evidence/cdda-monaco-music-2026-12-11/README.md).

The setup in both results: CD music On, Background New, VMU Off, reader
2169b7ca8619 (Test 105).

How each statement is known:
- **[program]**: read in the owner's startup program (`1ST_READ.BIN`).
- **[code]**: read in K-UI's source.
- **[record]**: read in a repository document.
- **[console]**: the owner's report or notes from the console.
- **[count]**: a figure in the console report, or arithmetic on one.
- **[inference]**: inferred from the above.
- **[estimate]**: a rough cost or risk judgement.

## Finding

There are two causes, one for each game.

**Monaco Grand Prix (US, 17701N, slot 005) is silent because the game wipes
the reader's interrupt route.**
- The game sets up its system twice: once at power-on, and again after the
  intro movies. [program]
- Each set-up runs the SDK's hardware initializer. The initializer writes the
  SDK default handler into every interrupt slot, the two serial slots
  included. [program]
- K-UI binds its serial callback only once, at the first set-up's heap hook.
  The second set-up overwrites it, and nothing binds it again. [program, code]
- From then on, every attempt to begin the music's card stream is declined:
  2337 declines in 2340 heartbeats, with error 0. [count, code]
- The reader never falls back to programmed reads once the drive is at the
  track. The ring receives three blocks and never has enough to start, so
  the output stays in "priming". [code, count]
- Confidence is high. The call chain is static and complete. The console
  counts match it, including 19 read-ahead streams that began while the
  route still worked. [program, count, inference]

**Monaco Grand Prix Racing Simulation 2 On-line (PAL, slots 003 and 008)
skips because the reader has no spare timer there.**
- The game's engine runs TMU1 as its own free-running clock. [program]
- The SDK's TMU2 has its interrupt enabled, as in every title this round.
  [program, count]
- With neither timer free, the reader begins its streams without a timer
  (Test 104's rule). [code]
- Without a timer, Test 101's fixed wait after a cut is skipped. The stream
  keeps Test 100's backing-off wait, which only ends when a call passes by.
  [code]
- Test 100 had the same skips and re-reads: Toy Commander's dry rings and
  re-reads in [the dry-rings study](cdda-dry-rings-study.md). [record, count]
- Confidence is fairly high for the skipping. The link between "no timer"
  and these figures is an inference: no build with a timer was run on this
  game.
- **The laggy gameplay is not shown to be the reader's.** The reader's
  heartbeat cost in On-line matches the clean titles'. [count, inference]

**The two Monacos share one engine, but not one cause.**
- Both programs carry Ubi Soft's engine. Its clock routine is the same
  routine in both, and it takes TMU1 in both. [program]
- So Monaco US would also have no spare timer. It never gets that far,
  because its route is lost first. [program, count, inference]
- The route loss belongs to Monaco US alone. On-line sets up its system once.
  [program]

## Evidence: what DCL counts

- `declined` is commented "streams that could not be begun: no interrupt
  route, or no free channel" (`include/kui/toy_cdda_mail.h`). [code]
- It is incremented in two places with the same gate:
  - the audio's `toy_cdda_take_over` (`src/loader/toy_cdda_aux_card.inc`);
  - the read-ahead windows' `toy_wire_take_over`
    (`src/loader/toy_wire_ahead.inc`). [code]
- The gate, in both places:

      C.config.ops->hook();
      if(!r->engine.hooked || r->engine.release.armed!=0x10u ||
         !kui_wire_start(...)) { /* first_error only if hooked && armed */
          ++m->declined; return; }

  [code]
- `hook()` (`src/loader/retail_async.c`) sets `armed` to 0x10 only when
  `sdk_sci_ready()` holds. That needs all of these:
  - the reader's cookie is present;
  - the live VBR is the VBR saved at the bind;
  - both the ERI slot (VBR+0x25C) and the RXI slot (VBR+0x260) still hold
    `kui_retail_sdk_sci_entry`. [code]
- Every failure of `kui_wire_start` sets a nonzero error (channel 1, bus 2,
  start 3; `src/loader/toy_wire_stream.h`). The first error is recorded only
  once the route is armed. [code]
- Monaco US reports DCL 2337 and ERR 0. So every decline was the route not
  being ready, not a missing channel. [count, code]
- The report prints the audio's DCL only. This build reserves windows
  (`TOY_CDDA_RESERVE`) and omits the windows' own lines, so the windows'
  declines are not reported. [code]

## Evidence: why Monaco US stayed in priming

- Slot 005's raw rows (hexadecimal) give: [count]
  - CD C: `BLK 0`, `PIO 3`, `WAIT 3`, `DCL 0x921` (2337), `ERR 0`.
  - Heartbeats: `HB 0x924` (2340).
  - CD W: all 0, so the audio's stream never ran.
  - CD O: `KEY 0`, so there were no key-ons.
  - Timer rows: `CD T ON 0 OFF 0x13` (19); `CD TF 80000003 200000`.
- `toy_cdda_seek` works like this: [code]
  - When the low reader is not yet paused at the cursor's block, it makes
    one programmed read, feeds the block, and then tries `take_over`.
  - Once the reader is paused at the block, every heartbeat goes straight
    to `take_over`.
  - So a decline that never clears never returns to programmed reads.
- PIO 3 is one block per PLAY request. After that, there was one decline
  per heartbeat. [count, code]
- The output keys on only once the ring holds its priming frames
  (`src/loader/toy_cdda_output.c`). About 1.5 KiB never reaches that, so the
  output stays in "priming". [code, count]
- 19 streams began without a timer, and none were declined errors. These
  can only be read-ahead windows, because the audio's own stream never
  began. [count, inference]
  - They passed the same route gate. So the route was ready at some point
    and lost later. [code, inference]

## Evidence: Monaco US sets up its system twice

Program 752 (`1ST_READ.BIN`, US) is the input; addresses are P1 at
8C010000. The outputs are `refs-752.txt` and `literals-752.txt`.

1. `main` (8C0C5540) calls the system set-up function 8C0CB8A0 twice:
   - with (1, 0) at 8C0C555E, at power-on;
   - with (2, 0) at 8C0C56A6, after the intro and logo movies and before the
     game proper (8C09EC00).

   [program] The call at 8C0C555E:

       8c0c555e  mov.l 0x8c0c55f4,r2   ! 8c0cb8a0
       8c0c5560  mov   #0,r5
       8c0c5562  jsr   @r2
       8c0c5564  mov   #1,r4

   Five more call sites exist: 8C078316 (mode 3), 8C09EE46 (mode 4),
   8C09F24E (mode 4), 8C0C017A (mode 1) and 8C0E4D22 (mode 2). Which of
   these run in a session was not traced. [program]
2. 8C0CB8A0 returns at once only when the mode equals the current mode
   (8C3460AC) and the second argument is 0. Mode 2 after mode 1 goes on.
   [program]
3. The first-time flag at 8C10AE48 starts at 1 in the file. The set-up clears
   it at 8C0CBAA2, at the end of its first run. [program]
   - On its first run, the set-up starts the engine's clock (8C0CD180).
   - On later runs, it calls a shutdown (8C0CD92A) instead.
4. For modes 1, 2, 3 and 4, the set-up then calls `sbInitSystem` (8C0CD730),
   from 8C0CB978/8C0CB98A or 8C0CBA46/8C0CBA58. [program]
   - Which of the two calls runs depends on a stored video value
     (8C20B0C0/8C20B0CC) set on the first run.
   - The paths without a call were not followed.
5. `sbInitSystem` calls the hardware initializer `syHwInit` (8C12825C) at
   8C0CD77A on every run. [program]
   - It calls the heap initializer (8C1150A4) at 8C0CD7A2 only while the
     first-time flag is set.
   - That call is where K-UI's heap hook binds the route
     (`docs/cdda-f1-pool-table.md`, Monaco US row: 8C0CD79A/8C0CD7A2).
     [record]
6. `syHwInit` does three things: [program]
   - It clears ICR/IPRA/IPRB/IPRC.
   - It calls the vector installer 8C13CB94. The installer copies the
     interrupt stubs to VBR+0x100/0x400/0x600 and writes the SDK default
     handler 8C13D07C into every slot for events 0x040 to 0x800. That
     includes ERI (slot VBR+0x25C) and RXI (VBR+0x260).
   - It ends by starting TMU0.
7. So the second set-up puts the default back in the two serial slots.
   `sdk_sci_ready()` fails from then on, and `hook()` leaves the route
   unarmed. [program, code, inference]
8. The reader binds once only. The stage binds at the heap-initializer hook
   (`src/loader/vmu_native_sdk_sci_route_stage.inc`), and nothing in the
   resident re-binds. [code]
9. No other code in the game moves VBR or the serial slots. [program]
   - Every `ldc Rn,VBR` match in `literals-752.txt` lies in data. The
     `ldc.l @r15+,vbr` instructions are the interrupt stubs' save and
     restore.
   - The SDK's chain-add (8C127CEC) is used for events 0x900, 0xA00 and
     0xA60 only.
   - The other slot writers are the timers' slots: TMU1 at 0x244
     (8C114DA6), TMU2 at 0x248 (8C114ECA), and 0x224 (8C121DD4).
10. The report's first timer look agrees. At the first stream start, TSTR is
    03 and TMU1's TCR is 0000. That is the engine clock 8C0CD180 running
    TMU0 and TMU1. It runs only on the first set-up. [count, program]

On-line is different. Program 951 is the input; the output is
`refs-951.txt`. [program]
- `sbInitSystem` (8C110020) has one caller, 8C10CE3C, inside 8C10CE06.
- 8C10CE06 has one caller, `main` at 8C10625E.
- `syHwInit` (8C19EFC0) and its installer (8C1BEC4C) are each loaded once.
- The engine clock (8C10F4A0) is called at 8C10CE32, before `sbInitSystem`.
  This matches the start-up order in
  [cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md). [record]
- So On-line's route is bound once and stays bound. On-line's DCL is 0 in
  both slots. [count]

## Evidence: On-line has no spare timer

- `timer_choose` (`src/loader/toy_wire_stream.c`, Test 104,
  `TOY_WIRE_WHOSE`) looks at TMU2, then TMU1. [code]
  - It skips a timer that is counting, has UNIE set, has an IPRA priority,
    or whose slot no longer holds the default.
  - It marks a skipped timer "not taken again".
  - With none free, the stream still begins, without a timer (`mode` 0).
  - This is not a decline.
- The CD TF row is `80000007 1240000` in both On-line slots. [count]
  - TSTR is 07, so TMU0, TMU1 and TMU2 all run.
  - TMU2's TCR is 0124. UNIE is set.
  - The clean titles show `98000001` (only TMU0 running). Their TMU2 also
    has UNIE set (0020 or 0120), so TMU1 is the timer they used.
- TMU1 in both Monacos is the Ubi engine's clock. [program]
  - The routine at 8C10F4A0 (On-line) and 8C0CD180 (US) is the same code.
  - It sets TOCR=1, runs TMU0 and TMU1 at Pφ/4, and sets TCOR1=TCNT1=-1.
  - The engine reads elapsed time as −1 − TCNT1. TMU1 is counting, so the
    reader skips it.
- TMU2 belongs to the SDK's timer library. [program]
  - Its routines are at 8C114E78–8C114FC0 (US) and 8C117638 on (On-line),
    the same layout 0x27C0 apart.
  - They set the TMU2 slot, UNIE and IPRA priority 0xF.
- With `mode` 0, Test 101's wait does not apply. [code]
  - Test 101's `TOY_CDDA_WAIT` sets the fixed 2048-tick wait (2.62 ms) only
    `if(w->mode)`.
  - Without a timer, `wire_stopped` keeps Test 100's ladder: a cut after a
    run of under 128 bytes waits 64 to 1024 ticks, doubling.
  - `wire_waited` ends a wait only when a call passes by and TMU0 shows the
    time is up.
- The [dry-rings study](cdda-dry-rings-study.md) found that this ladder
  gives the card's supply several restarts in a row, and that runs of
  restarts empty the ring. Test 101's fixed wait removed the dry rings on
  Toy Commander. [record]

The figures, from `slots-output.txt` [count]:

| Slot | Game | Timer: with / without | Read again | Per second | Dry rings | A minute | Programmed reads |
|---|---|---|---|---|---|---|---|
| 000 | KOF Dream Match 1999 | 110 / 0 | 29 in 92.4 s | 0.31 | 0 | 0 | 40.44 ms |
| 001 | Unreal Tournament US | 238 / 0 | 56 in 124.0 s | 0.45 | 0 | 0 | 71.36 ms |
| 003 | Monaco On-line | 0 / 506 | 389 in 88.2 s | 4.41 | 14 | 9.52 | 495.33 ms |
| 004 | PenPen TriIcelon | 43 / 0 | 14 in 65.3 s | 0.21 | 0 | 0 | 23.50 ms |
| 007 | PenPen PAL | 58 / 0 | 30 in 94.5 s | 0.32 | 0 | 0 | 58.95 ms |
| 008 | Monaco On-line | 0 / 300 | 201 in 51.7 s | 3.89 | 4 | 4.64 | 251.46 ms |
| 009 | Unreal Tournament PAL | 459 / 0 | 62 in 148.7 s | 0.42 | 0 | 0 | 80.84 ms |
| 010 | Unreal Tournament US | 468 / 0 | 84 in 175.2 s | 0.48 | 0 | 0 | 107.19 ms |

- On-line re-reads about ten times as often as the titles with a timer.
  [count]
- Its dry rings (9.52 a minute in slot 003) match Test 100's Toy Commander
  (9.70 a minute). Its re-reads are about half Toy Commander's 7.76 a second.
  [count, record]
- Every one of On-line's restarts is a dry ring (14 of 14). None came from
  the clock or a register the game moved. [count]
- Programmed reads take about 1.22 ms a block (495 ms over 404 blocks). This
  is the cost of the re-reads. [count]

## Evidence: the lag is not shown to be the reader's

- The longest heartbeat is 2.97 ms in On-line slot 003. KOF's is also
  2.97 ms. [count]
- The audio's visits: [count]
  - On-line slot 003: 5710 ms in 88.2 s, 0.33 ms a visit.
  - KOF: 5261 ms in 92.4 s, 0.30 ms a visit.
- The extra 450 ms of programmed reads in slot 003 is spread over 88 s,
  about 0.5% of the time. [count, inference]
- The owner did not call KOF laggy. A reader cost this close to KOF's is not
  a likely cause of visible lag. [console, inference]
- Other causes are possible but unchecked: the game's own frame rate, the
  PAL 50 Hz picture, and the network stack On-line carries. [inference]

## Not the cause

- [lease-starves-pool.md](lease-starves-pool.md) does not apply. Neither game
  hung. [console]
- A missing channel or a start failure did not cause Monaco US's declines.
  ERR is 0. [count, code]
- The two games' libraries are not shared. [program]
  - Monaco US uses Shinobi 1.43 (July 1999): syTmr 1.03, syChain 1.35,
    syHw 1.06.
  - On-line uses Shinobi 1.73 (October 2000) and NexGen's network stack.
  - Only the Ubi engine and its sound driver (`MANATEE.DRV`, the same bytes
    in both) are shared.

## Fix directions

Each direction is one behavior change. AGENTS.md asks for one change per
commit with its own console comparison.

### Monaco US: the route lost on a second set-up

**(a) Bind the route again in `hook()` when a re-install is seen.** This is
the recommended direction.
- When the cookie is present and VBR is the saved owner, check the two
  slots. If both hold the saved default (`vector600[13]`), write the callback
  back. [inference]
- A re-install by the SDK writes exactly that default. The bind saved it
  from the slots the same installer had just written. [program, code,
  inference]
- Any other slot value (a game's own handler) stays refused, as now.
- Cost: small. A few instructions in the bounded resident. [estimate]
- Risk: medium. [estimate]
  - The change is shared by every SDK-route title.
  - The write must keep the bind's order (callback, then cookie) and run with
    interrupts blocked.
  - The resident's size bound must hold.
  - The windows and VMU use the same readiness check.
  - The re-bind must not fight a game that chose to take the serial port
    itself. Checking for the saved default answers that.
- It also covers this game's other set-up calls, such as modes 3 and 4 in
  game. [program, inference]

**(b) A per-title rule for 17701N.**
- AGENTS.md asks for no new title-specific opt-ins. The mechanism (an SDK
  re-init after the movies) is not peculiar to this title. [record,
  inference]
- Not recommended.

**(c) Shelve Monaco US with CD music.**
- Cost: none. The game plays silently.

### On-line: no spare timer

**(a) A fixed wait without a timer.**
- After a cut, keep the stream stopped for 2.62 ms by TMU0, checked within
  the heartbeat or visit, the way Test 101's timer does.
- Cost: medium. It changes the shared wire stream's no-timer path. It needs
  its own spec and a check against the dry-rings model. [estimate]
- Risk: medium. [estimate]
  - The wait can only end when K-UI runs. Its exactness depends on how often
    calls pass by.
  - That is why Test 100's ladder had this problem.

**(b) Share the game's TMU1.**
- Not viable. The engine reads TMU1 as its clock. [program]

**(c) Take TMU2 when only UNIE stands in the way.**
- Risk: high. The SDK's timer library uses TMU2's interrupt. [program,
  estimate]

**(d) Shelve On-line with CD music.**
- The music still plays, with 5 to 10 short skips a minute.

## Recommended next step

1. **Write a spec for direction (a) for Monaco US: the route re-bind.**
   - This is a design decision for a route that every SDK-route title
     shares.
   - By the owner's standing rule, design decisions that can cost console
     rounds call for the strongest model at max effort. That step would run
     on Fable and use the owner's Fable usage. It needs the owner's go-ahead
     first.
   - Without that go-ahead: Opus at max effort. The mechanism is already
     pinned down here.
   - No diagnostic build is needed first. The 19 window streams already show
     the route was ready and then lost. The fix's own console run answers
     the remaining question. [inference]
2. **Implement from the spec: Opus, high effort.**
3. **Records and the console request: Opus, medium effort.**
   - The console comparison is Monaco US slot 005 against this round.
   - It also needs two clean titles for no-change.
4. **Then, separately, the On-line no-timer wait (direction (a)).**
   - Do it only after Monaco US's result, per the one-change rule.
   - It needs a study and spec first. Opus at high effort can do it.
   - If the owner wants the dry-rings model re-fitted for the no-timer case,
     that is a further study step. Ask first.

## Not established

- **Which readiness term failed on the console.** The report does not split
  `sdk_sci_ready()` into its terms. The program says it is the two slots.
  This is not measured.
- **When the 19 window streams ran.** They are presumed to have run during
  the intro movies, before the second set-up. The report has no timestamps
  for them. The windows' own declines are not reported in this build.
- **Which of the set-up's other call sites run in a session**, and which
  branch the video value at 8C20B0C0 takes. The branches with no
  `sbInitSystem` call were not followed.
- **That On-line's skips come from the missing timer alone.** No build with
  a timer, or with a no-timer fixed wait, was run on On-line. On-line's own
  sound traffic may also raise the cut rate.
- **The cause of On-line's laggy gameplay.** No measurement of the game's
  frame rate, with or without the reader, was made.
- **Whether Monaco US would also skip once its route is fixed.** It has no
  spare timer either, so it is likely. [inference]
- **That no other title reinstalls the SDK vectors after the heap hook.**
  Only the two Monaco programs were read.
- None of the fix directions has been built or measured.
