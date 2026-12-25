<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the serial route bound again after a second set-up (spec)

Written 11 December 2026. Documentation only: no reader or K-UI was built,
no code was changed, and no console test was requested. The owner approved
this one step, the spec, on the strongest model at max effort.

Baseline [record]:
- K-UI `70cec325e38a`, installed (`docs/gui-lines.json`).
- CD music reader `2169b7ca8619`, installed as
  `KUI/apps/games/retail-native-cdda.kui`: 363,500 bytes, SHA-256
  `a53928f78c318180afb0e0f546433140217465f7c7aa0620e9464c938b35b8da`.
- The console result this answers: 11 December, slot 005, Monaco Grand Prix
  (US) ([cdda-f1-f2-round-1-delivery.md](cdda-f1-f2-round-1-delivery.md),
  "Console result").
- The study it follows:
  [cdda-monaco-music-study.md](cdda-monaco-music-study.md).

Evidence:
[evidence/cdda-sci-route-rebind-2026-12-11](evidence/cdda-sci-route-rebind-2026-12-11/README.md).
The owner's game programs stay outside the repository.

How each statement is known:
- **[program]**: read in the owner's start-up program (`1ST_READ.BIN`).
- **[code]**: read in K-UI's source, or in a linked build of it.
- **[record]**: read in a repository document.
- **[count]**: a figure in a console report or in one of the evidence
  folder's outputs.
- **[inference]**: inferred from the above.
- **[design]**: a choice this spec makes.
- **[estimate]**: a rough size, cost or risk judgement.

Words used here:
- **The two entries**: the SDK interrupt table's entries for the serial
  port's two events, ERI at VBR+0x25C and RXI at VBR+0x260.
- **The default**: the SDK's default handler, as the reader saved its
  address at the bind.
- **The callback**: the low reader's `kui_retail_sdk_sci_entry`.
- **The route**: the reader's cookie, with both entries holding the
  callback at the saved vector base.
- **The re-bind**: writing the callback into the two entries again. It is
  not the "hook put-back" (`TOY_HOOK_PUTBACK`), which restores the low
  reader's memory once at start-up and stays as it is.

## In short

- **The study's mechanism holds.** Monaco Grand Prix (US) runs its SDK
  set-up twice. The second run writes the default over the two entries, and
  nothing binds them again. [program, code]
- **Its proposed place does not.** The low reader has 4 bytes free and is
  shared by every reader. The re-bind goes into the CD music reader's
  auxiliary front page. [code, design]
- **The rule.** When a stream is about to begin: if the game's vector base
  is the saved one and both entries hold the saved default, write the
  callback into both again, then arm as today. In every other case write
  nothing. [design]
- **Reach.** One file changes: the CD music reader. K-UI does not change.
  The rule applies to every title that reader starts. There is no list.
  [design]
- **Room.** The front page has 2,600 bytes free. The routine needs about
  250. Two call sites must fit in 27 bytes to keep the stage's end where it
  is. [count, estimate]
- **The round.** KOF Dream Match 1999 as the control, Monaco Grand Prix
  (US), and Monaco Grand Prix Racing Simulation 2 (PAL, 17701D), which
  holds the same code. [program, design]
- **Expect skips.** Both Monaco programs hold both spare timers. Music
  that plays with dry rings, as On-line's did, is this round's success.
  The skips belong to a later study. [count, inference]
- **Nothing was built or run.** [Section 9](#9-not-established) lists what
  is not established.

## 1. The finding

### 1.1 The mechanism holds

1. **The stage binds once.** `native_sdk_sci_route_bind()`
   (`src/loader/vmu_native_sdk_sci_route_stage.inc:45`) runs at the game's
   heap initializer call. [code]
   - It compares the game's live interrupt stub, its common handler and its
     default routine with the program in memory, and requires both entries
     to hold that default (`src/core/native_sdk_sci_route.c:163-189`).
   - It saves the default and the vector base in the reader's region (at
     0x534 and 0x538), writes the callback into both entries, and writes
     the cookie (0x530) last.
2. **Nothing binds again.** [code]
   - `sdk_sci_ready()` (`src/loader/retail_async.c:283`) only tests: the
     cookie, the live vector base against the saved one, and both entries
     against the callback.
   - `hook()` (`retail_async.c:314`) arms the serial level only when that
     test holds. No code writes the two entries after the stage.
3. **Monaco US runs its set-up twice in `main`**, at power-on and after
   the intro movies. Five more call sites exist. [program: the study,
   "Monaco US sets up its system twice"]
4. **Every run reaches the hardware initializer.** `sbInitSystem` calls
   `syHwInit` on every run. It calls the heap initializer only while the
   first-time flag is set. [program: `excerpts.txt`, C]
5. **`syHwInit` first clears ICR, IPRA, IPRB and IPRC, then calls the
   vector installer.** [program: `excerpts.txt`, D]
6. **The installer fills the table.** With the interrupt mask at 15, it
   copies the stubs and writes the default, 8C13D07C, into the entries of
   events 0x040 to 0x800 (VBR+0x1C8 to VBR+0x2C0). Both serial entries are
   among them. [program: `excerpts.txt`, F and H]
7. **So after the second set-up** the vector base is the same, the cookie
   and the saved words are intact, and both entries hold the saved default.
   `sdk_sci_ready()` fails, `hook()` leaves the route unarmed, and every
   stream start is declined with no error. [inference from program and
   code]
   - The report agrees: 2337 streams not begun, first error 0, in 2340
     heartbeats. [count]
8. **Which term of the test failed was not seen on the console.** The
   report has no word for it. The program leaves only this one: nothing
   else in it moves the vector base or writes the two entries. [program:
   the study, point 9]

### 1.2 Corrections and additions to the study

**(a) The place.** The study proposed the re-bind in the low reader's
`hook()`. That cannot be built.
- The low reader ends at 8C007DFC and its data runs from 8C007E00 to
  8C007E80, which is its limit: 4 bytes are free. [code:
  `resident-sci.map` of the same recipe]
- It is one source for every reader on the route. A change there changes
  them all.
- The worker has 4 bytes free too. [record: `docs/cdda-f1-pool-table.md`,
  section 10]
