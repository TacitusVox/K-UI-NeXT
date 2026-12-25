# CD music reader: groups C and D, and the next round's written spec (study B4)

Status: **host study, 7 December 2026.** Round D-1 (D2 and D1, not D5) was
built and delivered the same day on the owner's word, K-UI `945f4e0a836c`.
On the console, 0 of 2: the rules admitted Speed Devils and Heisei Mahjong,
and each stopped for a reason outside the rules: [record](cdda-d1-round.md).
Asked by the owner on 7 December ("Do the C and D study while I do the
check of the new reader on other games"). This is step B4 of the
[plan](cdda-coverage-plan.md). Baseline: the installed K-UI `f6210a1bc96f`
with the CD music reader `1d6ac3d0ead4` (the owner's check on other games
pending); source `62b006ed`, whose K-UI launch check is the installed
K-UI's. Every number here is a host reading of the owner's 426 startup
programs, read in place; none is a console result. Evidence and tools:
`docs/evidence/cdda-c-d-study-2026-12-07`.

## The answer in short

- **Today, on the host:** A 105, B 23, C 45, D 43, E 147, F 63. Group A
  here is an upper bound: the host does not run K-UI's whole-program
  memory check, the track map or the other routes.
- **Group C (45): no small change opens most of it.** 33 pools overlap the
  program, 10 are too small for the lease, and 2 meet the reader's stage
  (Sakatsuku 1 and 2, designed separately). Of the 33, 21 hold the game's
  start-up stack at the pool's bottom, where the lease goes, so K-UI's
  refusal is right. One rule, the short-tail trim for the DIRECT32
  allocator, admits 4 programs on the host, but only **2 discs in
  practice, and only on a launch while K-UI still has its start-up
  memory** (Expendable J, Millennium Soldier E). It needs a new reader as
  well as a new K-UI. Recommended: hold it for the big-programs work.
- **Group D (43): the sound driver is there in 31, but not its layout.**
  Three layout rules, each one more arrangement of the controller root's
  call, admit **11 programs, 5 of them with four or more tracks** (Speed
  Devils E, J and U, Heisei Mahjong, DreamOn 1). Nothing that passes
  today changes.
- **They need a new K-UI only.** The reader replays K-UI's record and
  never runs the layout proof again on that path. The reader stays at its
  bytes. Recommended next round, **D-1**: two rules, D2 and D1, one commit
  each (D5 optional).
- **The heartbeat of step 6** has little reach in D: three short-track
  discs and two untraced games. Not recommended now.

## Today's groups

`gates.c` runs K-UI's CD music admission on each program in the record
path's own order (layout, heap, pool call, release window, exits with
round 1's rules and the data-word proof), then K-UI's pool rules (the
pool overlaps the program; smaller than four leases; meets the stage).
`today.txt` has every disc that moved since the plan of 4 December:

| Plan (4 Dec) | Today | Discs | Why |
|---|---|---|---|
| B | A | 24 | B2 round 1's rules, the data-word proof, and US Unreal Tournament's reviewed second heap start |
| E | A | 1 | PAL Unreal Tournament (the reviewed second heap start) |
| A, B | C | 2 + 1 | The three Pro Yakyuu discs: a 512 KiB pool is under four leases. The plan's table, from the Background route's record of 20 November, did not apply this rule |
| C | B | 9 | Magazine, demo and launcher discs. The plan's table judged placement before the exits; today's check refuses their exits first |

## Group C: the 45

Classes by what lies where the pool and the program meet
(`group-c.txt`, read from each program's last bytes in place):

| Class | Programs | Tracks | What it is |
|---|---|---|---|
| Short tail | 5 | 4+: 5 | The program ends 6 bytes past the pool's 32-byte begin: two no-op words |
| Start-up stack | 21 | 4+: 3, 1-3: 5, short: 13 | 131,040 zero bytes and a guard word `0xDEADDEAD` end the file; the pool begins 131,044 bytes before its end |
| Zero block | 6 | 1-3: 6 | Ready 2 Rumble: an 8 KiB zero block ends the file inside the pool |
| Data | 1 | 1-3: 1 | Super Euro Soccer 2000 J: 118,354 bytes of program data inside the pool |
| Small pool | 10 | 4+: 3, 1-3: 6, short: 1 | Buzz 2000 (4, 204 to 213 KB), Pro Yakyuu (3, 512 KiB), Shutokou Battle, Tokyo Highway Challenge, Tokyo Xtreme Racer (448 KiB; TXR leaves 272 bytes) |
| Meets the stage | 2 | 1-3: 2 | Sakatsuku 1 and 2: a reader of their own is designed ([cdda-small-lease.md](cdda-small-lease.md)), shelved |

### The short tail (5): Expendable, Incoming, Millennium Soldier

The program extent drops a tail of at most 8 bytes past a 32-byte
boundary when the allocator would write its pool header there anyway
(`reclaimed()` in `src/core/vmu_native_program.c`). Today it does so for
the TAIL32 allocator with the dispatch-table layout, and for DIRECT32 only
with the trailing IP bootstrap. These five are DIRECT32 with the DIRECT
layout and no bootstrap. Every other condition of the trim holds for four
of them (`why-tail.json`): the heap and the pool call are found the same
with and without the tail, and the exit check passes on the shortened
program. The DIRECT32 initializer writes the pool's header words there
(the size in 32-byte units at begin+4) and then releases begin+32; the
stage checks those header words after the original initializer has run.

The rule tried (`make_direct_tail.py`): allow the same trim for
DIRECT32/DIRECT without the bootstrap. Over all 426 it changes exactly
four rows, C to A (`rules.txt`):

| Disc | Program | K-UI's memory |
|---|---|---|
| Expendable J | 4,932,582 bytes | held only while K-UI has its start-up memory (7,704,576 bytes), not after some use (4,730,880) |
| Millennium Soldier E | 4,936,198 bytes | the same |
| Incoming E, U | 11.4 MB | too large: K-UI refuses it for the CD music reader |

US Expendable stays in C: the trim's own exit check is the plain one, and
its exits pass only with the data-word proof.

What it would cost: K-UI and every reader's stage each compute the
extent, and they must agree, since the record names the program's size.
So this is a new reader as well as a new K-UI, gated so that K-UI trims
only for a reader that trims the same way. None of the 426 is trimmed
today, so the stage's trimmed path ("VERIFIED RECLAIMED EXECUTABLE
SUFFIX") has never run on a console. For two discs on a first launch,
**hold it** for the big-programs work, which Incoming needs anyway.

### The start-up stack (21)

14 have the DIRECT32 allocator, 7 TAIL32. The pool's bottom 128 KiB is the
block the start-up stack lives in: its register starts at the guard word
(read in the program for 4 of the 21). The CD music reader takes its lease
from the pool's bottom (the bottom lease, proved on the console on
DIRECT32 with Giga Wing, KOF Dream Match 1999 and Shin Honkaku Hanafuda),
so here the lease would lie on the live stack. K-UI's refusal is right.

Two ways in, each a design of its own, not a rule:
- a lease from the pool's top for this family, with an extent proof that
  leaves the stack block out (the old top placement refused Tokyo Xtreme
  Racer in Test 84's investigation, so this needs its own placement
  check);
- the lease carved above the stack inside the pool: new allocator work in
  the stage.

What it would reach: Centipede U and Walt Disney World Quest U and UE (four
or more tracks); Evil Dead E, Spider-Man E, Tony Hawk's Pro Skater 2 E (two
discs) and Tony Hawk's Skateboarding E (one to three); 13 short.

