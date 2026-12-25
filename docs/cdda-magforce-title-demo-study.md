<!-- SPDX-License-Identifier: GPL-3.0-only -->
# MagForce Racing: why "press start" goes to the demo at once

A study, 11 December 2026 (CST). Documentation only. No reader or K-UI
was built, no source file was changed, and nothing ran on a console.
Evidence, scripts and outputs:
[evidence/cdda-magforce-title-demo-2026-12-12/](evidence/cdda-magforce-title-demo-2026-12-12/README.md).

Tags:
- [program]: read from the two game programs (E `T40207D-50`, US
  `T40208N`). "Model" marks the program's own clock routine run in the
  repository's SH-4 interpreter against a model of the timer.
- [code]: K-UI, KallistiOS or reader source, or the linked modules.
- [record]: a repository document.
- [console]: the owner's run of 11 December 2026 (K-UI `70cec325e38a`)
  and its report.
- [inference]: reasoning from the above.
- [general knowledge]: a hardware fact not read from any file here.

## Result

- **What the screen waits on.** "Press start" waits on one thing: the
  game's own millisecond clock. When the clock shows more than 60,000 ms
  since the screen appeared, the game takes the demo. Start takes the menu
  instead. Nothing else ends the screen. [program]
- **The clock.** It counts the CPU timer TMU2. It reads
  `FFFFFFFF - TCNT2` and expects the counter to wrap from 0 to FFFFFFFF.
  The game never sets TMU2's reload register, TCOR2. [program]
- **Who sets TCOR2.** K-UI's KallistiOS sets TCOR2 to `00BE41F0`, one
  second, for its own uptime count. Its shutdown leaves that value in
  place. No reader writes it in these runs. [code, console]
- **What follows.** In the game TMU2 reloads `00BE41F0` once a second.
  At each reload the game's clock jumps forward by about 342,600 ms (5.7
  minutes). The first jump after "press start" appears passes the
  60,000 ms test. The model takes the demo branch 0.07 to 1.00 s after the
  screen appears. [program, model]
- **Not a CD music fault.** The cause is the state K-UI hands over. It is
  the same under every reader, with CD music On or Off, E or US. That
  matches the console. [code, console]
- **How firm.** The cause is established from the program and the code,
  and it fits every console fact. The console has not yet shown two
  things: TCOR2's value inside the game, and how long the screen
  actually lasts. [inference]