- So the re-bind goes where the reader has room and where only the CD
  music reader runs it: the auxiliary's front page. The "F1" sketch for
  Speed Devils came to the same place
  ([cdda-speed-devils-5b-result.md](cdda-speed-devils-5b-result.md)).
  [record]

**(b) Both set-up runs install the same kind of handler.** [program]
- The installer picks the plain or the nesting common handler by its first
  argument (`excerpts.txt`, E).
- `syHwInit` passes two words. Both are 0 in the file
  (`hwinit-table-752.txt`). One routine writes them, 8C127AAC: 0x80000000
  and a stack's top (`excerpts.txt`, B).
- That routine is called once, inside the set-up, only while the
  first-time flag is set, and before the first `syHwInit` (`excerpts.txt`,
  A; `refs-752-mode.txt`).
- So both runs install the nesting handler 8C13CEE8 and the same stub. The
  stage's admission accepts either kind (`native_sdk_sci_route.c:166-182`).
  [code]
- Limit: this rests on literal references. A write through a computed
  address would not show.

**(c) `syHwInit`'s register table touches no register the reader uses.**
It holds 84 pairs, all in the system bus controller. None is a serial,
DMA, port or timer register. [count: `hwinit-table-752.txt`] Its other
callees were not read.

**(d) The default has two writers in the program.** [program:
`refs-752-default.txt`; `excerpts.txt`, F and G]
- The installer's fill.
- The SDK routine that takes a handler off an event's chain. It writes the
  default into that event's entry when the chain is empty.
- So an entry that holds the default means: the SDK holds this event, and
  nobody has registered for it.

**(e) Monaco Grand Prix Racing Simulation 2 (PAL, 17701D) shares the
double set-up.** [program]
- Thirteen routines are in it 0xE0 higher, instruction for instruction:
  `main`, the set-up, `sbInitSystem`, `syHwInit`, the installer, its stubs
  and handlers, the default and the rest (`same-routines-752-950.txt`).
- Its set-up is loaded at seven sites, two of them in `main`. `syHwInit`
  and the installer are each loaded once. Its first-time flag starts at 1
  (`refs-950.txt`).
- It did not run on 11 December. With `2169b7ca8619` it is expected to be
  silent the same way. [inference]

**(f) An earlier rule that this design departs from.** The standalone
reader says: "Once a route has been installed, a changed/reset route is
never overwritten: sdk_sci_ready disables our SCI delivery on loss"
(`src/loader/native_standalone_reader.inc`). [code]
- This spec lifts that rule for one state only: both entries hold the
  saved default at the saved vector base.
- It lifts it in the CD music reader only. The standalone reader keeps its
  rule.

**(g) The same repair was named three times before.** [record]
- "F1" for Speed Devils
  ([cdda-speed-devils-5b-result.md](cdda-speed-devils-5b-result.md)).
- "H2-B" ([cdda-h2-spec.md](cdda-h2-spec.md), 5.12): "when and where to
  put the entries back, and how to leave a game that uses the SCI itself
  alone".
- The second half of "Design B" ([cdda-bd-round.md](cdda-bd-round.md)):
  "again after each refill of the table".
- This spec is that design. Design B's first half, a late first bind, is
  another change and is not designed here.

## 2. The design

### 2.1 The rule

[design]

> When a stream is about to begin, look at the two entries. If the game's
> vector base is the one saved at the bind, and both entries hold the
> default saved at the bind, write the callback into both again. Then arm
> the route as today. In every other case write nothing.

The re-bind adds no new moment to the reader. It adds two table writes at
a moment where the reader already arms the route.

### 2.2 Where and when

- **A stream start is gated on the route in two places only**, the
  take-overs: [code]
  - the music's, `toy_cdda_take_over`
    (`src/loader/toy_cdda_aux_card.inc:147`);
  - the read-ahead windows', `toy_wire_take_over`
    (`src/loader/toy_wire_ahead.inc:524`).
- Each calls the low reader's `hook()` and then tests whether the route is
  armed. In the linked reader these are the calls at 8C423352 and
  8C423870. [count: `hook-sites.txt`]
- **The re-bind takes the place of that one call.** A routine in the front
  page looks, writes if the rule says so, and then calls `hook()` itself:
  always, once, last. [design]
- **Nowhere else.** [design]
  - Not at the two calls of `hook()` under a running stream
    (`toy_cdda_aux_card.inc:286`, `toy_wire_ahead.inc:1080`). The route is
    left alone while a stream of the reader's runs.
  - Not on every visit or heartbeat.
  - Not in the low reader, the worker or the stage.
- **The place is reached after a loss.** In Monaco's 11 December run the
  music's take-over ran 2337 times with the route lost. [count, inference]
- **The state at a take-over.** [code]
  - It is a foreground visit of the auxiliary (`!in_irq`). A visit runs
    with SR.BL set and the interrupt mask at 15 from its entry to its exit
    (`src/loader/native_readahead_aux_entry.S:63-67`).
  - The low reader has stopped behind a block. No stream of the reader's
    runs.

### 2.3 What is checked, in order