### The others in C

- **Ready 2 Rumble (6):** the 8 KiB zero block at the file's end is
  referred to only by debug wrappers that call `0xAC004000` (read). One to
  three tracks each. Leave.
- **Super Euro Soccer 2000 J:** real data in the pool. Leave.
- **Small pools (10):** no lease of `0x47000` fits beside these games. Music
  would need RAM outside their pools: a map of the console's RAM in play
  first, as for Crazy Taxi 2. Three with four or more tracks (Shutokou
  Battle, Tokyo Highway Challenge, Tokyo Xtreme Racer).

## Group D: the 43

The reader needs the game's controller (Maple) driver and its buffer
layout: that is where its heartbeat comes from. Discovery finds the driver
in 31 of the 43 and not its layout; in 9 no supported driver, in 3 (Slave
Zero) the driver incomplete.

The layout proof has two forms (`src/core/vmu_native_layout.c`). The
*variable* form follows the SDK's initializer through a wrapper and an
upper wrapper to the root call, which passes three pointers and pushes a
count of 12. The *uniform* form ends in a root call that passes the upper
wrapper, two buffers in R5 and R6, and mode zero in R4. Each form accepts
a few reviewed arrangements of the code just before that root call, tried
in passes, and each pass only where no earlier one found a layout. Where
each of the 31 stops is in `why-layout.json` (a traced copy whose
decisions are unchanged); the shapes, read in each program and named in
words, are in `group-d.txt`:

