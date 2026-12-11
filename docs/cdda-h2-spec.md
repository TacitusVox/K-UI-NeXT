<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music reader: H1 readiness, and fix H2 for the whole start again (study and spec)

Status: **study and spec, 8 December 2026. Documentation only: nothing is
built and nothing was run on a console. H2's builds wait for H1's console
result.**

**Update, 9 December 2026:** H2-A ran on the console
([result](cdda-h2a-result.md)). Boku Doraemon and Rayblade played with no
page; whether either started again is not yet known. Section 2.4 is
corrected: Sengoku Turb F.I.D's dispatcher start is the first step of a
hand-over. It loads `loader_<n>.bin` to `8CE00000`, shuts down and jumps
there, and its soft reset calls `loader_1st`. The disc is one of several
programs, and its row has nothing to carry. Section 5.9's decision on "the
case with no shutdown" does not apply.

**Update, 8 December 2026, 19:25 CST:** H2-A is built and delivered
(`201d5199b434`, against fix A's reader `1d54e56020a9`):
[cdda-h2a-delivery.md](cdda-h2a-delivery.md). Not yet run on a console.
Section 5.12's read is done there: all four starts refill the SDK vector
table as Speed Devils' does, so the music is expected to stop after a
start again until H2-B. Section 2.1's r2 load is at the return − 16, not
− 14 (the table's addresses are right).

**Update, 8 December 2026, 11:30 CST:** H1 is built and delivered
(`c542d3eebd59`, with the DRIVER RESTARTS row removed in `402fe7df`):
[cdda-h1-delivery.md](cdda-h1-delivery.md). Not yet run on a console.

**Update, 8 December 2026:** H1 ran on the console. Both games play with no
page, so H1's routine passed, by [inference]: the HEAP RESTARTS count was
not taken. The music problems found are not H1's
([result](cdda-h1-result.md)). H2-A's build is the owner's choice.

Written on the session model at max effort, at the owner's request: the
strongest model was at its usage limit.

**The owner, 8 December 2026:** "Write the 5b spec [on the session model]
now, along with any other specs for further games down the line that we
will work on next. I'm giving you a few hours to do this but don't waste it
doing thousands of mutation checks...again"

The 5b spec for Speed Devils is its own document
([cdda-speed-devils-5b-spec.md](cdda-speed-devils-5b-spec.md)). This one
covers the next games in the CD music reader's line:
- it checks that H1's written spec is still ready to build (section 1);
- it studies the six programs whose whole system start runs again, shape 3
  of the [stops study](cdda-d1-stops-study.md#shapes-2-and-3-the-system-start-runs-again)
  (sections 2 to 4);
- it specifies H2 (section 5).

Baseline:
- K-UI `945f4e0a836c`, installed. No owner's log names it yet
  (`docs/gui-lines.json`).
- CD music reader `8e900dc4b1a8`, fix S. Delivered, and S worked on the
  console ([result](cdda-d1-s-result.md)).
- H1: written ([spec, section 3](cdda-d1-spec-s-h1.md#3-fix-h1-round-h1-after-ss-console-result)),
  not built. 5b: written, not built.
- Source: the working branch (`claude/hopeful-franklin-iw92h9`) at
  `3360de4d`.

Tags:
- [program]: the games' machine code, read privately on the computer (no
  game bytes are in the repository);
- [code]: this repository's source;
- [record]: earlier docs;
- [console]: an owner's console run, as its record gives it;
- [inference] and [estimate].

No mutation checks were run, by the owner's word. No independent review.

## In short

- **H1 is buildable as written once the owner has answered one room
  question** ([1](#1-h1-readiness)). S left 16 bytes of worker code; H1
  needs about 20 to 30, so its own gate will stop the build. Three smaller
  updates: its mutation list becomes a few targeted refusals, its "count"
  console rows have no source in this reader, and its control is S's
  reader or 5b's, whichever the owner keeps.
- **The six programs are not one case** ([2](#2-the-six-programs)):
  - **Boku Doraemon, Rayblade, Rayblade trial:** a shutdown, then the whole
    start again, heap included. TAIL32 heap, controller driver family 1.
  - **Sengoku Turb F.I.D:** the whole start again with no shutdown first.
    TAIL32, family 1.
  - **Shin Honkaku Hanafuda:** a shutdown, then the whole start again, after
    a soft reset only. DIRECT32 heap, family 2.
  - **Nasubi no Heya:** no start again. Its restart function cannot be
    reached; its soft reset exits to the BIOS or loads another program.
- **H2 is one round, H2-A** ([5](#5-fix-h2)), after H1's console result.
  For the four TAIL32 programs, the reader writes UT's and H1's heap
  handler into the startup slot itself. The second system start then takes
  the lease again instead of stopping. Stage: a row table and a short
  proof. Worker: one witness change, about 8 to 16 bytes [estimate].
- **Shin Honkaku Hanafuda has no cheap fix.** Today its soft reset in play
  ends at the reader's page; play itself is not affected [inference].
  Recommended: leave it, recorded. Fallback: option 3.
- **Nasubi no Heya needs nothing from H2.** Its slow frames and lock-up are
  the same without the reader [console].
- **The biggest risk:** all that a whole start does besides the heap
  reaches the reader only on the console. That is the controller driver
  started again, the interrupt set-up run again, the sound driver loaded
  again and the disc system started again. The host model proves the heap
  part only.

## 1. H1 readiness

Section 3 of the H1 spec, against the source after S (`8e900dc4`).
- Since S's code commit, only `Makefile.vmu-native-toy-suite` changed among
  H1's files: S's host-test target (`3226890e`) [code].
- Neither H1's switch (`TOY_HEAP_ROUTINE`) nor 5b's (`TOY_MEMORY_FIT`)
  exists yet [code].

| H1 section | Still right? | Update |
|---|---|---|
| 3.1 The switch | Yes | Add `TOY_HEAP_ROUTINE=1` to the recipe the owner keeps: S's (with `TOY_DRIVER_RESTART=1`), or 5b's, which only adds `TOY_MEMORY_FIT=1`, a stage change. The stack stays 0x7C0; H1 must not change the stack selection in `include/kui/vmu_native_passive.h` |
| 3.2 The rows | Yes. The header is as H1 says: UT's two rows, a 36-byte block [code] | The row values were not re-checked against the originals in this study |
| 3.3 The proof | Yes. The bind has 0x57, 0x58 and 0x59; 0x5A is free [code] | – |
| 3.4 The worker | Yes. Step 2 compares one return today [code] | – |
| 3.6 Room | **No** | S left **16 bytes of code and 4 of data**, and the stack is 260 bytes above its guard words against a floor of 256 [record: [S delivery](cdda-d1-s-delivery.md#room-and-stack)]. H1's 20 to 30 bytes of code do not fit, and its 3.6 gate will stop the build. Ask the owner before the build, and put H2-A's need ([5.7](#57-room-estimate)) into the same choice |
| 3.7 Checks | **Too wide** | Its list mutates every routine instruction and every literal. The owner asked for none of that (8 December). Keep four targeted refusals, each 0x5A: one routine instruction, the cell, one caller's `jsr`, the startup slot. UT's images still bind. Add S's tests (`native-driver-restart-host-tests`, `tests/test_native_driver_restart.py`) to the existing tests |
| 3.8 Delivery | Yes | `CONTROL/` holds the reader H1 starts from. K-UI: `tools/check_gui_lines.py --installed-has 618a538c`. The README asks for the Diagnostics first line, as S's did |
| 3.9 Console | **Partly** | The two count rows ("A+B+X+Y+Start; photograph both pages … FAULT 0x100, HEAP RESTARTS") have no source. This reader has no A+B+X+Y+Start return page, and its rows are drawn only on the stop page [record: S delivery]. The answers are instead: Heisei Mahjong past its first frame, with a hand played; Spec Ops into a mission with music. Ask for the count only when a page appears |

**Room options already named:**
- drop S's refusal witness;
- drop the DRIVER RESTARTS row.
No stack is left to give [record: S delivery].

**The owner's choice, 8 December 2026:** drop the DRIVER RESTARTS row
(option (b), about 30 to 40 bytes) when H1 is built. H1 is not built yet.
S's refusal witness stays. 5b leaves the room as S left it: its worker
binaries differ from S's only in the 12-character build label
[record: [5b delivery](cdda-speed-devils-5b-delivery.md)]. So the H1 round
starts from 5b's reader if the owner keeps it, removes the row in a source
commit of its own before H1's, and measures the room again at H1's 3.6
gate.

## 2. The six programs

### 2.1 Who they are

From K-UI's own proofs, run by the stops study's harness
(`docs/evidence/cdda-d1-stops-study-2026-12-07/stops-summary.json`)
[program]:

| | Boku Doraemon | Rayblade trial | Rayblade | Sengoku Turb F.I.D | Shin Honkaku Hanafuda | Nasubi no Heya |
|---|---|---|---|---|---|---|
| Product | T41802M | 6107747 | T42201M | T38805M | T16601M | T14305M |
| Program | `1ST_READ.BIN` | `1ST_READ.BIN` | `1ST_READ.BIN` | `1ST_READ.BIN` | `1HH_READ.BIN` | `0.BIN` |
| Bytes | 978,148 | 944,260 | 1,135,588 | 390,788 | 1,026,720 | 1,391,684 |
| Heap family | TAIL32 | TAIL32 | TAIL32 | TAIL32 | DIRECT32 | DIRECT32 |
| Controller driver family | 1 | 1 | 1 | 1 | 2 | 2 |
| Initializer | `8C05DC68` | `8C0779F8` | `8C0A4738` | `8C01C220` | `8C069E08` | `8C0D98CC` |
| Startup slot | `8C010504` | `8C018B74` | `8C021534` | `8C011C5C` | `8C010960` | `8C0103B4` |
| Heap call: load, `jsr`, return | `8C0104B4`, `B6`, `BA` | `8C018B10`, `12`, `16` | `8C0214C8`, `CA`, `CE` | `8C011B8E`, `9A`, `9E` | `8C0108D0`, `DC`, `E0` | `8C0102C8`, `D4`, `D8` |
| Call form | r3 | r3 | r3 | r2 | r2 | r2 |
| Cell for the pool | `8C0EBCD8` | `8C0C0650` | `8C0F3DD8` | `8C05A6DC` | `8C0DB87C` | `8C13F9F8` |
| Pool | `8C2A4740`, `0xD5B8C0` | `8C4BE5A0`, `0xB41A60` | `8C4A2EC0`, `0xB5D140` | `8C206FA0`, `0xDF9060` | `8C1A9DC0`, `0xE56240` | `8C2EE880`, `0xD11780` |
| Controller finish | `8C0A3680` | `8C0ACDB8` | `8C0DF710` | `8C046A04` | `8C0980E4` | `8C1042D0` |

SHA-256 of each program:
- Boku Doraemon: `0fe26e034348ae5b70a9c0cb4be90366927aeb520ef93cf5153940a96984f5b1`
- Rayblade trial: `d662c5da556f4d0c130f5105cef56f67e770869c1883449985bf09df911d5a19`
- Rayblade: `08f34a6a8b55a04c03bfe4e6d3a294792d8113e67f79c7759f9efbaeff29b9a5`
- Sengoku Turb F.I.D: `ab82e406c7248671778ed48383b4b785ecb5328f62f6228eebb6e4d064b41d7d`
- Shin Honkaku Hanafuda: `ed70e98ce2be40acdec7b996a773a584af1f6b1809804bb815f0a6e80acdd4f1`
- Nasubi no Heya: `2a193158c1e035c7c28d7431797488f339e2108fc09970d395ebece11cb5f134`

**The two call forms** [program]:
- **r3 form.** A `mov.l` of r3 from the literal pool at the return − 6,
  whose literal is the startup slot. Then `jsr @r3` at − 4, and `nop` in
  the delay slot. The pool's start and size are already in r4 and r5.
- **r2 form.** A `mov.l` of r2 at the return − 14. Then five instructions
  that leave r2 alone, the last `add #-32,r5`. Then `jsr @r2` at − 4, with
  `add #32,r4` in the delay slot, as UT's call ends.

**The same pool comes back** [program]:
- In all six, the start works out the pool from one cell that holds the
  program's end.
- No code that names the cell writes it. It is read by the start, and by
  the start-up code's clear of the BSS.
- For the four TAIL32 programs, the pool worked out from it equals K-UI's
  record, ending at `8D000000`.

### 2.2 Boku Doraemon

**What starts it again** [program]:
- The restart function `8C010404`. If the scene word `[8C132620]` is above
  6, it calls the shutdown `8C010520`, then the game's whole init
  `8C010158`. Otherwise it clears `[8C0FED00]`, the main loop ends, and the
  game exits.
- Its three callers:
  - **the soft reset** at `8C0103DA`: A, B, X and Y held, Start pressed,
    and `[8C0FED0C]` not 0. The scene is set to 1 afterwards;
  - **the scene dispatcher** `8C035AA8` (a switch on scenes 0 to 11):
    `8C035B5A` at scene 11, `8C035B6C` at scene 12 or more.
- **When:** a soft reset from scene 7 on starts the game again; from scene
  6 or below, the game exits. Scene 11 or more starts it again with no
  soft reset. Which screens the scene numbers are was not mapped.

**The shutdown** `8C010520` calls `8C0102A8` (ten calls), then masks
interrupts. The three read [program]:
- Holly's interrupt enables (`A05F6920`, `A05F6924`);
- the pad exit `8C05DAC4`, which reaches the controller driver's finish;
- a sound stop through ARAM and the bus controller (`8C061274`).

**The start** [program]:
- The system start `8C010474`:
  1. interrupts masked;
  2. the SDK hardware init `8C05E708`: interrupt controller, serial FIFO,
     timers;
  3. the pool from the cell;
  4. **the heap call**;
  5. the display;
  6. G2 DMA;
  7. the root call `8C05D5A4`, which is the controller driver's init;
  8. interrupts unmasked.
- Then the rest of `8C010158`:
  - the sound driver's init (`8C05AF18`: AICA and ARAM, so MANATEE is
    most likely loaded again [inference]), with GD system calls;
  - the timer;
  - the scene reset.

### 2.3 Rayblade and Rayblade trial

**What starts it again** [program]:
- Opcode 0x16 of the game's script interpreter:
  - the game: handler `8C03FCD6`, table `8C099798`;
  - the trial: handler `8C030254`, table `8C06F5F4`.
- The scripts are disc files that were not available, so **when** a script
  uses 0x16 is not known.

**The handler** [program]:
1. `8C082154` (the trial: `8C018800` with −1);
2. the shutdown: `8C02120C` (the trial: `8C018BF8`);
3. the init: `8C020C9C` (the trial: `8C0186EC`), which calls the system
   start: `8C021488` (the trial: `8C018AD0`);
4. it sets flags and returns `0xD000`.

**The shutdown** [program]:
- In both, it reaches the controller finish.
- The game's also reaches AICA and ARAM: a sound stop.

**The start** holds the heap call, in the r3 form [program].

### 2.4 Sengoku Turb F.I.D

**The stops study's four "restarting functions" are not restarts**
[program]:
- each calls `8C010A78`;
- that runs the shutdown `8C011C0C`, then the BIOS exit `8C01D134`.

**What starts it again is the dispatcher** `8C010B0A` [program]:
- States 14, 9 and 15 have branches of their own.
- Any other state goes to `8C010C44`:
  1. `8C01048C` stops a stream; no controller finish is reached;
  2. the cable check (`8C01CEC8`):
     - VGA (0): the system start in display mode 49;
     - 3: the system start in mode 56;
     - any other (RGB): **no start**;
  3. **there is no shutdown first.**

**The system start** `8C011B50` [program]:
1. interrupts masked;
2. the hardware init `8C01CC50`;
3. **the heap call**, in the r2 form;
4. the display;
5. `8C01CC7A`;
6. the root call `8C01BB5C`;
7. `8C01C654`;
8. interrupts unmasked;
9. the GD and file-system start loop (`8C01A15A`). On status 6 it runs the
   shutdown and exits.

**Who calls the dispatcher** [program]:
- **The soft reset** at `8C01088A`: A, B, X and Y held with Start.
  - If `[8C0160A0]` is 1 or 2, it calls the dispatcher with state 16, so
    the game starts again.
  - Otherwise it calls `8C010A78`, the shutdown and exit.
- **A menu** at `8C011A18`: on a button, the cursor's entry becomes the
  state. Which menu this is, and whether play reaches it, was not read.

**Corrected 9 December 2026** ([H2-A's result, section 2](cdda-h2a-result.md#2-what-sengokus-menu-does-program)):
read to its end, the dispatcher's start is the first step of a hand-over.
After it the state's loader is read to `8CE00000`, the shutdown runs and
the menu jumps there. State 16 is `loader_1st`. So neither caller above
starts this program again: each hands over to another program after the
start.

So the controller driver is started again while it runs, as the stops
study found.

### 2.5 Shin Honkaku Hanafuda

**What starts it again** [program]:
- **The soft-reset test** `8C010F74`: A, B, X and Y held and Start
  pressed. Eight scene functions call it.
- **After a fade,** the scene sets bit 0 of `[8C10AC04]` (start again) or
  bit 4 (exit). Six setters of bit 0 sit beside those tests. None was found
  away from a soft reset.
- **Every frame,** `8C01074C` calls `8C01045C`:
  - **bit 0:** the shutdown `8C0109F8`, then the start `8C010324`, which
    calls the system start `8C010894` (heap call in the r2 form). Then the
    sound mode (mono or stereo) and other set-up;
  - **bit 4:** the main loop ends: release, shutdown, exit.

**The shutdown** reaches the controller finish. The start reaches AICA
[program].

**The heap is DIRECT32** [program, code]:
- Its initializer's first six instructions are not TAIL32's; K-UI's
  DIRECT32 proof (`direct_candidate`, `src/core/vmu_native_heap.c`) finds
  it.
- It ends with a `bra` to the release: a free of the whole pool.
- UT's handler does not fit it. The handler replays TAIL32's first six
  instructions and checks TAIL32's words.

### 2.6 Nasubi no Heya

**The restart function `8C0111AE` cannot be reached** [program]:
- The start-and-loop function `8C0101D8` loops on `8C01119E`.
- It leaves the loop, to `jmp 8C0111AE`, only when `8C01119E` returns a
  negative value.
- `8C01119E` returns `8C010D5A`'s value. Every path of `8C010D5A` returns
  0, or does not return.

**The soft reset** `8C010D70` [program]:
- It needs A, B, X, Y and Start held, and two enable words set.
- If `[8C188154]` is 1: the BIOS exit (`8C0DB5B8`, through `[8C0000E0]`).
- Otherwise `8C027D58`:
  1. reads `nasuload.bin` from the disc's root to `8CE00000`;
  2. runs the shutdown `8C010366`;
  3. jumps to `8CE000A0`.

  That is a second program, loaded and run, not a start again.
  `nasuload.bin` was not available to read.

**The heap is DIRECT32**, as Hanafuda's [program].

## 3. Why Boku Doraemon and Nasubi no Heya ran without a page

**Boku Doraemon** [console, program, code]:
- **The record.** In [B2 round 1](cdda-b2-round-1.md) it started and ran,
  with 0 PLAY and no page. Its soft reset ended on the reader's page with
  code `0x100`, which the record reads as a hooked exit.
- **Why no page in play.** The game starts again only after a soft reset
  from scene 7 on, or at scene 11 or more. That session's play did not
  reach either.
- **The soft-reset page is ambiguous.** A start again would have stopped
  on the same code. The low heap hook's second entry also ends in the low
  failure with no worker error, so it also shows 0x100. Whether that
  page's other rows tell the two apart was not checked.

**Nasubi no Heya** [console, program]:
- It has no start again ([2.6](#26-nasubi-no-heya)).
- Its trouble in tests [88](cdda-background-test-88.md) and
  [104](cdda-background-test-104.md) is about 5 frames a second, then a
  lock-up.
- That is the same with the normal reader `43d9c8be4c02`, and by the
  owner's account with Background Off and CD music Off.
- It is not a start again, and stays parked.

## 4. What a whole start does to the reader

For the five programs that start again. [code] and [record] unless
marked.

| Part | What the game does | What the reader does today | With H2-A |
|---|---|---|---|
| Heap | The start calls the initializer again, through the startup slot, with the same pool | The slot still holds the low heap hook. The second entry stops (error 11) on the page with 0x100 | The slot holds the heap handler, which takes the lease again at the same place |
| Controller, family 1 (Doraemon, the Rayblades) | The pad exit reaches the driver's finish. The root call then starts the driver again | The shutdown proof marks the pair stopped, and the first enabled submit renews the full proof (`controller_suspended`, `kui_vmu_native_passive_split_submit`) | Unchanged. Never run on these programs |
| Controller, Sengoku | Starts the driver again while it runs, with no shutdown | A capture pending at the next start is retired by S | Unchanged |
| Controller, family 2 (Hanafuda) | Shutdown, then start again | The shutdown proof refuses family 2. A completion after the shutdown stops with 0x47; a pending capture at the start is retired by S | Not covered (no row) |
| Interrupts and timers | The SDK hardware init runs again | In Speed Devils the start refilled VBR+`0x1C8` to +`0x2C0`. **Corrected 8 December:** the music then stops for good; there is no slower path ([5b result](cdda-speed-devils-5b-result.md#1-why-no-music)). Whether these starts refill it was not read | Unchanged ([5.12](#512-h2-b-the-sci-entries)) |
| Sound | Doraemon and the Rayblade game stop the sound; Doraemon runs its sound driver's init again [program] | Before every write, the output reads the driver's marks, the channels' records, the bank table and its guards. A change silences the play, with its reason, and nothing more is written (`toy_cdda_output.c`) | Unchanged. Never run across a reload |
| Disc | Doraemon's init makes GD system calls; Sengoku runs its GD loop | GD INIT and RESET end a standing play [console: S result] | Unchanged |
| Game frees | – | The full free check | Round 3's cheap free check, as for UT's and H1's rows (the block's slot is set) |

## 5. Fix H2

### 5.1 The rounds

| Round | Behaviour change | Programs | When |
|---|---|---|---|
| **H2-A** | The startup slot's second call goes to the heap handler | Boku Doraemon, Rayblade, Rayblade trial, Sengoku Turb | After H1's console result |
| H2-B | The reader puts its SCI entries back after a refill | Speed Devils first; any H2 program whose start refills the table ([5.12](#512-h2-b-the-sci-entries)) | Its own short design; the owner decides. **11 December:** designed and built for the CD music reader as the serial route re-bind ([spec](cdda-sci-route-rebind-spec.md), [delivery](cdda-sci-route-rebind-round-1-delivery.md)); console pending |
| – | No cheap fix ([5.10](#510-shin-honkaku-hanafuda-no-cheap-fix)) | Shin Honkaku Hanafuda | The owner decides; option 3 is the fallback |
| – | Nothing for H2 ([5.11](#511-nasubi-no-heya)) | Nasubi no Heya | – |

**H2-A waits for H1's console result.** It uses H1's second return
(`KUI_NATIVE_HEAP_RESTART_PR2`) and H1's room. If H1 fails on the console,
H2-A waits for that diagnosis.

### 5.2 H2-A: the switch

- `TOY_HEAP_START=1` adds `-DKUI_NATIVE_HEAP_RESTART_START=1` to the stage
  and the worker.
- It requires `TOY_HEAP_ROUTINE=1` (H1). It is for the CD music recipe
  only. The Makefile refuses it otherwise, as it does `TOY_HEAP_RESTART`.

### 5.3 The rows

A third reviewed table in `include/kui/native_heap_restart.h`, under the
switch. A row is chosen as UT's are: by the image's size and SHA-256.

| | Boku Doraemon J | Rayblade trial J | Rayblade J | Sengoku Turb F.I.D J |
|---|---|---|---|---|
| Size, SHA-256 | [2.1](#21-who-they-are) | [2.1](#21-who-they-are) | [2.1](#21-who-they-are) | [2.1](#21-who-they-are) |
| Startup slot, which is the slot | `8C010504` | `8C018B74` | `8C021534` | `8C011C5C` |
| Load | `8C0104B4` | `8C018B10` | `8C0214C8` | `8C011B8E` |
| Return (also the second return) | `8C0104BA` | `8C018B16` | `8C0214CE` | `8C011B9E` |
| Register | r3 | r3 | r3 | r2 |

**Checked against K-UI.** The host test checks each row against K-UI's own
discovery on the original: the startup slot, the initializer and the pool.

### 5.4 H2-A: the stage's proof

It runs at UT's bind (`native_restart_bind`), in RAM, before any patch.
For a start row:
1. **The record.** Not an arena, and the record's startup slot is the
   row's.
2. **The slot holds the low heap hook,** as the install checks later
   (`vmu_native_passive_stage.inc`, line 578).
3. **The call.**
   - At the load: a `mov.l` from the literal pool into the row's register,
     whose literal's address is the startup slot.
   - `jsr @` that register at the return − 4.
   - At the return − 2: `nop` for the r3 form, `add #32,r4` for the r2
     form.
   - For the r2 form, the five halfwords between are compared with
     Sengoku's original.
4. **The initializer's first six instructions,** from the copy taken
   before any patch, their two loads naming the record's cells: as for UT.

Any difference stops the stage with report 9 and **0x5B**.

Then as for UT:
- the block gets the startup slot and the row's return as both returns;
- the handler is found behind the trace table (0x58);
- after the release entry and the exits are patched, the handler's entry
  goes into the startup slot, which is published and read back (0x59).

**The pool is not proved at the stage.** Step 2 compares r4 and r5 with
the first install's at every start, and [2.1](#21-who-they-are) shows that
the same pool comes back.

### 5.5 H2-A: the worker

- **The witness.** `prepare_installed_hooks` (`vmu_native_passive.c`)
  expects the low heap hook in the startup slot. Under the switch, when the
  restart block's slot is the startup slot, it expects the handler's entry
  there instead.
  - `config.low_heap_hook` cannot carry this: the worker's arm checks that
    it lies in the low resident (`8C004000` to `8C007800`) [code].
  - The witness list is only read after the install, at a game's free or a
    submit. UT's second slot already depends on that order, and it worked
    on the console [code, console].
- **Nothing else changes:**
  - the handler's assembly;
  - step 2 with H1's two returns, here both the row's;
  - steps 3, 3a and 4 to 8;
  - the count and HEAP RESTARTS;
  - round 3's checks;
  - S.

### 5.6 What stays the same

- **UT's and H1's rows:** their slot is not the startup slot, so their
  witnesses are as today.
- **Every other program:** no row. The startup slot keeps the low heap
  hook, and a second entry stops as today.
- **Hanafuda and Nasubi no Heya:** no row.
- **The low heap hook and the low resident:** unchanged.
- **K-UI:** unchanged. Packaging checks with production routing that it
  sends the four programs to the reader in the package.

### 5.7 Room [estimate]

- **The stage:** about 0.5 KiB (four rows and the proof). It ends far below
  its limit (UT round 2: `8CED4148` against `8CF00000`), less 5b's table if
  5b goes first.
- **The worker:** 8 to 16 bytes of code, no data.
- **H1 and H2-A together:** about 28 to 46 bytes of code, against the 16
  that S leaves. **One owner decision before H1 should cover both rounds.**
- **The stack:** unchanged. `prepare_installed_hooks` runs at arm, not on
  the deepest chain (the split submit). The build measures it.

### 5.8 Checks for the build

These and no more. No mutation testing, by the owner's word of 8
December.

1. **The rows against K-UI,** on the four originals (the owner's uploads,
   never committed): the startup slot, the initializer and the pool equal
   K-UI's own discovery. The startup slot's literal is loaded only at the
   row's call.
2. **The stage's proof,** the production C on the originals:
   - each of the four binds;
   - UT's two images and H1's two still bind;
   - three refusals with 0x5B: a changed `jsr`; a load that names another
     literal; a record whose startup slot differs.
3. **The handler with each game's own code.** The SH model of
   `tests/test_native_heap_restart.py`, extended, with the originals given
   as H1's are. For each program:
   - the system start's call through the startup slot into the handler,
     then steps 2 to 8 with the game's own initializer, allocator and
     release;
   - after each start: the state equals the first install's, word for
     word; the count rises by one; R8 to R14, GBR, MACH, MACL and SR are
     restored;
   - two starts in a row, with allocations between;
   - one wrong return: 0x31.

   This also settles whether their allocator and release are UT's past
   K-UI's proof.
4. **The witness,** in the worker's host build:
   - a row whose slot is the startup slot accepts the handler there and
     refuses the low heap hook;
   - UT's row is as today.
5. **UT, H1 and S unchanged:** their tests pass as they stand.
6. **The standing checks:**
   - room and stack, from the linked map;
   - readers byte for byte: the CD music recipe without the switch gives
     the control's bytes, and the other readers are unchanged;
   - objects;
   - the existing reader tests;
   - `make test-game-vga` and `tools/check_native_test_vga.py`;
   - the reader-inputs record (`config/distribution.json`,
     `tests/test_stage_distribution.py`);
   - K-UI: `tools/check_gui_lines.py --installed-has 618a538c`;
   - production routing of the four programs.
7. **One independent review** of the diff, at medium effort.

### 5.9 Delivery and console questions

**Delivery.** A module-only manual-copy ZIP, stamped in America/Chicago
time with the reader's build:
`KUI-CD-Music-Heap-Start-<date>-<time>-CST-<build>.zip`. It holds:
- `KUI/apps/games/retail-native-cdda.kui`, the new reader;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`, H1's exact bytes, to put
  back;
- the README and the changed/retained inventory.

K-UI does not change. The README asks first for the Diagnostics first line.

**Console questions.** With Background loading New, CD music On and Virtual
VMU Off. Doraemon first, because a soft reset starts it again at will;
then Sengoku; then Rayblade.

| Question | What answers it | Expected |
|---|---|---|
| Boku Doraemon: does a soft reset in play bring the game back with music and controls? | Play into a stage, then A+B+X+Y+Start; then play for a few minutes | The game starts again, with no page [inference]. If it exits instead, the scene was 6 or below: try again later in play |
| Sengoku Turb: the same, with the driver started while it runs | In play, A+B+X+Y+Start, with a VGA or composite cable | The game starts again, with no page [inference]. With RGB the game does not start again |
| Rayblade: does play go on through the game's own restarts? | Play until the game returns to its title (game over or the ending), then into a new game | No page. When opcode 0x16 runs is not known |
| The count | Only if a page appears: photograph it | HEAP RESTARTS 1 or more shows the handler ran |

**The decision it answers.** Does a whole start again carry through on
driver family 1, with a shutdown (Doraemon) and without one (Sengoku)?
- If yes: H2-A stays. Any further TAIL32 program of this shape is a row.
- If Doraemon passes and Sengoku fails: the case with no shutdown needs its
  own look.

**Reading a stop:**
- **report 9 with 0x5B at the launch:** the proof refused;
- **0x31:** with AT the frame word, a call from elsewhere; with AT 15, the
  game's stack outside both windows;
- **0x32 to 0x36:** the steps, as for UT;
- **0x45:** a hook witness changed;
- **0x46 or 0x47:** the controller across the shutdown and the start;
- **RESULT `0x7000n`:** S refused at condition n;
- **0x100 at the soft reset:** an exit (scene 6 or below), or the row was
  not selected and the low heap hook took the second entry;
- **music stops but play goes on:** the output silenced its play across
  the sound driver's reload. Its reason is on the playback page;
- **a hang with no page:** first [lease-starves-pool.md](lease-starves-pool.md).

### 5.10 Shin Honkaku Hanafuda: no cheap fix

**A DIRECT32 handler would need** [estimate]:
- a new replay of DIRECT32's six instructions;
- a new step-3a exception, for its `bra` to the release;
- DIRECT32 word tables for steps 4 to 8;
- worker room, which S, H1 and H2-A will already have used;
- a study and design on the strongest model, then a build at high effort.

**What happens today** [code, inference]:
- The start again follows only a soft reset in play.
- It ends on the reader's page: 0x100 at the heap, or 0x47 if a controller
  completion comes after the shutdown.
- Play itself is not affected until then.

**Recommendation:** leave it, and record it as above.

**Fallback, option 3:** K-UI refuses CD music On for this program, and
shows the reason.
- That loses CD music for the whole game, to avoid a page that only a soft
  reset brings.
- It is a K-UI build within the owner's 29 November exception. It is
  delivered with both physical GUI aliases and `check_gui_lines.py`, at
  high effort.

### 5.11 Nasubi no Heya

- Nothing for H2.
- Its soft reset's second branch loads another program. That is another
  shape. What the reader does when `nasuload.bin` runs was not read.

### 5.12 H2-B: the SCI entries

**Corrected 8 December 2026** by the [5b result](cdda-speed-devils-5b-result.md#1-why-no-music).
This section first said H2-B was not needed. That rested on two wrong
lines: S's "slower path", and "the music kept playing", which no run
reported.

- **The problem.** Speed Devils' start refills the SDK vector table. The
  reader loses its SCI entries, and from then on every take-over of the
  music's card stream is refused. There is no slower path: the music stops
  for good. 5b's run had no music for this reason.
- **The fix** would put the entries back after a refill. It is one
  behaviour change, for every program whose start refills the table. Its
  reach is wider than the music: the route also gates the read-ahead
  windows and the resident's own paths for the game's reads.
- **What it needs first.** A short design: when and where to put the
  entries back, and how to leave a game that uses the SCI itself alone. The
  5b result sketches one (F1).
- **When.** H2-A does not need it to stop the second heap call's page.
  But an H2 program whose start again refills the table loses its music
  after that start. Whether each of them refills it was not read (section
  6). Reading that is the first step, before H2's builds.

## 6. Not measured

Left unmeasured, by the owner's rule on usage, unless noted:
- **Boku Doraemon:**
  - which screens are scenes 7, 11 and 12;
  - whether B2 round 1's soft-reset page was the exit or the start again.
- **Rayblade:** when its scripts use opcode 0x16. The disc's script files
  are needed: an upload from the owner, then a medium-effort read.
- **Sengoku Turb:**
  - which modes `[8C0160A0]` 1 and 2 are;
  - whether play reaches the menu at `8C011A18`.
- **Each start:**
  - whether it refills the SDK vector table, as Speed Devils' does;
  - what the routine that names SCI registers, reached from Sengoku's and
    Hanafuda's starts, writes.
- **The shutdowns:** of Doraemon's ten calls, three were read.
- **The lease:** whether a game's start again writes into it outside its
  allocator, for example by clearing memory.
- **Paths that exist in the code but were never run on these programs:**
  - the family-1 controller stopped and started again;
  - the game's stack at the second heap call;
  - the music output across a MANATEE reload.
- **Nasubi no Heya:** its program-loading branch with the reader
  (`nasuload.bin` not available).
- **H1's rows** were not re-checked against the originals here.
- **Room:** estimates only. The builds measure.
- **No independent review** of this document.

## 7. Model and effort for each next step

| Step | Model and effort | Ultracode |
|---|---|---|
| This study and spec | Done on the session model at max effort. The strongest model was recommended and was at its limit | Off |
| The owner's room decision for H1 and H2-A ([1](#1-h1-readiness), [5.7](#57-room-estimate)) | – | – |
| H1: the build, from its spec with section 1's updates | High effort | Off |
| H1: the package and records | Medium | Off |
| Reading H1's console result | Medium if as expected; the strongest model at max if it fails | Off |
| H2-A: the build | High effort | Off |
| H2-A: the package and records | Medium | Off |
| Reading H2-A's console result | Medium if as expected; the strongest model at max if it fails | Off |
| Optional: when Rayblade's scripts use 0x16 (needs the files) | Medium | Off |
| Optional: H2-B's design | The strongest model at max | Off |
| Optional: a DIRECT32 handler's study and design for Hanafuda | The strongest model at max | Off |
| Optional: option 3 for Hanafuda (a K-UI build) | High effort | Off |
| Optional: an independent review of this spec (ask first) | The strongest model at max, one reviewer | Off |
