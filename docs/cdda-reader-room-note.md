# CD music reader: where its next bytes come from

Design note of 4 December 2026 (step B3 of
[the coverage plan](cdda-coverage-plan.md)). No build was made and nothing
was delivered for it. Every size below was measured in the delivered Test 102
reader (`b2d83178c68f`, the bytes on the owner's card, rebuilt and matched by
hash) unless it says otherwise. Labels: [build] measured in the linked files,
[code] read in the source, [inference] reasoned and not yet measured,
[record] taken from an earlier record.

**Corrected the same day** by the written spec this note asked for,
[Test 103 (spec)](cdda-background-test-103.md). The short answer and the
order stand. Three statements under source 2 were wrong; each is corrected
in place and marked:

- the auxiliary does not move down a page: it gets the freed page as a
  front page for code, and everything it has today stays where it is;
- its EDC table could not have been placed clear of the block buffers one
  page lower;
- the two small low readers do not stay byte for byte: six numbers change
  in each.

**Built the same day** as Test 103, not yet run on a console
([as built](cdda-background-test-103.md#as-built-4-december-2026)). Both
stand-ins held: the worker has 5,824 bytes free after them and 1,728 after
the page move; the front page has 4,084. The estimates below are left as
they were written.

## Short answer

The reader is full: its auxiliary part, where both owed rules belong, has 15
bytes left, and its worker part 224. But the worker still carries about
5.6 KB of memory for the virtual VMU, which this reader never uses. Taking
that out, and moving the line between the worker and the auxiliary down by
one 4 KiB page, gives the auxiliary a whole page of code room. It needs no
new K-UI, takes nothing from the loading window and changes nothing the
reader does. It is one module-only round, checked on the seven regression
games.

That page is enough for the two owed rules and several fixes after them. The
other sources (a thinner report, a larger lease, a page of the loading
arena) stay in reserve, in that order.

## The reader as it stands [build]

The reader lives in 0x47000 bytes (290,816) that K-UI takes from the game's
memory. The installed K-UI admits exactly that size for this file and checks
nothing about how the inside is divided
(`include/kui/native_background_route.h`,
`include/kui/native_dual_reader.h`) [code]. So the inside can be rearranged
by a reader file alone, as Test 84 did once.

| Part | Place in the 0x47000 | Size | Used | Free |
|---|---|---:|---:|---:|
| Worker (the music's output, the game's hooks, the report) | 0x00000 to 0x12000 | 73,728 | code 46,644, constants 2,388, variables 21,280, its stack 3,072 | **224** |
| Map of the disc and the shared state | 0x12000 to 0x13000 | 4,096 | 4,064 | 32 |
| Auxiliary, first page (its variables) | 0x13000 to 0x14000 | 4,096 | 4,064 | 32 |
| Auxiliary, code (the card stream, the loading window, the music's supply) | 0x14000 to 0x19900 | 22,784 | 22,769 | **15** |
| Auxiliary, its stack | 0x19900 to 0x1a000 | 1,792 | deepest path 1,096; the check asks half again, 1,644 | 132 |
| Arena: loading window of 62 sectors | 0x1a000 on | 145,824 | all | 0 |
| Arena: stream state, two block buffers, tables | | 4,704 | 3,868 | 836 in two gaps |
| Arena: kept counters (the report's numbers) | | 1,024 | 988 | 36 |
| Arena: the music's ring | to 0x47000 | 32,768 | all | 0 |

The gaps in the arena hold data only, never code, and exist because the
buffers are placed on chosen cache lines (Test 76).

## What will ask for room

- The timer rule and the EDC rule (plan, 1c): both in the auxiliary's code.
  Their sizes are not known before they are written. For scale: Test 100's
  rule for Toy Commander's table is 212 bytes [record].
- Fixes from the sweep. A rule for another AUDIO64 game's port picker goes
  in the worker, as Toy Commander's did.
- Group B's check (round 1) is K-UI's, not the reader's: the worker already
  hooks the exits K-UI gives it [code]. It asks for little or nothing here.
- A heartbeat for games without the Maple hook (group D) touches the small
  resident readers, which have 0 and 32 bytes [record, 29 November study].
  That is a separate room question and not solved by this note.

## The sources, weighed

### 1. The virtual VMU's memory the reader never uses: about 5.6 KB, worker

The worker is built from the same source as the combined VMU worker. In
this reader the VMU code is compiled out, but two of its memory blocks are
still there [build, the linked symbol table]:

| Block | Bytes | What uses it in this reader [code] |
|---|---:|---|
| `durable_card`, the saved card's state | 4,160 | Set to zero at start. After that only read, a few of its fields, all of them still zero. None of the functions that write it is linked |
| `overlay`, the card's reply state | 1,452 | Set up once at start; two fields read |

A stand-in for each, holding only the fields that are read, frees about
4,100 bytes for certain and about 1,400 more if the second holds up in the
build [inference until built]. The reader's behaviour does not change: the
same zeros are read from a smaller place.

### 2. Move the worker's end down a page: the auxiliary gains 4,096 bytes of code

With source 1 the worker fits in 0x11000. The map page then starts one page
lower, and the page that comes free between it and the auxiliary becomes a
front page of the auxiliary, for code. The auxiliary's variables, code and
stack and the arena stay exactly where they are. After it: about 4,080
bytes of code room in the front page; worker about 230 free, or about 1,600
if the second block of source 1 holds [inference].

*Corrected.* This note first had the whole auxiliary start one page lower
and its code run one page longer. That fails the cache gate below.

What the design must settle before it is built:
- **Cache lines.** The stream's block buffers and tables sit on chosen lines
  of the console's 16 KiB data cache, clear of the auxiliary's stack. The
  auxiliary's variables are reached without the cache, but its 2,048-byte
  EDC table is read through it. One page lower, that table would share
  lines with the second block buffer and the end of the tables [code, worked
  from the offsets]. *Corrected:* this note said the table could be placed
  in its page so that it does not. It cannot: one page lower, at most 1,536
  bytes of that page's lines are clear of the buffers and tables, and the
  table is 2,048. So the auxiliary stays where it is and gets the page in
  front. The map page moves onto the stack's lines; the spec has what is
  read there through the cache and what that costs.
- **The fixed numbers.** The worker's span, the map's and the shared
  state's offsets, the auxiliary's offset, span and code extension, the
  linker's allowed values and the build-time checks that tie them
  (`include/kui/vmu_native_background.h`,
  `include/kui/native_readahead_layout.h`,
  `src/loader/native_readahead_aux.ld`, the two recipes).
- **The start-up proofs.** The stage's checks of each part's bounds and
  entry, the relocation spans, and the uncached addresses of the shared
  state and the mail.
- **Proof that nothing else moved.** With both switches off the build must
  be Test 102's bytes. With them on, the stage's VGA code must be
  unchanged, and the linked checks, the stack bound and
  `make test-game-vga` must pass. *Corrected:* this note also asked for
  unchanged low readers. Each holds the place of the map and of the shared
  state as numbers of its own, so six words change in each, and nothing
  else; the spec's check is exactly that.

### 3. The auxiliary's stack: 128 bytes at most. Not worth taking

The deepest path is 1,096 bytes and the check wants half again, 1,644 of
the 1,776 usable [build, `tests/test_toy_cdda_stack_bound.py` on the
delivered build]. One step of 128 bytes could go to code. It would leave no
margin for any new rule that calls one level deeper. The worker's own stack
is the game's interrupt path and is left alone.

### 4. A thinner report: about 3 KB, worker. In reserve

The worker formats the report's text and its on-screen pages: up to 2,564
bytes of code in three routines and about 1 KB of words [build; the words
from the 29 November study]. Saving the raw numbers and letting
`tools/toy_cdda_report.py` write the text on the computer would free most
of that. The cost: no report pages on the television, and a changed report
file, so the host tools and their tests change too. Worth doing when the
worker fills again, not before: the reports are how every round is read.
The everyday build without reports (plan, Everyday use) frees more, about
6 KB [record].

### 5. A larger lease: any size, but a new K-UI and every game pays. In reserve

The installed K-UI refuses any other size [code], so this rides only with a
K-UI that is being built anyway (round 1). By K-UI's own rule no game now
offered would be refused for a lease a few pages larger: its pool rule
passes pools of 4 MiB and more and already refuses the small ones [record;
no game's pool size is recorded]. But each page comes out of every game's
own memory, and no game's margin is known until it runs. A larger lease
would mean the regression set and the sweep again. Use it only when sources
1, 2 and 4 are spent.

### 6. A page of the arena: last

The arena is exactly the 64-sector staging, the kept counters and the 32 KiB
ring. A page from it means either a shorter staging, which sends the
largest requests of every game down the slow path, or a smaller ring, which
is the music's reserve against dry rings. Either is a change in what the
reader does and needs its own round with loading and dry rings compared.

### Counted so no one counts them twice

- About 2.9 KB of the auxiliary's code serves only Toy Commander's movies.
  Toy Commander is in the regression set; it stays.
- The EDC table could be halved (1,024 bytes of data, not code) at the cost
  of slower checking of every window sector. Not proposed.

## Proposed order

| # | What | Kind | Effort |
|---|---|---|---|
| 1 | The room round: stand-ins for the two VMU blocks (one commit), then the page move (a second commit). Reader file only. The delivered file has both; its `CONTROL/` file has the first only, so a fault can be told apart in the same sitting | No change in what the reader does. Console: the seven regression games, reports compared with Test 102's | Written spec and cache-line reading: strongest, max. Build from the spec: high. Packaging and records: medium |
| 2 | The timer rule ([spec](cdda-background-test-104.md), written 5 December) | One behaviour change, its own round | As the plan |
| 3 | The EDC rule ([spec](cdda-edc-rule-study.md), written 5 December and corrected the same day: its room is not measured; the first form took 72 bytes of the auxiliary's main code and its row 96 of the worker's room, on a prototype) | One behaviour change, its own round | As the plan |
| Later | The thinner report, when the worker is short again | Changes the report file | High |
| Last | A larger lease with a K-UI already being built; then the arena | See above | Strongest, max for the decision |

The room round should not be delivered while the sweep is running: the sweep
is read against Test 102's file. It fits after the sweep's reports are read
(B1), and before the first fix that needs auxiliary code.

## Not established

- That the `overlay` stand-in frees its 1,452 bytes: read in the source,
  not built.
- What the page move does to cache behaviour on the console. The spec's
  layout takes one clash out and adds a smaller sharing, on paper; only the
  regression games' lost-byte and re-read rates can confirm it.
- The size of the two owed rules.
- Any game's memory margin under a larger lease.
- Room for a heartbeat in the small resident readers (group D).

## Scope (AGENTS.md)

Games loading paths only. The room round changes no K-UI, menu, updater or
startup code, and leaves `f8807cb16561` and every installed reader as they
are. It is two source commits with no behaviour change, delivered as one
manual-copy reader file against K-UI `8e1161da2808`, with Test 102 as the
measured baseline.