- **A reader fix is possible.** The reader stage sets TCOR2 and TCNT2 to
  FFFFFFFF, their reset value, before bootstrap 2. That is about four
  instructions. It is shared stage code, so every reader module changes.
  It works with CD music Off only if every reader carries it. See
  [Can a reader change fix it?](#can-a-reader-change-fix-it)

## The title screen's state machine

E and US run the same routine. Only the addresses differ, plus two
register choices. The constants, the states and the clock are the same.
`title_facts.txt` checks every instruction below in both programs. Every
check matched. [program]

| Step | E | US | What it does |
|---|---|---|---|
| Entry | `8C05A99C` | `8C05A6F8` | `r9` = the address of the caller's flag byte (E `8C05A9AA`) |
| Flag cleared | `8C05A9C0` | `8C05A714` | E stores `r2`, US `r0`; both store 0 |
| Start time | `8C05A9EA` | `8C05A73E` | start = clock() |
| Each frame | `8C05A9F6` | `8C05A74A` | now = clock() |
| State 0, fade in | `8C05AA2A`, `8C05AA2C` | `8C05A77E`, `8C05A780` | stays while `600 > now - start` (signed); then state 1 (E `8C05AA42`) |
| State 1, demo test | `8C05AA44`..`8C05AA48` | `8C05A798`..`8C05A79C` | `now - start > 60000` (signed), and `r9` not 0: prints "Goto DemoMode from Titlescreen!", state 2, flag = FF (E `8C05AA66`, US `8C05A7BA`), start = clock() |
| State 1, Start | `8C05AA6C`..`8C05AA7E` | `8C05A7C0`..`8C05A7D2` | ports 0 to 3 through the pad reader (E `8C0175D0`, US `8C0174FC`); bit `0x10` of the record's word at +28 is Start: state 2, flag left 0 |
| State 2, fade out | `8C05AAB6` | `8C05A80A` | after 600 ms on the same clock, state 3 is set here |
| Loop end | `8C05AAE4` | `8C05A838` | the loop leaves only in state 3 |

- **The caller.** It is the front-end routine at E `8C033768`.
  [program]
  - It clears a flag byte on its stack (E `8C033778`, US `8C0334C0`).
  - It calls the title with `r5` pointing at that byte (E `8C0337C4`,
    US `8C03350C`).
  - Flag set: it goes straight to the routine that the menu path calls
    after the menu (E `8C030EE8`, US `8C030B4C`). With the flag set, that
    is the demo. What that routine does inside was not traced.
  - Flag 0: it calls the menu first (E `8C03BBAC`, US `8C03B90C`).
- **Only one store sets the flag.** In the loop, `r12` (the state) is
  written at four places only, and the flag only at E `8C05AA66`.
  [program]
  - `r9`, `r12` and `r14` are callee-saved under the SH C convention,
    so the routines the loop calls hand them back unchanged. [inference]
- **Two things in the loop that are not exits.** [program]
  - A global byte at E `8C0BF73C`. When it is set (in states 1 and 2),
    the loop writes FF to `8C0BF73D` and clears it. It touches neither
    the state nor the flag. Who sets it was not traced.
  - The per-frame routine the loop calls (E `8C016E90`). It polls the
    drive status through Audio64's table entry +84 and compares it with
    6, lid open (E `8C016EC2`, `8C016EC8`; US `8C016E0A`, `8C016E10`).
    Its path for 6 does not touch the title's state or flag.
- **The two screens before the title** use the same clock. Each is held
  3,000 ms, or until Start (E `8C033792` passes 3000 to `8C05AC40`; the
  test is `cmp/hi` at E `8C05ACDE`, US `8C05AA2A`). [program]

## Each exit: what the game reads, and which value keeps the screen

| Exit | What it calls and reads | Keeps the screen | Ends it |
|---|---|---|---|
| To the demo | The millisecond clock (E `8C0171B4`, US `8C0170E0`), which reads TCNT2 through E `8C078914` (US `8C078390`) | `now - start` at most 60,000 | `now - start` above 60,000: flag FF, the demo |
| To the menu | The pad reader on ports 0 to 3. The word at +28 gets bit `0x10` from bit `0x08` (Start) of the Katana peripheral's "on" word (E `8C017680`..`8C01768C`) | No Start on any port | Start on any port: flag 0, the menu |
| Fade in, fade out | The same clock, 600 ms each | | |

The candidate classes:
- **CD track state: ruled out.** [program]
  - The title routine calls no CD routine.
  - StartCD (E `8C017BEC`) is loaded only at E `8C031B7A`, `8C032C46`,
    `8C032DF2` and `8C03BDC8`.
  - StopCD (E `8C017BBC`) is loaded only at E `8C031B6E`, `8C033640` and
    `8C03BDD8`.
  - The drive poll's lid-open path does not reach the flag.
- **Frame or hardware timer: ruled in.** The millisecond clock on TMU2.
  The title counts no frames. [program]
- **Controller: ruled out as the cause.** Start leads to the menu. No
  button sets the flag. [program]
- **File or stream read: ruled out.** The loop makes no file call. What
  the routine loads before the loop cannot set the flag, which is
  cleared at entry and set at one place. [program]
- **Something else:** the reload K-UI leaves in TMU2 (next sections). It
  belongs to the timer class.

## The clock and TMU2

- **How the clock counts.** [program]
  - `ms += delta / 12500`, and the remainder is kept for the next call
    (E `8C0171B4`; 12500 at E `8C0171EA`; divide `8C01650C`, remainder
    `8C016658`).
  - 12,500 ticks per millisecond is TMU2 at Pck/4, taken as 12.5 MHz.
  - `delta` is the new reading minus the last, in 32 bits.
  - The reading is `FFFFFFFF - TCNT2` (E `8C078914`..`8C07891C`).
- **The game starts TMU2 once.** [program, model]
  - At start-up, E `8C016ABA`..`8C016AC6` (US `8C016A3E`..`8C016A44`)
    calls the prescaler routine (E `8C0788C0`) with `r4 = 0` (Pck/4),
    then the start routine (E `8C0787F0`).
  - In the model these write only TSTR, TOCR and TCR2. TCR2 changes
    only in its prescaler bits; its other bits are kept. They write
    neither TCOR2 nor TCNT2.
- **The game never sets the reload.** [program]
  - The SDK's count-set routine (E `8C0788FA`, US `8C078376`) would
    write TCOR2 = FFFFFFFF and TCNT2. Neither program refers to it.
  - The stop, interrupt set-up and interrupt-off routines have no
    reference either.
  - IP.BIN holds its own copy below `8C00B000`: prescaler `8C00A064`,
    count set `8C00A0A6`, count read `8C00A0C0`. None has a reference.
    IP.BIN's TMU0 set-up (`8C009DEC`) has one, at `8C008454`.
  - K-UI's stage enters bootstrap 2 at `8C00E000`
    (`src/loader/retail_stage.S:244`,
    `include/kui/retail_loader_layout.h:29`). That is past all of
    IP.BIN's timer code. [code]
- **So the clock is right only with TCOR2 = FFFFFFFF.** [inference]
  - Then the reading wraps from FFFFFFFF to 0. That is a step of one
    tick.
  - With any smaller reload, each underflow adds `2^32 - (TCOR2 + 1)`
    ticks.
  - With `00BE41F0` that is 4,282,498,575 ticks, 342,599.9 ms.

## Who sets TCOR2 before the game

- **KallistiOS.** The pinned commit is `fcfa7d869471`
  (`toolchain-checkpoint/manifest.json:4`). The file is
  `.deps/kos/kernel/arch/dreamcast/kernel/timer.c`. [code]
  - `timer_ms_enable` (193-199) calls `timer_prime(TMU2, 1, 1)`: one
    underflow, and one interrupt, a second.
  - The count is `TIMER_PCK / 4` = 12,468,720 = `00BE41F0` (lines 72,
    101).
  - `timer_prime_apply` (80-95) writes it to TCNT2 and TCOR2 (83, 84). It
    also sets UNIE (90).
  - `timer_shutdown` (348-357) writes TSTR = 0 and clears the timers'
    interrupt levels. It leaves TCOR2, TCNT2 and TCR2 as they are.
- **K-UI `70cec325e38a`'s runtime holds the same.** [code]
  - It writes TCNT2 at `8C1F906A`, with `00BE41F0`, and TCOR2 at
    `8C1F906C`. The source writes both from one count (`timer.c:83-84`).
  - That is the runtime's only write to TCOR2.
  - Its shutdown routine writes TSTR = 0 at `8C1F9106`.
  - All three are in `tmu_refs.txt`.
- **Records.** [record]
  - `src/dreamcast/sci_async_probe.c:34-36` calls TMU2 "KallistiOS's
    uptime counter ... reloading from TCOR2 once a second".
  - `docs/HANDOFF.md:895-899` records that one-second period on the
    console.
- **The readers.** [code]
  - **The stage.** Its hand-over primes the CPU registers only
    (`src/loader/retail_stage.S:152-154`, `201-223`). It writes no timer.
    The physical module, which embeds the stage, names no timer register
    at all.
  - **The CD music reader `4cb9553b3834`.** It writes only the registers
    of the timer it takes, through `timer_reg` (for example
    `src/loader/toy_wire_stream.c:201-207`).
    - `timer_choose` (754-790) looks at TMU2 first. It bars a timer that
      runs, has UNIE set, has an interrupt level or has lost its default
      entry (771).
    - The report says it took TMU1 and barred TMU2. [console]
  - **The New dual reader `f8807cb16561`.** No write to any timer
    register.
  - **Standard.** The physical reader `f8807cb16561` names no timer
    register. The VMU-On reader `9e3295bcfaec` holds four compare
    constants and makes no access.
  - **Other sources.** None of the other reader sources that write
    TCOR2 or TCNT2 applies here:
    - the CE VMU stage clock (`src/loader/vc2_ce_vmu_stage_clock.c:36`,
      `50`) puts the values it found back, and only the CE VMU recipes
      link it;
    - the SD bench (`src/loader/retail_sd_bench.c:105-107`) is a bench
      stage;
    - the CD music reader's own timer arming is covered above.
- **The console.** The CD music reader's report records the timers at
  the session's first stream start (`report-decoded.txt:160-162`,
  recorded by `toy_wire_stream.c:782-789`). [console]
  - TMU2's control was `0120`, which is UNIE and UNF.
  - UNIE is KallistiOS's bit. The game's reachable code never sets it.
    [program]
  - So K-UI's TMU2 set-up reached the game. TCOR2 itself is not in the
    report.