| Class | Programs | Tracks | The root's shape |
|---|---|---|---|
| D1 | 8 | 4+: 3, 1-3: 1, short: 4 | Variable root with the standard registers and mode zero: today's zero fallback with R2 and R3 the other way round (the call through R2, the count in R3 pushed), straight after a call whose delay slot is a no-op |
| D2 | 3 | 4+: 3 | Uniform root straight after a call whose delay slot stores a register to memory, so it writes no register |
| D5 | 5 | 4+: 1, 1-3: 4 | Uniform root straight after a call whose delay slot writes only R4 (an OR into R4), which the root's own delay slot sets to zero |
| D3 | 4 | 4+: 2, 1-3: 1, short: 1 | One uniform root of a reviewed shape, but a raw buffer address is not 4-aligned |
| D4 | 1 | 4+: 1 | Two such roots with the same buffers (also not 4-aligned): refused as ambiguous |
| D6 | 2 | 4+: 2 | D1's shape with 6 inputs where the variable form takes 12 |
| D7 | 2 | 1-3: 1, short: 1 | Uniform root after a short prologue (PR alone, or one register and PR) |
| D8 | 3 | 1-3: 1, short: 2 | Uniform root that passes the mode on from R14 instead of zero |
| S | 1 | 4+: 1 | Stunt GP: uniform root after a call whose delay slot pushes an argument, then a stack adjust. Its pool also takes 1,292 bytes of program data: group C even with a layout<br>*Corrected 25 December 2026:* those bytes are code that never runs again, not data. The game's two controller buffers also overlap, which is a second refusal ([study](cdda-stunt-gp-study.md)). |
| W | 2 | 4+: 2 | Seventh Cross U, Marionette Handler J: no call of the upper wrapper is loaded through a literal. Not traced further<br>*Corrected 25 December 2026:* this fits only an unused twin routine. Each game openly calls the other one ([study](cdda-hidden-start-study.md)). |
| No driver | 9 | 1-3: 5, short: 4 | KOF 2000, 2001 and 2002, Garou and Fatal Fury Mark of the Wolves, Konohana 1 and 2, Exodus Guilty Neos, Memories Off 2nd. All nine fail the exit check as well (approximated); five meet the stage |
| Incomplete driver | 3 | 1-3: 1, short: 2 | Slave Zero E, U, U |

### Three rules, and what they reach

Each rule takes one shape above into the pass order as one more reviewed
arrangement. The prototype (`make_layout_proto.py`) was run through the
whole record path over all 426 programs (`rules.txt`):

| Rule | Rows that change | To A | Also |
|---|---|---|---|
| D2 | 6 | Speed Devils E, J, U (4+) | Monaco Grand Prix U and E and Viva Rock Vegas get a layout and stay E (no pool call) |
| D1 | 9 | Heisei Mahjong J (4+), UFC E (1-3), Space Channel 5 J x2 and UFC U x2 (short) | Virtual-On U and J get a layout and fail the exit check (B); Fire Pro Wrestling D stays E |
| D5 | 5 | DreamOn 1 (4+), DreamOn 2 (1-3) | DreamOn 10, 11 and 14 get a layout and fail the exit check (B) |
| All three | 20 | the 11 above, 5 with four or more tracks | No program matches two rules |