[design] Each row is tried only if the rows above it passed. A row that
fails writes nothing to the table and records its cause
([2.9](#29-the-report)). After any row, `hook()` is called as today.

| # | Check | If it fails |
|---|---|---|
| 0 | No stop is recorded yet (cause 6 or 7) | Nothing is looked at |
| 1 | The reader's three words in its region: the cookie is `0x53434931`, the saved default is not 0, and the saved vector base passes `kui_native_sdk_sci_vbr_address()` | WORDS (5) |
| 2 | The live vector base, read once, is the saved one | BASE (1) |
| 3 | The low reader's descriptor proves, and gives the callback (below) | RESIDENT (4) |
| 4 | The two entries, each read once | See below |

Row 3, the descriptor. The stage proved it before the bind
(`vmu_native_sdk_sci_route_stage.inc:51-78`). The routine proves it again
from the installed low reader, because that memory has since been the
game's to reach. Base is `KUI_RETAIL_LOW_RESIDENT_ADDRESS` (8C004000) and
limit is `KUI_RETAIL_LOW_ASYNC_LIMIT` (8C007E80). [code, design]
- The word at base + 36 is a multiple of 4 and lies from base + 40 to
  limit − 20. It is the descriptor's address.
- The descriptor's magic is `0x4b535231`, its version 1, its size 20.
- Its callback is even and lies from base + 40 to below the limit.
- Its region word's address is a multiple of 4 and lies from the
  descriptor's end to limit − 4.
- The region word names this reader's region. The two are compared as
  physical addresses.
- The stage had the low reader's file size for its bounds. The routine has
  the reserved range's limit instead. Its bounds are the same kind and a
  little wider.
- In `2169b7ca8619` the descriptor is at 8C007DE8, the callback is
  8C0072E4 and the region word is at 8C007E14. [count: `aux-room.txt`]

Row 4, the two entries:

| ERI entry and RXI entry | What it is | What is done |
|---|---|---|
| Both hold the callback | The route is whole | Nothing |
| Both hold the saved default | The SDK filled its table again | The re-bind ([2.4](#24-what-is-written)); or FULL (7) at the cap, with nothing written |
| One holds the saved default and the other does not | Not the SDK's fill | Nothing. HALF (3) |
| Anything else | A handler that is neither the reader's nor the default | Nothing. OTHER (2) |

### 2.4 What is written

[design]
- The callback goes into the ERI entry, then into the RXI entry. Each is
  written by `word_publish()` (`src/loader/toy_wire_stream.c:167`): a
  store through the cached address, then a write-back of that cache line.
  Test 104's timer writes its own entry of the same table with it. [code]
- Both entries are then read once through the uncached address.
  - Both hold the callback: the session's count of re-binds goes up by
    one.
  - Otherwise: the default is written back into both, VERIFY (6) is
    recorded, and no re-bind is tried again in this session.
- Then `hook()` runs, unchanged. It finds the route whole, sets `armed`
  to 0x10 and writes the serial level into IPRB (`retail_async.c:314-328`).
  [code]
- Nothing else is written. Not the cookie, the saved default or the saved
  vector base. Not a stub, not IPRA, not any other entry.

### 2.5 Why a pair of defaults is the SDK's own table

[inference from program and code, except where tagged]
- **The live vector base is where the processor enters for every
  interrupt.** If it equals the saved one, the memory there is the live
  table. The bind proved that place clear of the reader's code, stack and
  lease (`native_sdk_sci_route_disjoint`, the same file). [code]
- **The saved default is not a guess.** The bind found it in both entries
  after it had compared the game's stub, its common handler and that
  default routine with the program in memory. [code]
- **A game's own handler is never that address.** In Monaco the default
  is written only by the SDK's fill and by its chain removal
  ([1.2 (d)](#12-corrections-and-additions-to-the-study)). [program]
- **So the re-bind writes on the bind's own precondition.** "Both entries
  hold the saved default at the saved base" is the state the bind
  required before it wrote.
- **Test 104's rule already writes this table on the same evidence.**
  `timer_choose` reads "entry equals the default, at the admitted base" as
  the title's untouched table, and `timer_take` then writes the timer's
  entry (`toy_wire_stream.c:743`, `:783`). `KUI_WIRE_LOST_TABLE` is its
  name for "the title's default in the entry: its table was set up anew".
  [code]
- **What is not proved again.** The stub at VBR+0x600 and the handlers'
  code are not compared a second time. The stage is gone by then, and the
  auxiliary keeps no templates.
  - For Monaco, the same installer in the same mode writes the same stub
    ([1.2 (b)](#12-corrections-and-additions-to-the-study)). [program]
  - The callback is entered the same way by the plain and the nesting
    handler: the bind keeps only the default and the vector base, not the
    kind. [code]
  - For other titles it is an assumption. It is the trust
    `sdk_sci_ready()` places today: it tests the cookie, the base and the
    two entries, never the stub. [code]

### 2.6 What it never does

[design]
- It never writes an entry that holds anything but the saved default. A
  handler of the game's stays.
- It never writes with the vector base moved.
- It never writes more than once for a stream start, never in a loop, and
  never outside a stream start.
- It never writes while a stream of the reader's runs.
- It never writes after a failed read-back, or after 2,047 re-binds in a
  session.
- It never binds a route the stage did not bind first. With no cookie
  there is no re-bind.
- It never changes the reader's three saved words.
- It never changes SR, the vector base or a cache control register.

The reader cannot fight a game over an entry. After a re-bind both entries
hold the callback. Only the SDK's two writers put the default back
[program, for Monaco], so a second re-bind follows a second fill. Against a
handler of the game's the reader stops (OTHER).

### 2.7 Interrupts and caches

- **Interrupts.** The whole visit runs with SR.BL set and the mask at 15.
  No interrupt can fall between the two writes, or between them and the
  arming. The routine changes nothing in SR. [code]
- **The serial level.** While the route is lost the level is 0: `hook()`
  writes it so (`retail_async.c:326-327`), and `syHwInit` clears IPRB as
  well. It goes up again only in `hook()`, after both entries have read
  back. [code, program]
- **The operand cache.** The SDK's handler loads an entry through the
  cached address. `word_publish()` writes through that address and writes
  the line back to memory, as the stage's bind does. [code]
  - The vector base is a multiple of 256
    (`kui_native_sdk_sci_vbr_address`). So ERI at +0x25C and RXI at +0x260
    lie in two different 32-byte lines: two write-backs. [code]
  - The read-back goes through the uncached address. It shows what memory
    holds.
- **The instruction cache.** No action. An entry is never executed: the
  handler loads it and calls the address in it. The callback's code is the
  low reader's and has not changed. [code]
  - The SDK's installer does invalidate the instruction cache, for the
    stubs it copies (it sets bit 0x800 of FF00001C at 8C13CBAC). The
    re-bind copies no code. [program: `excerpts.txt`, H]
- **The stack.** The routine runs on the visit's private stack of 0x700
  bytes. The linked stack audits must pass ([5.3](#53-linked)).

### 2.8 What happens around it

- **The same visit goes on to `kui_wire_start()`**
  (`toy_wire_stream.c:888`). If the serial port or the DMA channel is not
  as the reader needs it, the start fails with error 1, 2 or 3. That error
  is now recorded, because the route is armed. [code]
- **Everything that hangs on `sdk_sci_ready()` comes back with the
  route**, whether it calls the test or reads `armed`: the low reader's
  interrupt-driven reads (`kui_retail_native_demand_wake`), its bounded
  delivery and its check answer (`retail_async.c:786-794`, `:1509`,
  `:1549`). [code]
  - That is the state the reader was built and tested in.
  - For Monaco after its second set-up it is new on the console. The 11
    December run had no route there. [count]
- **A stream that runs while the game sets up again is not re-bound.** Its
  visits call `hook()`, which finds the route lost and leaves the level at
  0, and then poll the stream (`kui_wire_service`). When that stream ends,
  the next take-over binds again. [code]
  - How the music sounds in between was not measured.
- **The timer is not affected.** Monaco holds both spare timers [count:
  `CD T`, state 6], so its streams begin without one, as On-line's do.
- **In every refusal the reader behaves as `2169b7ca8619` does today.**
  `hook()` leaves the route unarmed, the stream start is declined, and the
  game runs on. [code]

### 2.9 The report

[design, except where tagged]
- **No new row.** The worker prints the rows. It has 4 bytes free and must
  keep its bytes. [record]
- **The session's timer memory has spare bits.** `lost[0]` of
  `struct kui_wire_timers` (`include/kui/toy_wire_report.h:527`) holds the
  timers' start bits in bits 0 to 7 and a timer's control shifted left by
  8. A control register uses bits 0 to 9, so the word uses bits 0 to 17.
  [code; inference: the processor's reserved control bits read 0]
- The worker prints that word whole, as `LS` in the row
  `CD T ON OFF ST LS COR CNT` (`src/loader/toy_suite_report_save.inc:441`).
  [code]
- **New use of bits 18 to 31:**
  - bits 21 to 31: re-binds done in this session, at most 2,047;
  - bits 18 to 20: a cause.

| Cause | Name | Meaning | Kind |
|---|---|---|---|
| 0 | | No refusal | |
| 1 | BASE | The live vector base was not the saved one | First refusal |
| 2 | OTHER | An entry held a handler that is neither the callback nor the default | First refusal |
| 3 | HALF | One entry held the default and the other did not | First refusal |
| 4 | RESIDENT | The low reader's descriptor did not prove | First refusal |
| 5 | WORDS | The cookie or a saved word was not as bound | First refusal |
| 6 | VERIFY | The entries did not read back; the default was written back | Stop |
| 7 | FULL | 2,047 re-binds were done | Stop |

- A first refusal is recorded only while the cause is 0. It does not end
  anything: a later pair of defaults is bound again.
- A stop is always recorded and ends re-binding for the session.
- **`timer_look` keeps the new bits.** Its store at the first let-go
  (`toy_wire_stream.c:325`) becomes: keep bits 18 to 31, store
  `(start | control << 8) & 0x3ffff`.
- **The decoder** (`tools/toy_cdda_report.py`, `timers()`):
  - prints the control as `t[3] >> 8 & 0x3ff`;
  - prints one new line only when `t[3] >> 18` is not 0, for example:
    `the serial route: bound again 1 time; no refusal`;
  - so an older report decodes to the same text as before.
- **Reading the raw row.** One re-bind and no refusal shows `LS` as
  `200000`. Two show `400000`. BASE with no re-bind shows `40000`.
- **The report still says TEST 105.** A result is read by the reader build
  its slot names.

### 2.10 The switch and the code's shape

[design]
- **One new recipe switch** in `Makefile.vmu-native-toy-suite`:
  `TOY_ROUTE_REBIND ?= 0`, giving `-DKUI_TOY_ROUTE_REBIND=1`.
  - It needs `TOY_WIRE_WHOSE=1`, and with it `TOY_CDDA_PAGE=1`: the
    session's memory and the front page are theirs.
  - It is declared, guarded, added to `FLAGS`, `NATIVE_FLAGS`,
    `TOY_MOVIE_TEST_FLAGS` and `TOY_WIRE_TICK_FLAG`, and written into the
    config stamp, as `TOY_WIRE_SHUT` is. The "before" build of
    `toy-wire-whose-host-test` filters it out with the WHOSE flags.
  - Off, every recipe gives the bytes it gives today.
  - It is a switch of the whole reader, as each step of this reader has
    been. It is not a title's switch.
- **The code, all under `#if KUI_TOY_ROUTE_REBIND`:**
  - `src/loader/toy_wire_stream.c`: one routine in section
    `.native_ra_front_code`, not static and not inlined, for example
    `void kui_wire_route_hook(struct kui_toy_wire_report *report, const
    void *region, void (*hook)(void))`.
    - It uses the helpers and host seams that are there: `word_read`,
      `word_publish`, `physical`, `vector_base`.
    - It names no symbol of the auxiliary's. All it needs comes by its
      three arguments and by constants. So the front page gains no
      relocation entry.
    - It finds the three saved words at the region's offsets
      `KUI_NATIVE_SDK_SCI_COOKIE_OFFSET` and the two after it
      (`include/kui/native_sdk_sci_runtime.h`). Where it is called, a
      static assertion ties those offsets to the region's `vector600`.
  - The same file, `timer_look`: the masked store of
    [2.9](#29-the-report). The switch-off arm keeps today's line as it
    is: a mutation list names its text
    (`tests/test_toy_wire_stream_mutations.py`).
  - `src/loader/toy_cdda_aux_card.inc` and
    `src/loader/toy_wire_ahead.inc`: in each take-over, the call
    `C.config.ops->hook()` becomes a call of the routine with the keep's
    report, the region and `C.config.ops->hook`. The report is the keep's
    first member, so no offset is added.
  - `include/kui/toy_wire_report.h`: the macro's default of 0, its 0-or-1
    check, an `#error` without WHOSE, the cause names, and the comment on
    `lost[0]`.
  - `tools/toy_cdda_report.py` and the recipe file.
- **Not changed:** `retail_async.c`, the worker's files, the stage's
  files, the linker scripts, the lease, K-UI.

## 3. Reach and preservation

### 3.1 Who carries the route today

[code, record]
- The route's recipes build on one another, from
  `Makefile.vmu-native-sdk-sci-route` up to `Makefile.vmu-native-toy-suite`.
  Every reader they build holds the same low reader source, with the same
  `sdk_sci_ready()`, and binds once.

| Reader | Build | Carries the route | Changes here |
|---|---|---|---|
| CD music reader | `2169b7ca8619` | Yes | **Yes: a new build** |
| Installed dual | `f8807cb16561` | Yes | No |
| Test 84's dual | `4abc63b0cc58` | Yes | No |
| Standalone New (Background New, CD music Off) | `e5af01888606` | Yes, by its own late bind | No |
| Physical root and the Windows CE readers | | No | No |

- The other three lose the route the same way when a game fills its table
  again. [inference: one source]
  - For them the loss costs speed: reads go on in the foreground. It
    silences nothing. Not measured.
  - Only the CD music reader has a stream that cannot fall back: the
    music's.
- **They do not get the change in this step.** [design]
  - The low reader they share has no room, and they have no front page:
    that page is the CD music recipe's.
  - `f8807cb16561` stays as it is while its console baseline is pending
    (AGENTS.md, the console measurement checkpoint).
  - One behaviour change goes in at a time, with a console comparison
    before the next.
  - The gap is recorded here as a shared one. Whether to close it for the
    other readers is the owner's to decide, after this round.

### 3.2 What changes

- **One file on the card:** `KUI/apps/games/retail-native-cdda.kui`.
- **Inside it:** the auxiliary's image, its relocation record and the
  build label. The stage's source is the same; the stage holds the
  auxiliary, so its bytes differ there.
- **Not:** K-UI, any other reader, the updater, the worker, either low
  reader, the lease's size or its place.
- The CD music reader stays manual-copy only, with no updater catalog
  entry. [record: AGENTS.md]

### 3.3 Every title on the route, and no count of the 426

- **The rule applies to every title the CD music reader starts.** There
  is no title list, no K-UI row and no option. [design]
- **Why that is safe by default.** [inference]
  - It writes in one state only: the saved vector base, both entries
    holding the saved default, the cookie present. In that state today's
    reader has lost its route for good.
  - A title whose table is never filled again never meets the write. For
    it the change is the look: a few dozen instructions at a stream start.
    [estimate]
  - In every other state nothing is written, and the reader behaves as
    today.
- **What does change for a title whose table is filled again.** After the
  fill the reader has its route back: the music's stream, the windows and
  the interrupt-driven reads, as before the fill. That is the designed
  state. For these titles it is new on the console. [inference]
- **Titles known by reading to fill the table again:** [program, record]
  - Monaco Grand Prix (US) and Monaco Grand Prix Racing Simulation 2 (PAL,
    17701D): the second set-up ([section 1](#1-the-finding)).
  - Boku Doraemon, the Rayblade trial, Rayblade and Sengoku Turb F.I.D:
    each start again through H2-A's handler
    ([cdda-h2a-delivery.md](cdda-h2a-delivery.md), "The SDK vector
    table"). On 9 December Doraemon and Rayblade played with no page, and
    neither asked for a CD track
    ([cdda-h2a-result.md](cdda-h2a-result.md)). With the re-bind their
    windows come back after a start again, and their music if they ask
    for it.
  - Speed Devils (US): its mode change. The owner shelved its CD music
    ([shelved.md](shelved.md)). It is not in this round.
- **The count over the 426 programs was not run.** [design]
  - The decision does not depend on it. The rule is inert outside its one
    state, whatever the number.
  - A count of the installer would not answer the question either. Every
    SDK program holds one installer. Whether it runs twice is the game's
    own call flow, and no existing tool follows that.
  - So there is nothing to run again. A study of the call flow across the
    corpus would be a step of its own: ask the owner first.

### 3.4 Accepted behaviour kept

[record: AGENTS.md, `docs/accepted-progress.md`,
`docs/global-launch-policy.md`, `docs/shared-loader-vmu-regressions.md`]
- **The delivered `f8807cb16561` and its cohort keep their bytes**,
  proved by rebuilding ([5.4](#54-bytes)).
- **No title-specific opt-in** is added.
- **The read paths are untouched:** block batching, every card block's
  CRC check and the stage's cold code. The stage's source does not change.
- **Memory the game could reach is not trusted.** The descriptor is proved
  again before its callback is used ("Bootstrap code carried across a
  guest lifetime").
- **The lease keeps its size and place** (AGENTS.md, "A reader's lease can
  starve the game").
- **VGA.** The reader's stage holds the VGA code. The built file is
  checked ([5.5](#55-k-ui-vga-and-the-standing-steps)).
- **No menu, start-up, branding or updater change.**
- The new build is not accepted until its console round. Until then
  `2169b7ca8619` is the accepted CD music reader.

## 4. Room

| Where | Today | The change | To stay as today |
|---|---|---|---|
| The auxiliary's front page | 0x5D8 of 0x1000 bytes used: 2,600 free [count] | The routine, about 200 to 260 bytes, and a few in `timer_look` [estimate] | Far inside |
| The auxiliary's main code and constants | End at 8C4277A4; the image is padded to 8C4277C0 [count] | Two call sites, about 16 to 24 bytes [estimate] | At most 27 bytes keep the image at 30,656 bytes |
| The relocation record | 325 entries, 2,672 bytes, then 16 zero bytes before the next part [count] | One 8-byte entry for each call site's literal: 2 [estimate] | At most 2 entries keep the next part in place [inference] |
| The record's entries in the front page | 1 [count] | 0 [design] | 1 |
| The visit's private stack | 0x700 bytes | One more frame | The linked audits |
| The low reader | 4 bytes free [code] | 0 | |
| The worker | 4 bytes free [record] | 0 | |
| The stage | Ends at 8CED4FA8 [record] | The same end, if both limits above hold | |
| The lease | | 0 | |

- **If the image or the record outgrows its limit**, what lies behind it
  in the stage moves by 32 bytes, and the stage ends at 8CED4FC8.
  [inference from the 32-byte alignment]
  - That is allowed. It then owes one host comparison: round 3's placement
    of the 426 programs at the old and the new end
    ([5.3](#53-linked)).
  - Do not bend the code to force the fit.
- **Nothing was compiled.** The sizes are estimates.

## 5. Checks (these and no more)

By the owner's standing request of 5 December: these checks and one
independent read. Anything more is asked for first.

### 5.1 Commits

1. **The re-bind:** the switch, the routine, the two call sites, the
   report bits, the decoder, the host tests and the linked check. One
   behaviour change.
2. **The reader-inputs record:** `reader_inputs_sha256` in
   `config/distribution.json`
   (`python3 tools/stage_distribution.py --print-reader-inputs`), in its
   own commit as before.
3. **Evidence and the delivery record:** documentation only.

Before commit 1, verify Main's head and merge it if it moved (AGENTS.md,
"VGA in native reader tests").

### 5.2 Host tests

These are authored models. They are not console runs.

- **The routine alone** (`tests/test_toy_wire_stream.c`), one scenario for
  each row of [2.3](#23-what-is-checked-in-order) and
  [2.4](#24-what-is-written):
  - the route whole: no table write, count 0, cause 0, `hook` called once;
  - both entries default: two writes, ERI first, then `hook`; count 1;
  - a second fill: count 2. A timer let go afterwards keeps bits 18 to 31
    and stores its own bits below them;
  - BASE, OTHER, HALF both ways, WORDS (no cookie; default 0; a bad base)
    and RESIDENT (each bound, the magic, the version, the size, an odd
    callback, another region): no write, the cause recorded, `hook` called
    once;
  - a first refusal stays when another follows, and a later pair of
    defaults is still bound again;
  - VERIFY: the read-back differs. The default is back in both entries,
    the cause is 6, and the next pair of defaults is not written;
  - FULL: at 2,047 nothing is written and the cause is 7.
- **The reader as a whole** (`tests/test_toy_wire_integration.c`, and the
  music's card tests, `toy-cdda-card-host-test`):
  - after a fill, a window's stream begins in the same visit with no
    decline; so does the music's;
  - the first stream start after a fill binds again, whichever it is;
  - a fill under a running stream: no table write until that stream ends,
    then the re-bind at the next take-over;
  - every scenario that exists passes unchanged with the switch on, with
    count 0 and cause 0.
- **Fixture notes.** [code]
  - Today the fixture's table holds the default in every entry, the two
    serial entries too, and the low reader's seam keeps its own view of
    those two. With the switch on, both seams must show one pair of words,
    and that pair starts as the callback. Otherwise every scenario would
    count a re-bind.
  - The low reader's entry word, its descriptor and its region word must
    be modelled. An unknown read stops the fixture.
  - On the host the callback is a host address. The proof's comparisons
    stay real there; only its two bounds come from the fixture.
  - The uncached read-back must read the same model words.
  - The scenarios that exist compare `lost[0]` with the unmasked control.
    They hold as they are while the modelled control stays within bits 0
    to 9. One that models a wider control masks its expectation under the
    switch.
- **`toy-wire-whose-host-test`** stays as it is. Its "before" build
  filters the new flag out.
- **The decoder:** `toy-cdda-report-tool-test` and
  `toy-cdda-report-whose-test`, with one case for the new line. And this
  must stay silent, as it is today:

      python3 tools/toy_cdda_report.py docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/STREAM.TXT \
        | cmp - docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/report-decoded.txt

- **No mutation testing**, by the owner's word of 8 December. [record:
  `docs/cdda-h2-spec.md`]

### 5.3 Linked

- **`toy-wire-linked-check`** on the recipe with `TOY_ROUTE_REBIND=1`: the
  layout, the relocation through the production loader, and both stack
  audits.
- **One new linked check** on the built auxiliary, on the pattern of the
  evidence folder's `hook_sites.py`: [design]
  - the routine lies in the front page, 8C420000 to 8C421000;
  - the record still has exactly one entry in the front page;
  - the routine is called from exactly two places, inside `toy_cdda_fill`
    and `toy_ahead_pump`;
  - the two calls of the table's `hook` under a running stream are still
    there, and so is the one `unhook`;
  - the routine holds no `ldc` and one `stc vbr`;
  - the image is 30,656 bytes, the record at most 2,688 bytes, and the
    stage ends at 8CED4FA8.
- **If that last line fails**, the stage has a new end. Then run round 3's
  placement once at each end and compare them, as the last comparison of
  `docs/evidence/cdda-bd-round/compare.sh` did for 8CED4D28 and 8CED4FA8:

      python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py REPO BUNDLE HARNESS old.json 1ff 8ced4fa8
      python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py REPO BUNDLE HARNESS new.json 1ff NEW_END
      python3 -I -B docs/evidence/cdda-bd-round/same.py old.json new.json "stage end NEW_END vs 8ced4fa8:"

  The bundle and the harness are round 3's
  (`docs/evidence/cdda-bd-round/README.md`). The linked check then expects
  the new sizes, and the delivery record says so.

### 5.4 Bytes

- **The control.** The recipe at label `2169b7ca8619` with the switch off
  gives the delivered bytes (`a53928f7…8b35b8da`), before and after
  commit 1.
- **The other readers.**
  `SCRATCH=… bash docs/evidence/cdda-f1-round-1/readers.sh BEFORE AFTER rebind`
  rebuilds, before and after: the control, the installed dual
  `f8807cb16561`, Test 84's dual `4abc63b0cc58`, the physical root and the
  24 Windows CE recipes. Each must give the same bytes. [record: the
  script]
  - It does not build the standalone New reader. That reader has no
    auxiliary, and every changed line sits behind a macro that only the
    toy suite's recipe defines. [inference]
- **The new file against the control, part by part:**

      python3 docs/evidence/cdda-sci-route-rebind-2026-12-11/parts_in_module.py NEW.kui \
        2169b7ca8619 NEW_LABEL CONTROL/resident-sci.bin CONTROL/resident-legacy.bin \
        CONTROL/native-worker.bin CONTROL/native-worker.reloc

  Expected: the low readers (five copies in the file) and the worker's
  image differ in the label only. The worker's record differs in its hash
  words only (bytes 0x24 to 0x48). The auxiliary's image and record are
  the new ones.

### 5.5 K-UI, VGA and the standing steps

- **K-UI does not change.** Run
  `python3 tools/check_gui_lines.py --installed-has b11dd6bf`: the two
  Monaco discs need K-UI's start-up pool rows, which `70cec325e38a` holds.
  `docs/gui-lines.json` is not changed.
- **VGA:** `python3 tools/check_native_test_vga.py BUILD` and
  `make test-game-vga` on the new build.
- **K-UI's production admission of the new file's bytes:**
  `make test-games-native-cdda-route CDDA_READER_MODULE=NEW.kui` with
  K-UI's source at `70cec325e38a`, and `tools/runtime_package.py verify`.
- **F-1's rows against the new file:** `admits` with the seven `.wire`
  files, as in `docs/evidence/cdda-f1-round-1/README.md`. Rows 752 and 950
  are the two Monaco discs.
- **Round 3's standing tests on the new build:**
  `tests/test_stage_hook_putback.py`, `tests/test_stage_memory_fit.py`,
  `tests/test_stage_low_keep.py`, `tests/test_stage_distribution.py` and
  `docs/evidence/cdda-unreal-round-2/stack_depth.py`.
  - `tests/test_stage_tv60.py` fails falsely on `2169b7ca8619`
    (`docs/cdda-bd-round.md`, "One test fails, and it is the test").
    Expect the same failure with the same text. Anything else is a
    finding.

### 5.6 The independent read

One read, by a fresh agent on the session model, of commit 1 against
[section 2](#2-the-design): the order of the checks, the two writes and
their read-back, what is never written, and the report bits. Its findings
go into the delivery record. No second pass without asking.

## 6. Delivery

[design; record: AGENTS.md, "Required delivery path"]
- **A manual-copy ZIP with the reader only.** Name:
  `KUI-CD-Music-Route-Rebind-Round-1-<DDMMMYYYY>-<HHMM>-CST-<reader build>.zip`,
  in America/Chicago time (CST or CDT as it applies). The reader build is
  commit 1's first 12 hex digits.
- **Contents:**
  - `KUI/apps/games/retail-native-cdda.kui`, the new reader;
  - `KUI/SURVEY/STREAM.TXT`, blank (`tools/toy_survey.py blank`);
  - `CONTROL/KUI/apps/games/retail-native-cdda.kui`, `2169b7ca8619`, to go
    back;
  - a README, an inventory of what changed and what stays, and the sums,
    as in the earlier ZIPs.
- **Not in it:** K-UI, a KUP, a bank, a selection record, settings, saves,
  game data.
- **The README's first step:** the owner confirms that the Diagnostics
  page's first line reads `K-UI V2.0.0 SD runtime 70cec325e38a`. No photo
  is asked for. Each game's report slot then names the reader that ran.
- **Records the docs commit touches:** the delivery record;
  `docs/accepted-progress.md` once the console has spoken; and one line
  each where this repair is still named as open
  ([shelved.md](shelved.md), Speed Devils' row;
  [cdda-h2-spec.md](cdda-h2-spec.md), H2-B; and wherever Design B's
  second half is listed as open).

## 7. The console round

### 7.1 What to run

Settings: Background loading New, CD music On, Virtual VMU Off. A cold
boot before each disc.

| Run | Disc | What to do | Why |
|---|---|---|---|
| 1 | KOF Dream Match 1999 (US) | As on 11 December | The control: a title whose table is not filled again |
| 2 | Monaco Grand Prix (US, 17701N) | Through the intro movies to the menu. Start a race. Go back to the menu | The game of the finding |
| 3 | Monaco Grand Prix Racing Simulation 2 (PAL, 17701D) | The same | It holds the same code [program]. It did not run on 11 December |
| 4, if the owner has time | Boku Doraemon | Into a stage, then A+B+X+Y+Start, as on 9 December | The start-again path, where the re-bind also acts. It asks for no CD track, so there is no music to judge |

- The PAL disc has no TV 60 Hz entry. Its picture may shift or roll on
  the owner's TV, as PenPen (PAL) did. That is not the reader. [record]

### 7.2 What success looks like

For runs 2 and 3, against slot 005 of 11 December [count]:

| In the decoded report | 11 December | Success |
|---|---|---|
| The slot's reader build | `2169b7ca8619` | The new build |
| The new line, "the serial route" | Not there | Bound again 1 time or more, with no refusal and no stop |
| Streams not begun | 2337 | 0, or a few |
| First error | 0000 | 0000 |
| Card blocks handed on | 0 | More than 0 |
| Key-ons | 0 | 1 or more |
| The output | priming | playing or silent |
| Music in the report | None (1 KiB of audio) | Seconds of music |
| What the owner hears | No music | Music in the menu, and again after the race |

- **Skips are expected.** Both Monaco programs hold TMU1 and TMU2, so
  their streams begin without a spare timer, as On-line's do. On-line's
  music ran dry 4.6 to 9.5 times a minute on 11 December. [count]
  - Music that plays with dry rings is this round's success. The skips
    belong to the later study of streams without a timer.
- **Run 1:** as on 11 December (92.4 s of music, 0 rings dry). The new
  line is not there.
- **Run 4:** the game comes back with no page, as on 9 December. The new
  line is expected to show a re-bind, if a stream start follows the start
  again. [inference]

### 7.3 Reading a stop

"A diagnosis" below means the strongest model at max effort. It uses the
owner's usage of that model: ask first.

| What the screen or the report shows | What it means | Then |
|---|---|---|
| The slot names `2169b7ca8619` | The new file was not copied, or CONTROL was | Copy it again |
| Monaco silent; streams not begun in the thousands, as on 11 December; no new line | The re-bind is not in the file that ran | Check the slot's build and the linked check |
| Monaco silent; streams not begun 0; no new line | No stream start was tried: not the route | The card's and the output's rows (`CD C`, `CD O`) |
| The new line says BASE | The game's vector base moved. The study found no such code | A diagnosis |
| It says OTHER | An entry holds a handler that is neither the reader's nor the default: the game or its SDK has taken a serial event | Nothing is to be written there. A study of who wrote it |
| It says HALF | Only one entry was filled: not the installer's fill | A study of the writer |
| It says RESIDENT | The low reader's descriptor did not prove: its memory changed in play | A diagnosis. Compare with the hook put-back's line |
| It says WORDS | The cookie or a saved word is gone: the reader's region was written | A diagnosis |
| It says VERIFY | The entries did not take the write | A diagnosis |
| It says FULL, or the count is in the hundreds | The game fills its table over and over | Read which of the set-up's call sites run in play |
| Bound again, still silent, first error 0001, 0002 or 0003 | After the set-up the DMA channel (1), the serial port (2) or the first receive (3) is not as the reader needs it | Decode the detail (`src/loader/toy_wire_stream.h`). A study of what `syHwInit`'s other callees write |
| Bound again, card blocks handed on, 0 key-ons | The card stream runs; the output does not start | The output's rows (`CD O`), not the route |
| Music with skips | Expected: no spare timer | The later study |
| Music stops after a race or a mode change | A fill under a running stream, or a refusal: the new line says which | Read the line and the stream's rows |
| Play is laggy from the menu on, and not with CONTROL | The windows and the interrupt-driven reads are back after the re-bind. On-line was "laggy" with them too | Note it. Compare with CD music Off |
| A hang or black screen, only with the new reader | The lease is unchanged, so read [lease-starves-pool.md](lease-starves-pool.md) first, then try CONTROL | A diagnosis |
| The reader's page, code `0x100` | The exit stop or the disc dispatch's stop, as before | Compare with CONTROL on the same disc |
| KOF shows the new line, or plays differently | A finding: the change was not inert for it | Go back to CONTROL. A diagnosis |
| Run 4 stops on a page after its start again, and not with CONTROL | The route back after a start again is new on that path | Go back to CONTROL. A diagnosis |
| K-UI refuses before launch | The row check on the console's copy of the file | Compare the file's size and hash with the row |
| A distorted or rolling picture on the PAL disc | The TV's 50/60 Hz, not the reader | Judge the music by ear |

### 7.4 What the round decides

- **Monaco plays music:** the mechanism is confirmed on the console and
  the re-bind holds. The new build becomes the CD music reader
  (`docs/accepted-progress.md`). Next, in the owner's order: the study of
  streams without a timer, if the skips are heard. H2-A's titles are
  expected to need no further change for their music after a start
  again; a run of one that asks for a CD track would show it. [inference]
- **Monaco is silent with a cause:** the table names the study. The
  reader stays `2169b7ca8619`.
- **KOF changes:** the rule was not inert. Go back to CONTROL before
  anything else.

## 8. Cost, model and effort

[estimate; record: AGENTS.md, the owner's standing request of 1 December]

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Commit 1 from this spec: the code, the host tests, the linked check, the decoder | The session model | High | Off |
| The checks of 5.3 to 5.5, the reader-inputs record, the package, the delivery record | The session model | Medium | Off |
| The independent read (5.6) | The session model, a fresh agent | High | Off |
| Reading the console result, if it is a success or a listed stop | The session model | Medium | Off |
| An unlisted stop, or a row that says "a diagnosis" | The strongest model | Max | Off |

- **Size of the build.** About 100 lines of C, 20 of the recipe, 10 of the
  decoder, and the host scenarios. One session. The longest step is
  `readers.sh`, which rebuilds the other readers twice.
- **The strongest model is not needed for the build.** If a step turns
  out to need it, that step uses the owner's usage of that model and
  needs the owner's go-ahead first. Nothing is started by this spec.
- **The fallback of [5.3](#53-linked)** (two placement runs over the 426
  programs) is medium effort on the session model, and only if the stage's
  end moves.

## 9. Not established

- **Nothing was built or run.** No reader, no K-UI, no host test, no
  console run.
- **Sizes.** The routine's bytes, the call sites' bytes and the record's
  growth are estimates. Whether the stage's end stays at 8CED4FA8 is not
  known until the first build.
- **Which term of the readiness test failed on the console.** The 11
  December report has no word for it. The reading of the program leaves
  one answer; the new line will show it.
- **The stub is not compared again at a re-bind**
  ([2.5](#25-why-a-pair-of-defaults-is-the-sdks-own-table)). For Monaco
  the program settles it. For other titles it is an assumption.
- **A stream that runs while the game sets up again.** It stays polled
  until it ends. Whether polling keeps the music going, and for how long,
  was not measured. The two calls under a running stream are left as they
  are on purpose.
- **Whether the stream's own start checks pass after Monaco's second
  set-up.** `syHwInit`'s register table is clear of the reader's registers
  [count]. Its other callees (8C13D140, 8C12CBF4, 8C114CF8) and the
  set-up's shutdown (8C0CD92A) were not read for serial or DMA use.
- **TMU0.** `syHwInit` ends by starting it again. What that does to the
  reader's clock profile and to the music's timing was not measured.
- **Monaco's dry rings.** With no spare timer its music is expected to
  skip. How much is not known.
- **Which of Monaco's five other set-up call sites run in play, and how
  often.** The count of re-binds may grow during a session.
- **The state after a fill with the route whole has never run on a
  console**, on any title: Monaco, H2-A's four, Speed Devils.
- **Writes through computed addresses.** The search for writers of the
  default and of the installer's two argument words follows literal
  references only.
- **The timer control's reserved bits** are taken to read 0. [inference]
- **The 426 programs** were not counted
  ([3.3](#33-every-title-on-the-route-and-no-count-of-the-426)).
- **The other readers on the route** keep the same loss. Its cost in
  speed was not measured.
- **The late first bind** (Design B's first half, for F1 Racing
  Championship and four more) is not designed here.
- **The PAL program** was compared with the US one routine by routine. It
  was not read on its own beyond that and its references.
- **`build/bd-c2`'s worker is not the delivered worker.** Nothing here was
  read from it. The worker's 4 free bytes are from the record.
- **No independent review of this spec.**

## 10. Running the evidence again

- The evidence folder's README has every input with its size and SHA-256,
  every script, and the exact commands.
- The two game programs are the owner's and are not in the repository.
  Run the scripts that read them with `python3 -I`, from outside the game
  folders.
- `build/bd-c2` is a build directory and is not in the repository. A
  clean build of the delivered recipe
  (`docs/evidence/cdda-bd-round/build.sh`) gives the same files to read.
- One check was run on repository files only, and is named in
  [5.2](#52-host-tests): today's decoder gives the kept decoded report of
  11 December byte for byte.