## What the clock does with K-UI's reload (the model)

`clock_model.py` runs the game's own clock routine, and the divide
routines it calls, in `tests/sh4_mini.py`, against a model of TMU2. E and
US give the same numbers. [program, model]

| TCOR2 | Clock across one underflow | Demo branch after the screen appears | Faded out |
|---|---|---|---|
| `FFFFFFFF` (reset value) | +16 ms (one frame) | 60.17 s | 60.78 s |
| `00BE41F0` (K-UI's) | +342,616 ms | 0.07 to 1.00 s: at the first underflow | 0.68 to 1.62 s |

- With K-UI's reload, Start can reach the menu only in a short window
  (rows 3 to 5 of `clock_model.txt`). [inference]
  - The window runs from the end of the fade-in (0.6 s) to the next
    underflow.
  - So it is 0 to 0.4 s long.

## What each reader answers

None of these answers enters the title's exit except the TMU2 count.
Every reader leaves that count to the hardware, with K-UI's reload.
[program, code]

| The game asks | CD music reader `4cb9553b3834` | New dual `f8807cb16561` | Standard: physical `f8807cb16561`, VMU On `9e3295bcfaec` |
|---|---|---|---|
| TMU2 count (the clock) | The hardware counter. Not written: TMU2 is barred (`toy_wire_stream.c:771`), TMU1 taken [console] | The hardware counter. No timer write (`tmu_refs.txt`) | The hardware counter. No timer access (`tmu_refs.txt`) |
| TCOR2 | `00BE41F0`, as K-UI left it | the same | the same |
| CD PLAY, PAUSE | Plays the track from the card (`src/loader/toy_cdda_player.c`) | Accepted and completed at once, silently (`src/core/retail_gd.c:308-311`, `include/kui/retail_gd.h:313-315`) | the same as dual |
| Drive status (the per-frame poll) | 3 while playing, 1 otherwise (`toy_cdda_player.c:402`; 3 also at 365) | 1 after a reset, a read or a seek, 2 after STOP; 6 or 7 only under a session lid control (`retail_gd.c:140-143`, `591`, `636-637`) | the same as dual |
| Position (REQ_STAT, GETSCD) | The play's sector while such a query is pending (`toy_cdda_player.c:341-344`, `403-411`) | From the disc service (not traced) | the same as dual |
| Controller | Not part of the demo exit: Start can only take the menu. How the VMU readers handle the Maple bus was not traced. | the same | the same |

Which modules were read:
- The CD music reader is the delivered file
  (`docs/evidence/cdda-magforce-stack-round-1/package-SHA256SUMS.txt:3`).
- The dual and physical readers are the owner's expected
  `f8807cb16561` files (`docs/startup-fixes-every-reader.md:55`, `58`).
- `9e3295bcfaec` is the expected Standard VMU-On file (line 57).
- Routing follows the same table (lines 54-58):
  - CD music On with New: the CD music reader.
  - CD music Off with New: dual.
  - Standard: physical with VMU Off, `retail-boot.kui` with VMU On.
- The US run's reader was not recorded. Both of its possibilities were
  read.

## What a real console or drive would answer

- **TMU2 and TCOR2.**
  - [general knowledge] After a reset the SH7750's TCOR and TCNT
    registers read FFFFFFFF.
  - [general knowledge] On a real boot the boot ROM runs IP.BIN's own
    code from `8C008300`. [program] That code never writes TMU2 (above).
  - [program] When the game's SDK library sets TMU2 at all, it writes
    TCOR2 = FFFFFFFF (the unreferenced count-set routine). That is the
    value the clock is built for.
  - [inference] What the boot ROM leaves in TMU2 was not examined.
    - A single jump stays under 60 s only with a reload above
      `D34BE87F`.
    - The clock has no jump at all only with `FFFFFFFF`.
    - A console that left a small reload would show the instant demo on
      every boot.
  - [record] No repository document records a direct boot of MagForce.
- **The drive.** [general knowledge] A real drive plays the track and
  reports playing, paused or standby. It reports 6 only with the lid
  open. The title does not read it. [program]
- **The pad.** The same as under K-UI: Start takes the menu. [program]

## How the 5 PLAY, 4 PAUSE and 9 positions in 20.6 s fit

- **What the report says.** [console, record:
  `docs/evidence/cdda-magforce-stack-round-1/console-2026-12-11/report-decoded.txt:135-158`]
  - Slot 002 counted 5 PLAY, 0 PLAY2, 4 PAUSE and 0 RELEASE.
  - At the save the drive was playing, first track 10, repeat byte
    `0F`, generation `05`.
  - 9 positions were answered from the play.
  - There were 20.6 s of music, no ring ran dry, and the first error is
    0000.
- **What the program plays.** [program]
  - StartCD passes (track, track, 15) to Audio64's table entry +92.
    StopCD calls entry +100.
  - The menu path plays track 4 (E `8C03BDC8`) and stops it after
    (`8C03BDD8`).
  - Two routines play `5 + (random & 7)`, tracks 5 to 12, other than the
    current one (E `8C032C46`, `8C032DF2`).
  - One plays the current track again after a stop (E `8C031B6E`,
    `8C031B7A`). One only stops (E `8C033640`).
- **How the counts fit.** [inference]
  - One title, demo, title cycle gives one start and one stop.
  - So five plays and four pauses, with the last still playing, fit
    five demo starts. About 4 s of music each.
  - Track 10 is in the 5 to 12 range. Repeat `0F` is StartCD's 15.
- **Verdict.** The counts fit the owner's account. They neither confirm
  nor contradict the clock cause, because the title's exit never reads
  the drive. [inference]
- **Not traced.** Which GD command each Audio64 entry sends. Which code
  asked the 9 positions. How long each demo was watched.

## Can a reader change fix it?

Yes, in the stage. It is part of the game bootstrap, inside the Games
loading paths AGENTS.md allows.

### A. The stage, in every reader (the reader-side fix)

- **What.** Before the jump into bootstrap 2, write FFFFFFFF to TCOR2
  (`FFD80020`) and to TCNT2 (`FFD80024`). Leave TCR2 and TSTR as found.
- **Where.** In `kui_retail_bootstrap_enter`
  (`src/loader/retail_stage.S:152`), beside the CPU priming (`201-223`).
  Or just before its call at `src/loader/retail_stage.c:1882`.
- **Size.** About four instructions and one literal word, or two
  volatile stores in C.
- **Modules.** Every native reader links this stage
  (`Makefile.dc:633-634`, `Makefile.toy_pilot:355`,
  `Makefile.vmu-toy:211`). So every installed reader module's bytes
  change. `tmu_refs.txt` finds the stage's hand-over in all four modules
  read.
  - The CE readers use the same file (`KUI_RETAIL_CE`). Keep them out
    unless the CE route is studied. Their VMU stage clock handles TMU2
    its own way.
- **CD music Off.** It is fixed only if the dual and Standard readers
  carry the change too. A change in the CD music reader alone fixes E
  with CD music On, nothing else.
- **Why TCR2 stays.** [code]
  - Clearing UNIE would make TMU2 eligible in the CD music reader's
    `timer_choose`, which looks at TMU2 first (`toy_wire_stream.c:771`).
  - That would change the timer every CD music title gets.
  - Writing only TCOR2 and TCNT2 leaves that choice as it is.
- **Risk to other games.** [inference]
  - A game that programs TMU2 itself overwrites both registers, so it
    sees no change.
  - A game that reads TMU2 without programming it gets what a reset
    console gives.
  - No game is known to need K-UI's one-second reload. This was not
    counted across the library: the brief forbids the sweep.
- **Delivery cost.** [record: AGENTS.md]
  - A shared stage change needs an audit of the installed packages and
    GUI routes.
  - The `f8807cb16561` cohort is held unchanged while its console
    baseline is pending.
  - `retail-boot.kui` is admitted only by exact bytes, so a rebuilt one
    needs a K-UI with a new binding
    (`docs/startup-fixes-every-reader.md:57`).
  - So this is a separately requested fix, with its own baseline.
- **A first test.** One CD music reader built with this change alone
  would answer the question on E with CD music On: does the title now
  wait 60 s? That is a build and a console round. It was not done here.

### B. K-UI's hand-over (not a reader)

- K-UI could write the same two registers after its timer shutdown,
  before it starts the reader.
- The size is the same, and it covers every reader and route at once.
- It is a GUI change, so the "One K-UI for every thread" procedure
  applies.
- Whether it falls inside the Games loading paths is the owner's call.

### Not recommended

Resetting all three timers to cold values, TCR and TSTR included. That
changes the CD music reader's timer choice for every CD music title.

### A general lead (not counted)

- Any game whose SDK clock reads a timer without writing its reload
  would see the same jump under K-UI. [inference]
  - Counted since: 23 of the 426 programs read TMU2 like MagForce, 14 of
    them CD music discs ([count](cdda-tmu2-reload-count.md)). [program]
- KallistiOS also programs TMU0 for its scheduler, and K-UI's runtime
  writes TMU1 (`tmu_refs.txt`). [code] Whether any game reads TMU0 or
  TMU1 unprogrammed was not looked at.
- The [Speed Devils result](cdda-speed-devils-5b-result.md) (line 368)
  left this open: "Who set TMU2's interrupt bit, and whether K-UI's
  hand-over clears it". The answer: KallistiOS sets it (`timer.c:90`),
  and the hand-over does not clear it. [code]

## The cheapest console observation (no build)

1. **Time the title.**
   - Set-up: the E disc, as run on 11 December.
   - Film the title for five to ten cycles. A press in the demo brings
     it back each time.
   - Measure from "PRESS START BUTTON" appearing to the fade into the
     demo.
   - Predicted: up to about 1 s, a different time each cycle, faded by
     1.6 s. Never about 60 s.
   - A fixed delay of several seconds, or the same delay on every cycle,
     counts against this reading.
2. **CD music Off.** Run the same on E with CD music Off. Run it on US
   too, saying which reader ran. Predicted: the same.
3. **The two screens before the title.** Predicted: each ends after
   about a second or less, not 3 s. [inference: the same clock; not
   modelled]
4. **Optional: Start.** Press Start the moment "press start" has faded
   in. Predicted: on some cycles it reaches the menu.
5. **Optional: without K-UI.** If the owner can boot the disc without
   K-UI, predicted: the title waits about 60 s.

The owner checks the Diagnostics page's first line before every run.
No photo of it is needed.

## Why the lease is ruled out

- **What a lease does.** [record: `docs/lease-starves-pool.md`]
  - It takes a block at the bottom of the game's SDK heap.
  - A game that later asks for those bytes gets 0, and fails: black,
    frozen or striped, with no reader page.
- **Here the game does not fail. It takes a branch.** [program]
  - The demo exit's only input is the clock compare.
  - The clock keeps its state at fixed addresses (E `8C0BFB74`,
    `8C0BFB78`, `8C0BFB7C`) and reads the timer.
  - Nothing points to these being pool blocks. [inference]
- **The model gives the symptom from the TMU2 reload alone**, with no
  memory pressure. [program, model]
- **The CD-music-Off run does not decide it alone.** The US run shows
  the same result with CD music Off. Its reader was not recorded,
  though, and whether that reader took a lease depends on which one it
  was. The program, not that run, rules the lease out. [inference]

## Not established

- **TCOR2 inside the game was not read on the console.** The report
  holds TMU2's control word, not its reload or count.
- **The title's actual time on the console.** Nobody has timed it.
- **What a real console's boot ROM leaves in TMU2.** The reset value is
  general knowledge; the boot ROM was not examined. No direct boot of
  MagForce is recorded.
- **When the first stream started.** The report shows TMU2 stopped
  (start bits 01) at the CD music reader's first stream start.
  - The game starts TMU2 once (E `8C016AC6`) and never stops it.
  - So that stream began before that call, or during the prescaler
    routine's brief stop. Not traced.
  - The clock did advance at the title, so TMU2 ran by then.
    [inference]
- **Which step left UNF set** in TMU2's control. The clock does not
  read UNF. [program]
- **Other users of the same clock** were not traced: the demo's length,
  race and lap times, and the idle overlay (E 74 words name the clock).
  If they use it, they jump too.
- **The two screens before the title** were not modelled.
- **The music details.** Which GD command each Audio64 entry sends, and
  which code asked the 9 positions.
- **Gaps in the console facts.** The US run's reader and VMU option were
  not recorded. E with CD music Off was implied, not stated. No
  real-drive comparison was made.
- **Scope of the model.** It runs the clock routine only. The title
  rule is replayed from the program's constants at 60 frames a second.
  Its drawing and pad calls were not run.
- **Other games.** The general lead above is not counted.

## Second check, 11 December 2026

The main session checked these claims again, from the E program and the
sources, with its own script and disassembly. Each held.
- The demo test: E `8C05AA44`..`8C05AA66`, 60,000 ms, signed, and the
  flag's store. [program]
- The clock: E `8C0171B4` adds the count's change over 12,500 and keeps
  the remainder. [program]
- The count read: E `8C078914` returns `FFFFFFFF - TCNT2`. [program]
- TCOR2's address is in the program once (E `8C0789A8`). One instruction
  loads it, E `8C078904`, inside the count-set routine. No literal word
  and no branch refers to that routine (E `8C0788FA`). [program]
- The prescaler and start routines (E `8C0788C0`, `8C0787F0`) write TSTR,
  TCR2 and TOCR only. [program]
- KallistiOS: `TIMER_PCK`, `timer_prime_apply`, `timer_ms_enable` and
  `timer_shutdown` read as stated. [code]
- The stage's hand-over writes no timer register
  (`src/loader/retail_stage.S`, `retail_stage.c`). [code]
- `timer_choose` reads a timer's TCOR and TCNT only for the timer it has
  chosen, and only for the report's bits 27 and 28
  (`src/loader/toy_wire_stream.c`). So setting TCOR2 and TCNT2 does not
  change which timer the CD music reader takes. [code]

Not checked again: the US program's addresses, IP.BIN, the model run,
and the linked modules' references in `tmu_refs.txt`.