Every row outside these is the same, field for field, with the rules on.
Each of the 11 passes the reader's placement check, and each program is
held whole by K-UI even after some use (the largest is Speed Devils at
3.6 MB). DreamOn 1 and 2 are demo discs whose menu starts other programs;
what the reader does when a demo starts is not known.

### Why a new K-UI is enough for these rules

A layout rule only changes how K-UI finds the root call. The record it
gives has the ordinary layout forms (12 inputs for the variable form, one
for the uniform), 4-aligned buffers, and the same fields as any other.
The reader's stage replays K-UI's record:
`kui_vmu_native_resolution_cache_replay` decodes it, checks its digest and
the program's hash, and rechecks the SDK roles. For driver families 1 and
2 that recheck never looks at the root call, and it never runs the layout
proof. The stage runs its own discovery only when no record replays, and
there it would stop at the reader page, as it does for B2's exit rules.
The early-P2 family, whose root call the stage does check, has no program
among the 11.

The plan's line "every widening needs a new K-UI as well as a new reader"
holds for exit rules and for the extent. It does not hold for layout
rules.

### The rest of D

- **D3 (Soul Fighter E and U, 4+; Magic the Gathering J; Max Steel):** the
  reader's binding checks the same 4-byte alignment, so this needs a new
  reader as well. Whether the SDK aligns these raw buffers itself before
  use was not read for the uniform form (the variable form rounds them up
  to 32 bytes). Max Steel fails the exit check too.
- **D4 (F1 Racing Championship E, 4+):** D3, plus accepting two identical
  roots. Later.
- **D6 (Guilty Gear X and its Sample, 4+):** the record holds 12 inputs
  for the variable form only, and its bank distance follows the count: a
  record and reader change. Guilty Gear X fails the exit check too.
  *Corrected 25 December 2026:* it passes the exit check today, with three
  exits ([study](cdda-unknown-sound-driver-study.md)).
- **D7, D8:** no soundtracks. Leave.
- **W (Seventh Cross, Marionette Handler, 4+):** trace their root first.

### The heartbeat (the plan's step 6)

A heartbeat without the controller hook would serve the programs whose only
lack is the driver: Slave Zero (three discs, short or one to three
tracks), and Seventh Cross and Marionette if their roots cannot be traced.
The design needs a read-only cadence round first and changes the low
residents every native reader shares ([normal-use plan](cdda-normal-use-plan.md),
"Step 6 later"). For that reach it is not worth doing now.

## Round D-1: the written spec

### Scope

- **K-UI only.** The CD music reader stays at its bytes. Every reader
  built from the round's source is compared byte for byte with its
  accepted build. The rules' code is K-UI's alone, as B2's exit rules are.
- **Two rules, one commit each: D2, then D1.** D5 is a third commit only on
  the owner's word.
- **Nothing that passes today changes.** Each rule is a final pass of the
  layout proof, after the six it has, tried only where no earlier pass
  found a layout. Every program with a layout today keeps exactly that
  layout and that record.

### Where the rules run

- A new K-UI switch, `KUI_NATIVE_LAYOUT_RULES`, set in `Makefile.dc` on
  K-UI's layout, record-builder and launch-check objects, the way
  `GUI_EXIT_RULE_OBJECTS` carry the exit rules. Never in a reader's recipe.
- The record builder runs the rule passes only where UT's reviewed second
  heap start may run: the data-word proof is asked for, beside at least
  one exit-rule bit. So only for a reader that publishes the exit-rule
  record (today the CD music reader), and never with Virtual VMU On.
- A record whose layout came from a rule pass is kept apart, as a record
  through the data-word proof is: never in the Virtual VMU file, and in
  K-UI's repeat store under a key of its own that names the rule as well
  as the proof, so that a K-UI without the rules never reads it.
- K-UI logs "Native reader: layout rule D2" (or D1) for the console note,
  as it logs an exit rule's family.

### Rule D2 (commit 1)

In the uniform proof, a further continuation before the root call, used
only by its own final pass: an earlier call whose delay slot comes straight
before the root's three literal loads, where that delay slot is a plain
register-indirect store of a register (`mov.l Rm,@Rn`: no pre-decrement,
no displacement), so that it writes no register. Everything else is as for
the reviewed continuations: three literal loads (the upper wrapper as the
target, R5 and R6), mode zero in the root's delay slot, one root only.

