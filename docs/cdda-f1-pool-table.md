<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music F-1: the start-up pool K-UI cannot prove (study and spec)

Status: **study and written spec, 11 December 2026 (CST). Documentation
only. Nothing built. Host only: no console run.**

The owner, 10 December 2026 (22:08 CST): "Go ahead and do both of the
studies." This is the first: step F-1 of the
[roadmap](cdda-finish-roadmap.md), from its
[brief](cdda-fable-brief-f1.md). The brief's question:

> Can K-UI launch a game whose memory pool it cannot prove before launch,
> and the CD music reader learn the pool at the game's own start-up call,
> then either take its lease safely or step aside with no page and no
> music?

Written on Fable at max effort, ultracode off, in one session with no
subagents. **No independent review was run.** No mutation testing, by the
owner's word of 8 December.

Baseline:
- K-UI `1ea24df141e9`, installed ([round 3](cdda-bd-round.md)).
- CD music reader `2169b7ca8619`, installed. Its packaged bytes are
  `docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui`,
  SHA-256 `a53928f7…8b35b8da` [record]. The study and its round 1 leave
  the reader as it is.
- Source: the working branch and Main at `f0788416`.

Tags:
- [program]: the owner's 426 startup programs, read on the computer (no
  game bytes are in the repository);
- [code]: this repository's source at `f0788416`;
- [count]: a host count or run;
- [record]: earlier docs;
- [console]: an owner's console run, as its record gives it;
- [design]: a choice this document makes;
- [inference] and [estimate].

Evidence: [`evidence/cdda-f1-study-2026-12-11`](evidence/cdda-f1-study-2026-12-11/README.md).

## In short

- **The answer: yes to the discs, no to learning the pool while the game
  runs** [design]. K-UI should not launch a game whose pool it does not
  know. The same discs can be reached a safer way: work each pool out on
  the computer, once, and give K-UI a small table of reviewed rows. A row
  is found by the program's size and SHA-256. It holds the start-up
  call's place and the pool.
- **Why a row is safe.** Today's reader compares the game's real start-up
  call with K-UI's record before the game's allocator starts and before
  any lease: the pool's start, its size, the caller and the stack [code].
  So a row is a prediction that the console checks at every launch. A
  wrong row ends on a stop page. It cannot put a lease in the wrong
  place.
- **Round 1 changes K-UI only.** No reader change, no worker bytes, no
  stage bytes. Six programs get a row [count]:
  - five soundtrack discs: Hydro Thunder (PAL), Monaco Grand Prix (US),
    Monaco Grand Prix Racing Simulation 2 (PAL), PenPen (PAL) and PenPen
    TriIcelon (US);
  - NFL Blitz 2001 (US), which has 1 to 3 tracks.