Gives: Speed Devils E, J and U to A. Monaco Grand Prix U and E and Viva
Rock Vegas get a layout and stay E.

### Rule D1 (commit 2)

In the variable proof, a final search after the zero fallback: the same
three literal pointers and pushed immediate count, with the standard
registers (the call through R2, the count in R3 pushed), mode zero in the
delay slot, straight after a call whose delay slot is a no-op. One root
only; then the count of 12, the RAM checks, the index table, the raw
buffers, the gun flag and the timers, as for every variable root.

Gives: Heisei Mahjong, UFC E, Space Channel 5 (two discs) and UFC U (two
discs) to A. Virtual-On U and J get a layout and are refused at the exit
check; Fire Pro Wrestling D gets one and stays E.

### Rule D5 (optional commit 3)

In the uniform proof, a further continuation: the earlier call's delay
slot writes R4 only (an OR into R4), which the root's own delay slot sets
to zero. Gives DreamOn 1 and 2 (demo discs) to A; DreamOn 10, 11 and 14
are refused at the exit check.

### Host checks

1. The production record path over all 426 programs, with K-UI's switch
   on: build, encode, decode, and the reader's replay. Every program
   outside `rules.txt`'s rows gives today's record digest. Each rule's rows
   are exactly `rules.txt`'s, and each new record replays.
2. The reader's binding (`kui_vmu_native_layout_bind_checked`) accepts
   each new layout.
3. The stage's own discovery, built as the reader builds it, still refuses
   each of the 11: the path with no record stops, as for B2.
4. Fixtures and mutations for each rule. Refused: a delay slot that writes
   R5, R6 or the target; a pre-decrement or displacement store (D2); a
   second root; a count other than 12, a mode other than zero, and an
   earlier call whose delay slot is not a no-op (D1).
5. Every reader built from the round's source is byte-identical to its
   accepted build.
6. One independent read of the diff.
7. The K-UI delivery rules as they stand: `tools/check_gui_lines.py`, the
   `installed` record, and a manual-copy ZIP whose `KUI/boot.kui` and
   `KUI/runtime.kui` are identical.

### Console test

With CD music On and Background loading On - New, and Virtual VMU Off:
Speed Devils (any region the owner has) and Heisei Mahjong, each played to
where music should be, with the report saved. UFC E is optional. Add one
disc that plays today, as a control. The question it answers: does the
reader give music and working controls on a layout that only K-UI's rule
found?

## Decisions for the owner

1. **Round D-1:** build D2 and D1 (recommended); D5 as well; or not now.
2. **The short-tail rule for Expendable and Millennium Soldier:** hold it
   for the big-programs work (recommended), or build it now (a new K-UI and
   a new reader, for two discs on a first launch).
3. **The rest of C and D** (the start-up stack, D3, D4, D6, the small
   pools, the heartbeat): leave them as listed (recommended). Each wants
   its own study first.

## Not established

- The record digests and the reader's replay for the rows the layout rules
  change. `gates.c` prints the record's fields, not its digest; this is
  D-1's first host check.
- Whether the reader's controller hook gives music and controls on the 11
  (console).
- Whether the SDK aligns D3's raw buffers before use (not read for the
  uniform form).
- Where the start-up stack's register is set, in 17 of the 21 (read in 4).
- What uses the Ready 2 Rumble block besides the debug wrappers.
- The roots of Seventh Cross and Marionette Handler.
- Group D's exit check outside the prototype's rows: run without the patch
  windows, an approximation.
- A trimmed program extent on a console: never run.
- What DreamOn 1 and 2's menus do when a demo starts with the reader
  running.
- Group A's 105 as games that play: the host does not run K-UI's memory
  check, the track map or the other routes.

Each of these is left unmeasured under the owner's standing rule (do
only what the step names). Each would be a step of its own, asked for
first.

## Evidence

`docs/evidence/cdda-c-d-study-2026-12-07`: the tables (`today.txt`,
`group-c.txt`, `group-d.txt`, `rules.txt`), the runs as JSON, and the
tools with the commands to run them again (its README). The disassembly
read for the study is not in the repository.