- **The other 15 of the 21 wait for reader work**
  ([8](#8-the-other-15)). The pool is not what holds them: the pool row
  is right for all of them on the computer [count]. Each has a second
  cause that today's K-UI or reader stops on: the start order, a second
  start of the heap, a pool that begins inside the file, the stack at
  the top of RAM, or a clear of the reader's start-up memory.
- **Of the brief's 18 soundtrack discs: 5 in round 1, 13 later.**
- **Stepping aside is not needed.** With a row, a wrong pool has two
  outcomes only: K-UI refuses before launch, as today, or the reader's
  guard stops on a page. No game starts on a pool nobody checked.
- **What the study ran, all on the computer** [count]:
  - A start-up model ran the 426 programs to their start-up call. For the
    241 calls K-UI already proves, it gives the same pool and caller in
    236 and did not reach the call in 5. None disagrees.
  - The six rows are the same in the base run and under six seeds for
    everything the model does not know.
  - K-UI's record from each row passes the installed reader's own checks,
    built from its source: the record's replay, the lease's place, the
    stack rule, the lease's three allocator calls and the comparisons
    before it patches.
  - A prototype of K-UI's change, run over the 426: with the rows asked,
    exactly these six gain a record. With the rows not asked, nothing
    differs.
- **A second finding: the start order** ([6](#6-the-start-order)). Nine
  programs set up their interrupt table after the heap call, which
  today's reader stops on. The check agrees with round 3's console
  results in 9 of 9. It names F1 Racing Championship as the only such
  program K-UI admits today, and it is why Suzuki Alstare and Dave Mirra
  are not in round 1.
- **Estimate** [estimate]: about 5 of the 6 launch and play with CD music
  On (3 to 6). Music is heard on about 4 of the 5 soundtrack discs (2 to
  5).
- **Cost of round 1:** one build on Opus at high effort, and one console
  round of eight launches. **It is not started: it needs the owner's
  word.**
- **Not established** ([11](#11-not-established)): anything on a console.
  The model is not a console. What a game asks of its pool in play is not
  in it.


## 1. The answer

The brief asks two things. Can the reader learn the pool at the game's
start-up call? And can it then step aside quietly when the pool fails a
check?

**Finding** [design]:

1. **Do not learn the pool at run time.** It can be worked out before
   launch, on the computer, for every one of the 21 programs. The
   start-up model gives each program's start-up call: the pool, the
   caller and the stack ([3](#3-the-start-up-model)).
2. **Carry the answers in K-UI as reviewed rows.** A row names one
   program by size and SHA-256. K-UI builds its ordinary record from the
   row. Everything after that is today's path: K-UI's three pool
   refusals, the reader's checks on the record, the lease.
3. **A row is added only after a host review of five steps**
   ([5.2](#52-the-host-review-of-a-row)). Six programs pass all five
   today. They are round 1 ([7](#7-round-1-the-spec)).
4. **The other 15 fail a step other than the pool**
   ([8](#8-the-other-15)). They need reader work, whichever way the pool
   is learned.
5. **No step-aside path is built.** The design never needs one. Whether
   the reader could stand down that late is close to F-2's question, and
   F-1 does not depend on the answer.

**A row is title-specific by nature.** The general proof stays the
default, and a row is asked for only where the general proof finds no
call. The precedent is the reviewed second heap start for Unreal
Tournament, a size-and-hash entry in the same block of the same file
[code: `src/core/vmu_native_heap.c`, 935–944].

## 2. What stops the 21 today

**How K-UI proves the start-up call** [code: `src/core/vmu_native_heap.c`,
`call_discover`, lines 481–540, and `call_expression` above it; the
[sizing study](cdda-ef-sizing-study.md#e3-e4-and-e1s-last-the-start-up-call-60-discs-and-9)]:
- The game's start-up calls the allocator's initializer with the pool's
  start in R4 and its size in R5.
- K-UI finds the one word that holds the initializer's address (the
  slot), the one instruction that loads it into R0 to R3, and a `jsr`
  through that register within 16 bytes.
- It then reads the instructions before the `jsr`, a window of up to 48
  bytes, and must know every value that reaches R4 and R5. It stops at
  the first instruction it cannot follow.

**Where it stops in the 21** [program, count: `rows.json`; the sizing
study's classes]:

| Programs | Where K-UI's reading stops |
|---|---|
| Hydro Thunder (PAL) | An `or` (`252b`) on a register set before the window |
| Monaco Grand Prix (US), Monaco Grand Prix Racing Simulation 2 (PAL) | A `sub` (`3508`), the same way |
| PenPen (PAL), PenPen TriIcelon (US) | A `neg` (`655b`) |
| NFL Blitz 2001 (US) | An `add` (`358c`) on a register set before the window |
| Suzuki Alstare Extreme Racing (PAL, US), Dave Mirra Freestyle BMX (PAL, US) | A store through R4 (`1421`) |
| Fushigi no Dungeon (J) | An `and` (`25c9`) |
| Vigilante 8 Second Offense (PAL, US) | An `add #32,R4` (`7420`) |
| Roadsters (PAL, US) | It reads the first call's pool. A second routine loads the slot too, so the proof's "one consumer" test fails |
| Rippin' Riders (US), Snow Surfers (PAL), Spec Ops II Omega Squad (PAL), Cool Boarders Burrrn (J) | Two slots and two calls with the same pool: the heap scan gives two answers |
| Star Wars Demolition (PAL, US) | The allocator is syMalloc 2.01 (round E1's family). Its call is not proved; where the reading stops was not looked at |

- **A looser reading of the same window is not the way.** The sizing
  study tried one that lets unknown values pass: it proved 6 of 45, and
  none reached a playing group [record].
- **The model below is not a reading of the window.** It runs the
  program's start-up from its entry point to the call.
- **In round 1's six the call has the plain form:** the load, then the
  `jsr` 8 or 12 bytes later [program]. The reader's hook is called by
  that `jsr`, so the return address it checks is the instruction after
  it. None of the six goes through a tail-jump wrapper.

## 3. The start-up model

`emu.c` in the evidence runs a startup program from its entry point on a
small model of the console's processor, until the program first enters
its allocator's initializer. It prints what that call passes: R4 (the
pool's start), R5 (its size), PR (the caller) and the stack pointer.

### 3.1 Its rules

- **What it does not know is marked.** A read of hardware returns a
  marked value. The mark follows the data through registers and memory.
  A branch that depends on a marked value is counted. Each of the four
  printed values says whether it carries a mark.
- **Firmware calls are answered without doing their work.** The bytes
  the flash calls would write for the caller are marked.
- **Floating point.** The registers carry bits and marks exactly through
  moves, so a library's copy or clear through them writes memory as on a
  console. The model does no arithmetic on them: a result is marked.
- **Seeds.** With a seed, every unknown is random instead: hardware
  reads, firmware answers and flash bytes, floating-point results and
  compares, and memory the program has not written. Six seeds were run.
- **Stores it cannot place are counted.** A store through an address
  that depends on a marked value is written where the model's own value
  says. Such stores are counted, and those that land in main RAM are
  counted apart. The store queues are modelled, and their flushes into
  RAM are counted.
- **It has no interrupt, timer, drive or memory-management unit.** A
  program that waits for one of them never reaches its call here.

### 3.2 How far it can be trusted

- **Against K-UI's own proofs** [count: `tables.txt` section 1]. K-UI
  proves the start-up call of 241 of the 426 programs (the sizing
  study's run). For 236 of them the model gives the same R4, R5 and PR.
  For 5 it did not reach the call within 400 million steps: Toy
  Commander (two discs), Toy Racer, Toy Ranger and the Memories Off 2nd
  making disc. **None disagrees.**
- **Reach.** The model reached the call in 354 of the 426. The other 72
  wait for hardware it lacks, or run past the step limit.
- **It was corrected twice during the study, and nothing moved.** The
  first version skipped floating-point stores. The second did not store
  through `movca.l`, had no store queues and left the flash calls'
  buffers unmarked. After each correction all 426 were run again. No
  program's first call changed, and the 21 rows kept their pool, caller
  and stack [count].
- **What the last version could not place** [count: section 18]. Before
  their call, 61 of the 354 programs make 2 or 4 stores through a marked
  address. None lands in main RAM. No program flushes a store queue
  before its call. Of the 21, only Fushigi no Dungeon is among the 61.

### 3.3 The six rows and the two controls under the model

The controls are two games that play with CD music On today: Monaco
Grand Prix Racing Simulation 2 On-line (PAL) and The King of Fighters
Dream Match 1999 (US) [console].

| Program | Hardware reads | Firmware calls (flash bytes marked) | Branches on an unknown | Most stores through an unknown address under a seed |
|---|---:|---:|---:|---:|
| Hydro Thunder (PAL) | 3 | 0 | 73,728 | 0 |
| Monaco Grand Prix (US) | 4 | 0 | 1 | 0 |
| Monaco Grand Prix Racing Simulation 2 (PAL) | 4 | 4 (72) | 5 | 0 |
| PenPen (PAL) | 7 | 10 (76) | 17 | 0 |
| PenPen TriIcelon (US) | 7 | 6 (4) | 13 | 0 |
| NFL Blitz 2001 (US) | 6 | 2 (0) | 6 | 42, none into RAM |
| Control: Monaco On-line (PAL) | 4 | 4 (72) | 6 | 44, none into RAM |
| Control: KOF Dream Match 1999 (US) | 3 | 0 | 0 | 0 |

The first three columns are the base run's, before the call
[count: section 18].

- **In all seven runs of each row** (the base run and six seeds): the
  pool, the caller and the stack equal the row; none of the four values
  carries a mark; nothing is written into the reader's start-up memory,
  `8CE00000`–`8CFF0000` [count: section 11]. The two controls give the
  call K-UI proves in all seven runs too.
- **Hydro Thunder** does floating-point work before its call: 106,496
  arithmetic results, which the model marks, and 16,384 compares that
  depend on them. Under a seed those compares come out at random. The
  call is the row's every time.
- **NFL Blitz 2001's stores** [program, read in scratch]. A routine
  reads the processor's translation control register. Only if its
  "translation on" bit reads 1 does it write translation-table entries,
  which are processor registers, not RAM. The base run reads 0, and so
  does a console where translation is off at the hand-over [inference].
  Under some seeds the bit reads 1 and the routine writes its entries.
  The control Monaco On-line shows the same pattern under seeds and
  plays on the console [console].
- **One start of the heap.** In 60 million steps past start-up, each of
  the six enters its initializer once. In each program one word holds
  the initializer's address, one instruction loads that word, and no
  branch goes to its entry [count: sections 10 and 14].
- **The low reader area.** The two Monaco rows write into it before
  their call, as Monaco On-line does. The model shows 4 bytes at
  `0C0073E0` (US) and `0C007370`–`0C0073E4` (PAL). On the console
  On-line's fill was larger, `8C007338`–`8C007E8C`, and the reader's
  put-back restored it [console: 5 December]. The same is expected for
  both rows [inference].

## 4. Why not learn the pool while the game runs

1. **Nothing would be left to compare with** [code]. Today the hook
   compares the game's R4 and R5 with values worked out another way. A
   reader that took the pool from the call would believe whatever
   arrives. The caller check could stay, since the load and the `jsr`
   are found by their shape.
2. **K-UI's three refusals would move into the reader.** The pool over
   the program, the quarter rule and the pool meeting the reader's
   memory run before launch today
   [code: `src/apps/games_native_cache.inc`, 610–631]. There a refusal
   is a line of text and the owner is back at the menu. At run time
   each is reader code, with a new record form that says "pool unknown"
   and a new reader build.
3. **A refusal that late needs a path that does not exist.** The CD
   music reader is also the game's disc reader. It cannot leave: it
   must go on serving the game's reads with no lease and no worker.
   Whether today's low reader can do that after its stage is placed is
   not known.
4. **It would reach no more of the owner's discs.** The 15 that miss
   round 1 wait for causes the pool has no part in
   ([8](#8-the-other-15)). Run-time learning would give the same six,
   at the price of a new reader for every game.
5. **The table changes nothing for any other game** [count]. K-UI asks
   for a row only where its own proof found no call, only for the six
   listed programs, only for the CD music reader with Virtual VMU Off.
   Run over the 426, the prototype changed those six and nothing else
   ([7.6](#76-checks-these-and-no-more)). The reader's bytes stay the
   same, so every game that plays today plays on the same reader.

**What the table gives up** [design]:
- A disc or a revision outside the owner's 426 gets no row. K-UI
  refuses it as today.
- A wrong row shows as a stop page after the bootstrap, not as a
  refusal before launch.
- Each new row needs the program at hand and the host review.

## 5. Why a reviewed row is safe

### 5.1 Who checks what at a launch

In time order [code]:

1. **K-UI, before launch.** It finds the row by the file's size and
   SHA-256. The row check ([7.2](#72-the-row-check-shared-code-k-uis-builds-only))
   ties the row to the program's bytes. K-UI builds its record, replays
   it, and makes its three pool refusals on the row's pool. Its
   admission check asks the reader's module whether it takes the record.
2. **The reader's stage, before the game starts.** It replays K-UI's
   record against the program in memory. For a call of the plain form
   it accepts the record's call without proving it again
   [`src/core/vmu_native_resolution_cache.c`, `replay_sdk_roles`, lines
   470–471]. That is why the installed reader needs no change.
3. **The reader's low hook, at the game's start-up call, before the
   game's initializer runs** [`src/loader/vmu_maple_observe_boot.S`,
   lines 22–92]. It must be the first entry. R4 must equal the record's
   pool start, R5 its size, and PR the record's return address. The
   stack pointer must be in the start-up window. On any mismatch the
   launch stops, and no lease has been taken.
4. **The stage's installer, after the game's initializer returns.** It
   tests that the heap is fresh, takes the lease through the game's own
   allocator, binds its route into the SDK's interrupt table, and
   compares the live code with the record before it patches anything.
   Each test has its own stop page.

A row's pool and caller are checked at step 3 by the console itself.
That check is why a row can be trusted where an unproved guess could
not.

### 5.2 The host review of a row

A row is added only when all five hold on the computer [design]:

1. **The call.** The model's call equals the row in the base run and
   under seeds, and none of the four values carries a mark.
2. **The record.** K-UI's record from the row passes the installed
   stage's own checks, built from its source with the installed stage's
   settings: the replay, the release head, the lease's place, the stack
   rule, the coherence check and the budget plan. K-UI's admission
   check takes the record for the packaged reader bytes.
3. **The start order.** The program sets up its interrupt table before
   the call, and the stage's route admission passes on the model's
   memory at the call ([6](#6-the-start-order)).
4. **The lease.** On the model's memory at the call's return, the
   stage's lease transaction passes all 11 of its checks through the
   game's own allocator. Neither the start-up nor the transaction
   writes into the reader's start-up memory.
5. **The live comparisons.** The stage's five comparisons of live code
   with the record pass on the model's memory.

Two rules hold for the table as a whole: a listed program has no
ordinary proof, and its proved extent is its whole file.

**Round 1's six pass all five** [count: `tables.txt` sections 11, 16 and
17; `proto/rows-check.json`; `proto/admits.txt`]:
- The lease's three allocator calls take 53, 48 and 58 model steps in
  each program, as in the two controls.
- The tools were checked on a control: a pool 32 bytes short fails the
  fresh-heap test, and one changed byte in the allocator's code fails
  the live comparison.
- A record replayed on another program, a record with one bit changed
  and a stack outside both windows are each refused by the stage's
  checks.

## 6. The start order

**What the stage needs.** At the game's start-up call the stage binds
its route into the SDK's interrupt table. The game must have set that
table up already. F1 Racing Championship sets it up afterwards, and in
round 3 it stopped on the stage's page: phase 0xA, detail 7 [console].

**The check** [count: `tables.txt` section 16]. For every program the
model reached, the stage's own route admission, built from its source,
ran on the model's memory at the start-up call. The model also noted
when the program first writes its interrupt table.

| Table set up before the call | Route admission | Programs | K-UI admits |
|---|---|---:|---|
| Yes | Passes | 312 | 159 of them |
| Yes | Refuses | 33 | None |
| No | Refuses | 9 | 1: F1 Racing Championship |

- **The nine with the late order:** Suzuki Alstare Extreme Racing (PAL,
  US), Dave Mirra Freestyle BMX (PAL, US), F1 Racing Championship,
  UEFA Dream Soccer, Who Wants To Be A Millionaire (two discs) and
  Redline Racer. Each writes its table between 2,400 and 23,000 model
  steps after the call.
- **Against the console** [console: round 3, 9 December]. The eight
  discs that played all pass here. F1 Racing Championship, which
  stopped at the route bind, is refused here. 9 of 9 agree.
- **For F-1:** all six rows pass. Suzuki Alstare and Dave Mirra have a
  right pool row and would stop at the route bind. They wait for the
  late bind ([8](#8-the-other-15)).
- **For F1 Racing Championship's open choice** (the handoff's step 2b):
  K-UI admits 168 programs with the rows asked. The model reached 160
  of them, and F1 Racing Championship is the only one with the late
  order. The other 8 were not reached.
- **Not looked at:** the 33 whose table is set up but whose route
  admission refuses. K-UI admits none of them.


## 7. Round 1: the spec

For Opus at high effort, ultracode off. K-UI only. **Not started: it needs
the owner's word.**

- Baseline: source `f0788416`, K-UI `1ea24df141e9` (installed), CD music
  reader `2169b7ca8619` (installed, unchanged by this round).
- `proto/make_rows_proto.py` in the evidence is the reference for 7.2 and
  7.3. It makes the same change as patches on copies of the two source
  files, and it ran over the 426 programs. Where this section differs
  from it, the section says so and wins.
- K-UI's side of 7.4 was not prototyped ([11](#11-not-established)).

### 7.1 The rows

Six rows. Each program's image is its whole file (the proved extent
equals the file size), loaded at `8C010000` [count].

| Disc | Bytes | SHA-256 | Load | Call | Pool start | Pool bytes |
|---|---|---|---|---|---|---|
| Hydro Thunder (PAL, T-9702D-50) | 1,888,290 | `d6e4e74828281cd06366c5d19d8b30d33c016677288a1bed243ab187443e8c2c` | `8C09642E` | `8C09643A` | `8C3F32E0` | `00C0CD20` |
| Monaco Grand Prix (US, 17701N) | 1,399,652 | `aeddd1f5f6ab7e4707d2608167d7a3a2afd70d7399d03d4085ba17516b36ea50` | `8C0CD79A` | `8C0CD7A2` | `8C44EDA0` | `00BB1260` |
| Monaco Grand Prix Racing Simulation 2 (PAL, 17701D) | 1,399,876 | `24d693e6e943c4acbbd5fe3071171f8b2fd7ebd3431854ad346b6d5a53a23b5a` | `8C0CD87A` | `8C0CD882` | `8C44EE80` | `00BB1180` |
| PenPen (PAL, T15103D-50) | 2,286,684 | `af542ace65dbd5dc171c383e3e0a35605a4406c854febeab12609d7a26490064` | `8C0101B6` | `8C0101C2` | `8C23E460` | `00C01BA0` |
| PenPen TriIcelon (US, T15105N) | 2,287,804 | `e1f16ce1d46cba458b26f3b791a6f2939fcc54e064b80c75c13dac9b4583c59d` | `8C0101B6` | `8C0101C2` | `8C23E8C0` | `00C01740` |
| NFL Blitz 2001 (US, T9712N) | 1,955,320 | `342a9a097c387800d2df7ff017e5cca7164a751756006fea65a885523bc35007` | `8C11542A` | `8C115432` | `8C493FE0` | `00B6C020` |

- **Load** is the address of the instruction that loads the slot word.
  **Call** is the `jsr` through that register. The return address in the
  record is call + 4.
- The values are the `round-1` rows of `rows.json` in the evidence. A
  check of the build compares the compiled table with that file, field by
  field ([7.6](#76-checks-these-and-no-more), check 2).
- Each pool is 11.4 to 12.05 MiB. The lease is 290,880 bytes: 2.3% to
  2.4% of it [count]. K-UI's quarter rule passes all six. What each game
  asks of its pool in play is not known ([11](#11-not-established)).
- A row is a prediction of the game's own start-up call. The console
  checks it at every launch ([5](#5-why-a-reviewed-row-is-safe)).

### 7.2 The row check (shared code, K-UI's builds only)

In `include/kui/vmu_native_heap.h` and `src/core/vmu_native_heap.c`, all
of it inside `#if KUI_VMU_NATIVE_HEAP_REVIEWED`, beside the reviewed
second heap start. That block is compiled only with
`KUI_NATIVE_EXIT_RULES`: K-UI and host tests, never a reader's recipe
[code: `vmu_native_heap.h` 83–106].

    bool kui_vmu_native_heap_start_row(const void *image,size_t n,
        const uint8_t sha256[32],const struct kui_vmu_native_heap *h,
        struct kui_vmu_native_heap_call *out);
    bool kui_vmu_native_heap_start_row_image(const uint8_t sha256[32],
        uint32_t image_bytes);

- The table holds `{bytes, sha256, load, call, begin, pool_bytes}`.
- `..._start_row_image` says whether a size and SHA-256 are listed. K-UI
  uses it for the stored record's key and for the log line.
- `..._start_row` finds the row by size and SHA-256 and hands it to one
  static function that takes the row as an argument. A host test includes
  the source file and calls that function with authored rows and images.

The static function gives the call record only when every line below
holds. Each line is one refusal [design]:

1. The arguments: `image`, `sha256`, `h` and `out` are present; `h`
   passes the heap's own `metadata` check; `h` has a slot; `n` equals
   `h->image_bytes`; `out` does not overlap the image.
2. The heap family is TAIL32 or DIRECT32.
3. The ordinary proof finds no call: `call_discover` returns exactly 0
   for this image and heap. Its answers 1 (proved) and −1 (two answers)
   are both refusals here.
4. The row's load and call lie in the image: the load at an even offset
   with 6 bytes left, the call 2 to 16 bytes after the load with 4 bytes
   left.
5. At the load: a `mov.l @(disp,PC),Rn` with n from 0 to 3 whose literal
   address is the slot, and the slot word holds `h->initializer_target`
   (the test `call_discover` makes of a candidate, lines 491–493).
6. At the call: `jsr @Rn` with the same n.
7. No 4-aligned word of the image holds the slot's address, and the
   row's load is the only PC-relative load of the slot in the whole image
   (the ordinary proof's last test, lines 525–538).
8. The pool: `begin` and `pool_bytes` are multiples of 32, `pool_bytes`
   is at least 64, and the pool lies in main RAM (`span`), as
   `call_expression` requires of a pool.

The output is `{load, call, call + 4, begin, pool_bytes}`.

- **Line 4 keeps the record in the plain form.** With the call within 16
  bytes after the load, `kui_vmu_native_heap_call_is_tail` is false
  [code: `vmu_native_heap.h` 62–73]. K-UI's and the stage's replay accept
  a plain record without proving the call again, which is what lets the
  installed reader take it ([5.1](#51-who-checks-what-at-a-launch)).
- **Line 3 returns 0 in two cases:** no call was found, or one was found
  and the slot has a second consumer (Roadsters). Line 7 then refuses the
  second case itself.

What the row check does not prove, and who does [design]:
- That the register still holds the initializer at the `jsr`, and that
  R4 and R5 hold the row's pool there. The host review showed it
  ([5.2](#52-the-host-review-of-a-row)), and the reader's hook compares
  both on the console before the game's initializer runs.
- That this is the game's only start of its heap. The host review looked
  for others. The reader stops the game at a second entry, as for every
  game.

### 7.3 The builder

`src/core/vmu_native_resolution_cache.c`, `discover()` (from line 261),
and `include/kui/vmu_native_resolution_cache.h`:

- **A new flag** beside the two at lines 75 and 80 of the header:
  `KUI_VMU_NATIVE_RESOLUTION_START_ROWS UINT32_C(0x10000000)`. It is no
  rule bit.
- **Taken off first.** At the very top of `discover()`, in its own
  `#if KUI_VMU_NATIVE_HEAP_REVIEWED` block placed before the
  `KUI_NATIVE_LAYOUT_RULES` block (265–278): read the flag into a `bool`,
  then take it off `rules`. No later line may see it: not the layout
  rules' "beside a rule bit" test, not the reviewed second heap start's,
  not the exit passes' `bits` (335).
  - The prototype takes it off inside the layout rules' block. That is
    enough for K-UI's own build. The block of its own makes every test
    state take it off too.
- **The call proof** (line 317). Where the heap has a slot and
  `kui_vmu_native_heap_call_discover` fails, try the row. All of these
  must hold:
  - the flag was set;
  - `rules` has the data-word proof's bit;
  - `rules` has at least one other bit;
  - the heap was not found through the reviewed second heap start (the
    existing `!reviewed &&` already covers the line);
  - the driver family is not `EARLY_P2_V1` (not in the prototype).

  Then `kui_vmu_native_heap_start_row(image, n, r->driver.image_sha256,
  &r->heap, &r->call)` decides.
- **Line 336** becomes `if((reviewed || row) && proof) *proof=true;`. A
  record through a row counts as one through the proof pass, as the
  reviewed second heap start's does.
- Nothing else changes. With the flag absent the builder's answers are
  today's for every image.

`EARLY_P2_V1` is left out because K-UI's and the stage's replay prove
that family's call again from the program (`replay_sdk_roles`, lines
472–475), which a row image cannot pass. None of the six has that family.

### 7.4 K-UI's launch check

`include/kui/native_exit_rule_capability.h`, `Makefile.dc`,
`src/apps/games_native_cache.inc`, `src/apps/games_native_repeat.inc`:

- **The switch.** `KUI_NATIVE_START_ROWS`, default 0 in the header, and
  `build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_START_ROWS=1`
  in `Makefile.dc`, as for the data-word proof (line 287). K-UI
  withdraws the rows by 0, with no new reader.
- **Where rows are allowed:** `KUI_NATIVE_START_ROWS && proof_allowed`.
  `proof_allowed` (line 342) already means: the combined reader that
  publishes exit rule bits (the CD music reader), and Virtual VMU Off.
- **The flag** goes to the builder only where rows are allowed, beside
  the data-word proof's bit (the three calls at lines 518, 523 and 529).
- **A row record is known by** `proof` and
  `kui_vmu_native_heap_start_row_image(work->resolution.driver.image_sha256,
  work->resolution.driver.image_bytes)`.
- **The log line** (588–590). For a row record: "Native reader: reviewed
  start-up pool", in place of the data-word proof's line. The layout
  rule's line follows as today (Monaco: "layout rule D2").
- **The stored record's key** (`native_repeat_key`,
  `games_native_repeat.inc` 25–79). One more argument, `bool start_row`.
  When it is set the hash takes one more text, `"start-up pool row 1"`,
  after every other text and before the image hash (line 71). A row key
  is always asked with `proof` set.
  - A K-UI without the rows never asks for that key. So the control K-UI
    refuses the six as it does today, also after the new K-UI has stored
    their records.
  - **The number in that text is the table's version.** A later change
    to a listed row's values must raise it, because a stored record is
    replayed without proving the call again. Adding or removing a row
    needs no change.
- **Reading.** Where rows are allowed and
  `kui_vmu_native_heap_start_row_image(image_hash, map->boot_bytes)`,
  K-UI asks the card for the row keys only, in place of today's reads
  (lines 389–447):
  - the row key with no layout rule;
  - then with each layout rule it may use for this reader, in today's
    order: D2, D1, then D3 and D4 where allowed (lines 422–425).

  A hit sets `proof` and that layout rule. For every other file the card
  reads are today's, in today's order and number.
  - The test uses the whole file's size and hash. That is right for the
    six, whose extent is the whole file. Check 2 holds every later row
    to it.
  - Why the row keys only: no other key can hold a record for a listed
    file, since no K-UI builds one without the row. It saves the six
    about eight missed card reads a launch.
- **Storing** (645–663). A row record goes under its row key, with its
  layout rule in the key where it has one. It never goes to the Virtual
  VMU On file: that write already excludes `proof` (line 552), and rows
  are not allowed with Virtual VMU On.
- **The three pool refusals stay as they are** (610–631): the pool over
  the program, the quarter rule, the pool meeting the reader's memory.
  They now run on the row's pool.
- No detector epoch change: no other image's record changes.
- No reader bit. The row needs nothing new from the reader. A CD music
  reader older than `2169b7ca8619` was not checked against a row record
  ([11](#11-not-established)). The package's README names the reader.

### 7.5 Commits

1. **The rows** (one behaviour change): the table and the row check, the
   builder's flag, K-UI's switch, key, read, store and log line, with
   their host tests.
2. **The distribution's record of reader inputs**, only if the build's
   comparison shows it must move, with no source change.
3. Then the evidence and the delivery record: documentation only.

### 7.6 Checks (these and no more)

Authored fixtures with one refusal per check. No mutation testing (the
owner's word of 8 December).

1. **The row check on authored programs.** A new host test, run by
   `tests/run_native_exit_rules.sh` in its `rules`, `layout` and `heap`
   states:
   - an authored image and row that pass, with the exact output;
   - one refusal for each line of 7.2 (for line 3, both a proved call
     and a two-answer call);
   - `..._start_row_image` true for a listed size and hash, false for
     another size and for one changed hash byte.
2. **The table.** A script of the build's evidence compares the compiled
   table with the six `round-1` rows of `rows.json`. It also checks the
   table's two rules on the owner's programs in place: each row's extent
   is the whole file, and the ordinary proof finds no call in it.
3. **The builder's gating** (`tests/test_vmu_native_exit_rule_builder.c`,
   with a stand-in for the row function, as `fake_reviewed` stands in
   today):
   - the row function is not called when the flag is absent, when the
     data-word bit is absent, when no other bit is set, when the ordinary
     proof succeeds, when the heap has no slot, for the reviewed second
     heap start, and for `EARLY_P2_V1`;
   - the flag reaches neither exit pass nor the layout rules' test;
   - a row sets `*proof`.
4. **K-UI's launch check** (`tests/test_games_native_cache.c`, with the
   switch as a test variable, as the data-word proof's is there):
   - a row image with the CD music reader and Virtual VMU Off is
     admitted, logs the new line, stores under the row key and is read
     back from it with one card read (two with layout rule D2);
   - with Virtual VMU On, with another reader, and with the switch off
     it is refused as today with no row key asked;
   - each of the three pool refusals still refuses a row record;
   - a file that is not a row image makes exactly today's card reads.
5. `make test-native-exit-rules` passes in all five states.
6. **The 426 programs in place**, with the production code and round 3's
   harness (`docs/evidence/cdda-groups-b-d-after-e1/run_all.py REPO
   BUNDLE HARNESS OUT 1ff 8ced3728`), in two states. Switch off: every
   program as the baseline, 215 records. On: 221 records, the six more
   and nothing else.
7. **Each row against the installed reader**, with the evidence's
   `proto/build.sh`, `proto/check_rows.py` and `proto/admits.c`. Build
   `build.sh`'s two row tools (`g3_rows_off`, `g3_rows`) from the
   production sources, in place of the copies `make_rows_proto.py`
   makes. Then: K-UI's record equals the row; none of the three
   refusals; the stage's replay, release head, placement, stack rule,
   coherence check and budget plan accept it; K-UI's reader-admission
   check takes it for the packaged reader bytes; the script's five
   controls refuse or pass as the stored `proto/rows-check.json` shows.
8. **Other readers keep their bytes.** Rebuilt before and after: the CD
   music reader by round 3's recipe
   (`docs/evidence/cdda-bd-round/build.sh`) gives `2169b7ca8619`,
   SHA-256 `a53928f7…8b35b8da`; the installed dual `f8807cb16561`, the
   Test 84 dual, the physical root and the 24 Windows CE recipes are the
   same bytes, as round 3's record lists them.
9. **K-UI.** `python3 tools/check_gui_lines.py` from the clean checkout;
   production admission against the exact packaged bytes (`--verify-gui`,
   and the CD music route test with reader `2169b7ca8619`); K-UI
   `1ea24df141e9` rebuilt from its commit gives its delivered bytes.
10. **One independent read** of the code commit against this section.

### 7.7 Delivery

A manual-copy ZIP, named with the America/Chicago date and time (CST)
and the K-UI build:

- `KUI/boot.kui` and `KUI/runtime.kui`, identical: the new K-UI.
- `KUI/SURVEY/STREAM.TXT`, blank (`tools/toy_survey.py blank`).
- `CONTROL/KUI/boot.kui` and `CONTROL/KUI/runtime.kui`: K-UI
  `1ea24df141e9`, 3,865,720 bytes, SHA-256 `27152435…7bad7a1`, payload
  CRC32 `7A9B4F30` (kept as
  `docs/evidence/cdda-bd-round/kui-runtime-1ea24df141e9.kui`).
- No reader, no KUP, no bank, no selection record, no settings, no saves.
- The inventory lists what changes and what stays. The README's first
  step: confirm the Diagnostics first line names `1ea24df141e9` before
  the copy and the new build after it (no photo), and that the CD music
  reader on the card is `2169b7ca8619`.
- Record the K-UI as `installed` in `docs/gui-lines.json` when the owner
  has copied it.

### 7.8 The console round

Settings: Background loading New (X), CD music On, Virtual VMU Off. Cold
boot from the copied card.

| Order | Disc | Why |
|---|---|---|
| 1 | The King of Fighters Dream Match 1999 (US) | Control: plays today. Shows the new K-UI changed nothing for a proved game |
| 2 | Monaco Grand Prix Racing Simulation 2 On-line (PAL), if at hand | Control for the put-back: it fills the low reader area as the two Monaco rows do, and was fixed on 5 December. Its libraries differ from theirs |
| 3 | PenPen TriIcelon (US) | Row. Its pool ends at `8CE40000`, inside the reader's start-up memory |
| 4 | Monaco Grand Prix (US) | Row, with layout rule D2 |
| 5 | NFL Blitz 2001 (US) | Row. The only one whose coherence check runs in full |
| 6 | Hydro Thunder (PAL) | Row |
| 7 | PenPen (PAL) | Row |
| 8 | Monaco Grand Prix Racing Simulation 2 (PAL) | Row. Expect the put-back line, as On-line showed |

For each row: does it reach play, and is the disc's music heard. Play a
few minutes past the first loading screen: a lease that starves a pool
shows later, not at launch. Send back `KUI/SURVEY/STREAM.TXT` after the
round, as in round 3.

### 7.9 Reading a stop

| What the screen shows | What it means | Then |
|---|---|---|
| K-UI refuses before launch | The row check or a pool refusal failed on the console's copy of the file. K-UI's log names the line | Compare the file's size and hash with the row |
| A stop page with only the build line, before the game (as MagForce Racing in round 3) | The hook's guard refused: the game's real call differs from the row | The method needs a fix before any more rows. A diagnosis for Fable at max (ask first) |
| A stage report page, phase 0xA, detail 6 or 7 | The start order: the interrupt table was not ready at the call | The host check of [6](#6-the-start-order) missed it; the same diagnosis |
| A stage report page, reports 4 to 6 | The lease transaction refused | Decode the detail against `kui_vmu_observe_stage_install` |
| A stage report page, report 9 | A live comparison refused: the game changed its own code or controller slot before the call | Decode the detail against `native_passive_run` |
| The reader's page with code `0x100`, in play | The reader's exit stop: the game left, or it started its heap again | The same disc with CD music Off. A second start belongs with the restart rows of [8](#8-the-other-15) |
| A hang or black screen with no page, only with CD music On | Read [lease-starves-pool.md](lease-starves-pool.md) first | |
| A hard restart on a Monaco row | The put-back did not cover the fill | Compare with On-line's put-back line |
| A distorted or rolling PAL picture | The TV's 50/60 Hz, not the reader. Monaco Grand Prix Racing Simulation 2 has no TV 60 Hz entry | Judge the music by ear and compare with CD music Off |

### 7.10 What the round decides

- **The rows play:** the method holds. Later rounds add rows as their
  reader work lands ([8](#8-the-other-15)), each row through the same
  five-step review.
- **A row stops at the hook's guard:** the model's prediction was wrong
  for a console. No lease was placed and nothing else changed. Stop
  adding rows until the difference is found.
- **A row launches and fails later:** it is that game's own fault class
  (a second start, a full pool, the picture), read as for any admitted
  game.

## 8. The other 15

For each of the 15 the model gives one start-up call: pool, caller and
stack, the same in the base run and under every seed that reached it
[count: `rows.json`; `tables.txt` section 4]. So a pool row could be
written for each. What holds each one back is a second cause, and a row
does not touch it.

| What it needs first | Discs | What happens today with a row alone |
|---|---|---|
| **A late route bind** | Suzuki Alstare Extreme Racing (PAL, US) | K-UI would admit it. The stage stops at its route bind (phase 0xA, detail 7), as F1 Racing Championship did: the game sets up its interrupt table after the heap call ([6](#6-the-start-order)) |
| **The zero tail, and a late route bind** | Dave Mirra Freestyle BMX (PAL, US) | K-UI refuses: the pool begins inside the file. Past that, the same start order as Suzuki |
| **The zero tail, and a wider top-stack rule** | Vigilante 8 Second Offense (PAL, US), Star Wars Demolition (PAL, US) | K-UI refuses: the pool begins inside the file. Past that, the stage's stack rule refuses: the stack is at the top of RAM and the pool ends at `8CFFC000`, above the rule's limit `8CFF0000` |
| **A restart row** (one slot, loaded twice) | Roadsters (PAL, US) | The row check refuses: a second routine loads the slot too. That routine starts the heap again |
| **A restart row** (two slots) | Rippin' Riders (US), Snow Surfers (PAL), Spec Ops II Omega Squad (PAL), Cool Boarders Burrrn (J) | K-UI's heap scan gives two answers, so there is no record at all. Both calls pass the same pool |
| **A reviewed pre-clear** | Fushigi no Dungeon (J) | The game writes all of `8CE00000`–`8CFF0000` before its call. That is the stage's own memory while it waits |

Per kind [program, count, code]:

- **The late route bind.** It is the handoff's Design B, listed there
  with a reach of 1 (F1 Racing Championship). Its reach is now **5
  soundtrack discs**: F1 Racing Championship, Suzuki Alstare ×2 and Dave
  Mirra ×2. For Suzuki nothing else is known to be missing: its two
  rows pass the review's call step and lease step, and K-UI's three pool
  refusals [count: sections 4, 11 and 17]. The record step and the live
  comparisons were run for round 1's six only.
- **The zero tail.** Each of the six files ends in more than 2 MB of
  zeros and one marker word. The game's pool begins 131,044 bytes before
  the file's end, inside those zeros [count: section 5]. K-UI's rule
  "the pool must not lie over the program" refuses them. A rule for it
  must say which bytes of a file are the game's own empty memory, in
  K-UI and in whatever the reader holds fixed about the image. Not
  designed here.
- **The top stack.** Today's rule takes a stack at the top of RAM only
  with a pool that ends at or below `8CFF0000` [code:
  `include/kui/native_top_stack.h`]. These four pools end at `8CFFC000`,
  with the stack above. Widening it is close to MagForce Racing's stack
  spec (the handoff's 2a): both change what the hook's guard accepts.
  Star Wars Demolition also needs a row form for the syMalloc 2.01
  family.
- **The restart rows.** The reader stops a game at a second entry to the
  initializer unless it has a handler for that start (Unreal Tournament;
  H1; H2-A) [record]. When these six start their heap again was not
  looked at. Unreal Tournament's second start was first read as
  shutdown-only and then ran at every level change [record]: assume it
  runs in play.
  - Their second routine is not the reader's 26-instruction restart
    routine: 9 of 26 instructions differ in Rippin' Riders, Snow Surfers
    and Cool Boarders, and 25 of 26 in Spec Ops II and Roadsters
    [count: section 7; a position-by-position comparison, so a shifted
    copy also counts as differing].
  - A handler is worker code, and the worker has 4 bytes free until room
    round 2 is built [record: [room round 2](cdda-room-round-2-spec.md)].
- **The pre-clear.** A reviewed plan for one game that clears its arena
  before the heap call exists in the source [code:
  `kui_vmu_native_heap_preclear_plan`]. Whether it fits Fushigi was not
  looked at. The disc has short tracks only: it comes last.

**Order** [design], by soundtrack discs gained for the work:

1. Round 1 (K-UI only): 5.
2. The late route bind: 3 at once (F1 Racing Championship, Suzuki ×2),
   and Dave Mirra ×2 once the zero tail is in.
3. The zero tail with the top stack: 4 (Vigilante 8 Second Offense ×2,
   Star Wars Demolition ×2).
4. The restart rows, after room round 2: 5 (Roadsters ×2, Rippin'
   Riders, Snow Surfers, Spec Ops II).

Each later row goes through the five-step review of
[5.2](#52-the-host-review-of-a-row) again, with its new reader.

## 9. Reach

**The 21 programs that lack only the pool** [count]:

| | Soundtrack discs (4 or more tracks) | Others |
|---|---:|---|
| Round 1 | 5 | NFL Blitz 2001 (1 to 3 tracks) |
| After a late route bind | 2 | |
| After the zero tail and a late route bind | 2 | |
| After the zero tail and a wider top stack | 4 | |
| After restart rows | 5 | Cool Boarders Burrrn (1 to 3 tracks) |
| After a pre-clear | 0 | Fushigi no Dungeon (short tracks) |
| **All** | **18** | **3** |

- **Round 1's estimate** [estimate]: about 5 of the 6 launch and play
  with CD music On (3 to 6). Music is heard on about 4 of the 5
  soundtrack discs (2 to 5).
  - The base rate is round 3's: 6 of 8 new discs played music [console].
  - Round 3's two stops were a stack the hook refuses and the start
    order. Both are checked on the computer for these six.
  - What is left is what the computer cannot show: the pool in play, the
    music's source, the picture ([11](#11-not-established)).
- **The US Hydro Thunder is not the PAL one.** It is an early-SDK
  program (T-9702N): K-UI finds no driver, no card route, no layout and
  no exit for it. It stays refused and waits for the roadmap's round 7.

**Beyond the 21** [count: `tables.txt` section 19, with round 1's rows
in]:

- 426 programs: 221 have a record, 205 do not.
- **13 lack only the call's proof:** 11 of the 21, and Surf Rocket
  Racers (PAL, US; 1 to 3 tracks). Surf Rocket Racers' pools are about
  360 KiB, so K-UI's quarter rule would refuse them with a row too. They
  were not reviewed.
- The 21's other 4 are the two-slot programs: the heap scan itself gives
  two answers.
- **40 lack the call's proof and at least one other check:** 18 with 4
  or more tracks, 10 with 1 to 3, 12 with short tracks. The brief's "14
  more" was counted before round 3's rules. The 18:

| What else is missing | Soundtrack discs |
|---|---|
| A layout rule (8) | Vanishing Point (PAL, US), Re-Volt (PAL, J, US), Lake Masters Pro, Marionette Handler 2, Sega Dreamcast Browser 2.62 |
| An exit rule (2) | Vigilante 8 Second Battle (J), Viva Rock Vegas |
| The early SDK: driver, card route, layout, exit (5) | Airforce Delta (J, US), Deadly Skies, Hydro Thunder (US), Redline Racer |
| The proved extent, layout, exit (2) | 4 Wheel Thunder (PAL, US) |
| Driver, layout, exit (1) | Cleopatra Fortune |

- A row gives these the call and nothing else. Their other checks are
  the B and D rules' and round 7's work. The model reached the call in
  17 of the 18 (not the Browser), so a row can be worked out when a rule
  brings one within reach.

## 10. Worker and stage bytes

- **Round 1: none.** The reader's file stays `2169b7ca8619`: stage,
  worker, both low readers and the auxiliary keep their bytes.
- **K-UI:** the table is six rows of 52 bytes, and one small function.
  K-UI's size was not measured for it.
- **Later kinds, not sized here:**
  - A restart handler is worker code. The worker has 4 bytes free; room
    round 2 gives 4,612 [record].
  - The late route bind, the zero tail and the top stack change the
    stage or the low hook. The low hook has 4 bytes free [record: the
    handoff, 2a].

## 11. Not established

**Nothing here ran on a console.** Beyond that:

*The model.*
- It is not a console. It has no interrupt, timer, drive or
  memory-management unit, and it answers firmware calls without doing
  their work.
- It does no floating-point arithmetic: a result is marked, and random
  under a seed.
- A store through an address it does not know is written where its own
  value says.
- Six seeds are not every input.
- It never reached the start-up call of 72 programs. 8 of them are
  programs K-UI admits, so the start-order check says nothing of those 8.

*The reader's side.*
- The stage's acceptance was shown by running the stage's source on the
  computer, with the installed stage's settings and the model's memory.
  The stage's own SH code was not executed.
- Not modelled: the coherence install at the call, the worker's arm, the
  reader map's bind, the loader's timeline, phase 8.
- A CD music reader older than `2169b7ca8619` was not checked against a
  row record.
- For Suzuki Alstare, the review's record step and live comparisons
  were not run.

*The six games.*
- What each asks of its pool in play. The lease takes 2.3% to 2.4% of
  each pool, and K-UI's quarter rule passes. Speed Devils took 98.4% of a
  12.5 MiB pool at a race start [record]: a full pool hangs later, with
  no page.
- Whether any of the six starts its heap again, or sets up its interrupt
  table again, beyond the model's 60 million steps.
- Whether their music is on CD tracks the reader plays.
- What PenPen does with `8CE40000`–`8D000000`, above its pool.
- The picture of the three PAL discs. Monaco Grand Prix Racing
  Simulation 2 has no TV 60 Hz entry.
- The real size of the two Monaco rows' fill of the low reader area on a
  console. The model shows a few bytes; the control filled much more.
- Whether translation is off at the hand-over on a console (NFL Blitz
  2001's routine, [3.3](#33-the-six-rows-and-the-two-controls-under-the-model))
  [inference].

*The spec.*
- K-UI's side beyond the builder was not prototyped: the switch, the
  key, the stored-record reads, the log line.
- The authored fixtures for the row check are the build round's work.
- No independent review of this study was run.

*Reach.*
- A disc or revision outside the owner's 426 gets no row.
- The designs of [8](#8-the-other-15)'s four kinds.
- Where K-UI's reading stops in Star Wars Demolition.
- The 33 programs whose interrupt table is set up but whose route
  admission refuses. K-UI admits none of them.
- The 40 programs of [9](#9-reach) beyond their check-by-check picture.
  Surf Rocket Racers was not reviewed.
- **F-3's question** (a lease above a start-up stack at the pool's
  bottom: Centipede US, Walt Disney World Quest ×2). This study does not
  touch it.
- **A silent stand-down.** This study does not say it is impossible. It
  says F-1 does not need it. F-2 asks it.

## 12. Running the study again

From the repository root, with the unpacked CD-audio bundle of 20
November (the folder with `library.json` and `games/`):

    bash docs/evidence/cdda-f1-study-2026-12-11/rerun.sh BUNDLE OUT
    bash docs/evidence/cdda-f1-study-2026-12-11/rerun.sh BUNDLE OUT model

- The first form takes about 2 minutes. It runs the start order, the
  prototype, the three corpus runs and every table from the stored model
  files.
- With `model` it also runs the start-up model over the 426 and under
  seeds: about 5 minutes in all on this session's machine.
- Each output is compared with the stored file and reported as equal or
  not. The last full run reproduced every stored file [count].
- `OUT` is a scratch folder. It holds dumps of programs while the script
  runs: keep it out of the repository.
- The [README](evidence/cdda-f1-study-2026-12-11/README.md) lists every
  file.

## 13. Model and effort for each next step

Nothing below is started. Each needs the owner's word.

| Step | Model, effort | Ultracode | Notes |
|---|---|---|---|
| Round 1's build ([7](#7-round-1-the-spec)) | Opus, high | Off | From this spec. One K-UI, six rows |
| Its package and records | Opus, medium | Off | |
| Reading round 1's console result | Opus, medium, if the rows play or K-UI refuses | Off | **Fable at max if a row stops at the hook's guard or in a way [7.9](#79-reading-a-stop) does not list. That uses the owner's Fable usage: ask first** |
| The late route bind (Design B): a study | **Fable, max. It uses the owner's Fable usage: ask first** | Off | Reach now 5 soundtrack discs, not 1 |
| The zero tail and the top stack: a spec | Opus, max | Off | Best written with MagForce Racing's stack spec (the handoff's 2a) |
| The restart rows: a spec | Opus, max | Off | After room round 2 is built. It follows H1's and H2-A's specs |
| Each of those builds | Opus, high | Off | |
| Fushigi no Dungeon's pre-clear | Opus, high, if ever | Off | Short tracks only. Last |
