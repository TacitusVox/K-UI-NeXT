# Test 103 (spec): room in the CD music reader

Status: **passed on the console, 5 December 2026: the measured baseline.**
Built and delivered 4 December. The owner ran the delivered file on the
seven regression games: "I didn't notice anything different". Nine reports,
all from build `f32be88a41f8`: no ring run dry, no play refused or lost, no
first error, the new page's probe passed at every launch, and the rates
beside Test 102's show no shift
([reading](evidence/cdda-background-test-103/console-2026-12-05/rates.txt)).
`CONTROL/` was not needed. Still not measured: the reader's own start-up
time, which the timing files do not cover.
The spec below was written first, the same day, with nothing built; it is
kept as written, and [As built](#as-built-4-december-2026) says what the
build measured and where it departs from the spec's wording. It is the
written spec the [room note](cdda-reader-room-note.md) asked for (step B3
of [the coverage plan](cdda-coverage-plan.md)), for the CD music reader at
`KUI/apps/games/retail-native-cdda.kui` and the installed K-UI
`8e1161da2808`. The measured baseline is Test 102 (`b2d83178c68f`).

The owner, 4 December 2026: "Go ahead with the room round. Stop after
writing the spec", and then: "Go ahead and build test 103 from the spec".

Labels: [build] measured in Test 102's delivered files (rebuilt and matched
by hash), [code] read in the source, [inference] reasoned and not yet
measured, [record] taken from an earlier record.

## Short answer

The round is two source commits. Neither changes what the reader does for a
game.

1. **SLIM.** The worker's two memory blocks for the virtual VMU, which this
   reader only clears and reads, become small stand-ins. Worker only. About
   5.5 KB of the worker comes free.
2. **PAGE.** The worker's end moves down one 4 KiB page. The map of the disc
   and the shared state move down with it. The page that comes free between
   them and the auxiliary becomes a **front page** of the auxiliary: 4 KiB
   for code, in front of everything the auxiliary has today. The auxiliary's
   present code, variables, stack and the arena stay exactly where they are.

Reading the code for this spec changed three things against the room note:

- **The two small low readers change too**: six numbers in each. The note
  said they would stay byte for byte. They cannot: each holds the place of
  the map and of the shared state as numbers of its own.
- **The auxiliary does not move down a page.** That layout fails the note's
  own cache gate. It gets the page in front instead, which leaves every
  byte it has now in its place.
- **One new start-up check.** The start-up code calls a twelve-byte
  routine in the new page once per launch. A wrong answer stops the launch
  with its own code. It is there so that this round, and not the first rule
  that uses the page, shows on the console that the page works.

One module-only delivery: the delivered file has both commits, its
`CONTROL/` file the first only. Console: the seven regression games against
Test 102.

## As built (4 December 2026)

Two source commits and one module-only delivery. Nothing here is a console
result. Evidence: `docs/evidence/cdda-background-test-103/`
(`host-tests.txt` first).

| | Commit | File in the ZIP | Bytes | CRC32 | SHA-256 |
|---|---|---|---:|---|---|
| Both steps | `f32be88a41f8` (PAGE) | `KUI/apps/games/retail-native-cdda.kui` | 353,292 | `5283B16D` | `24464753...` |
| Step 1 only | `e7894ddff0e3` (SLIM) | `CONTROL/KUI/apps/games/retail-native-cdda.kui` | 349,100 | `E20319B0` | `b860a496...` |

The CRC32 is the one K-UI's Diagnostics shows (the payload's).
Delivered as `KUI-CD-Music-Reader-Test-103-04DEC2026-1704-CST-f32be88.zip`
(420,238 bytes, SHA-256 `fea853b935a7e7d38877b1f5ea9a62ea82bd060d1559d97864b652c3bf6dfb39`),
with a blank report file of 100 slots (ID `8711284ae6971aa5671e7f7660a39b9f`).
Copies of both modules and of the package's README, inventory and hash
list are in the evidence folder.

**Room, measured**

| Part | Test 102 free | After SLIM | After PAGE |
|---|---:|---:|---:|
| Worker | 224 | 5,824 | 1,728 |
| Auxiliary, main code | 15 | 15 | 15 |
| Auxiliary, front page | none | none | 4,084 |

`durable_card` is 20 bytes and `overlay` 96, as the spec said; both
stand-ins held. The delivered file is 4,096 bytes longer than Test 102's:
the worker's image is 96 bytes shorter (SLIM), the front page adds 4,096,
and the stage's start-up 96 (the page's bounds, the probe call and its
stop).

**What the build showed** (each line is a check the spec asked for)

- Both switches off at Test 102's label: Test 102's delivered file, byte
  for byte. PAGE off at commit 1's label: `CONTROL/`'s file, byte for byte.
- SLIM against Test 102: both low readers, the observing worker, the VMU
  profile, the auxiliary and its fix-up table equal in every byte. In the
  worker, 164 functions equal; the four expected ones differ, and a fifth,
  the report's formatter, in one character (TEST 103). No overlay or
  durable-card function is linked.
- PAGE against SLIM: each low reader differs in exactly six words, each
  lower by 0x1000. The auxiliary is 4,096 bytes longer: the 12-byte probe,
  4,084 zeros, then commit 1's bytes with two layout words changed. Its
  fix-up table has commit 1's 322 places one page further in and the
  probe's.
- The worker's image: 28 words differ. 26 are layout addresses lower by
  0x1000. **Two are higher by 0x1000**, a form the spec did not expect:
  both belong to one range check in the arming routine (the lease must
  hold the worker's span), which the compiler writes as "add minus the
  span, compare with the lease less the span". With a span one page
  smaller both numbers rise by a page. Explained from that source line
  (`src/loader/vmu_native_passive.c`, `kui_vmu_native_passive_arm`); the
  comparison script accepts exactly this pair and no other form.
- The stage: one object differs. Besides the new bounds and the probe, a
  count of cache lines changes from 0x900 to 0x880 (the worker's span in
  32-byte lines, purged before the worker is loaded). Its VGA code is
  unchanged (`tools/check_native_test_vga.py`, `make test-game-vga`).
- The built auxiliary and worker with their tables through the real loader
  on the computer, at the linked place, two pages either side and a far
  lease: 255,964 checks pass; the probe's word is the visit entry.
- Test 102's host counts, unchanged in both commits: drive 12,781 checks,
  audio from the card 93,678,260, reader integration 468,373,197, quiet
  fold `6c237de7`. The linked checks pass; the auxiliary's stack bound is
  Test 102's (1,096 of 1,776 usable).
- The installed K-UI's own admission checks admit both files.

**Three departures from the spec's wording**

1. `KUI_NATIVE_RA_AUX_FRONT_BYTES` is defined under the switch only, not as
   0 otherwise: the header's production text is pinned by the switch test.
2. The front page has a linker script of its own
   (`src/loader/toy_cdda_page_aux.ld`), the shared one plus 14 lines and
   held to it by `tests/test_toy_cdda_page_layout.py`. The spec had one
   line more in the shared script; an empty front segment there stops the
   fix-up tool for every other reader.
3. The host tests are built without the PAGE switch: they model the compact
   layout without the 160-slot map, which PAGE requires. PAGE's own host
   check is the loader test above.

**The parts check.** The spec kept the suite's parts check for `CONTROL/`.
Its make target has not run since Test 94: its sub-builds name no later
switch off. The test itself was run on `CONTROL/`'s build beside three
comparison builds made by hand with the target's own switch lists and the
later switches said off: pass, both low readers and the observing worker
are Test 83's. The Makefile was left as it is.

**The independent read.** One reader went through both commits against
this spec before packaging, rebuilt all three files and matched their
hashes. It found no fault that would fail on a console. What it found, and
what was done:

- The build-time check on the stand-ins' sizes was not compiled: it stood
  behind a macro this source file never gets. Fixed in a check-only commit,
  `b2bd73d2`; with it the check is compiled and holds, and the delivered
  file, `CONTROL/`'s and Test 102's rebuild byte for byte at their labels.
- The loader test was looser than the stage in one bound (where the
  worker's state begins): tightened in the same commit. It still restates
  the stage's arguments instead of running the stage, and one bound (the
  top of the auxiliary's context) stays looser. The reader checked the
  stage's own arguments in the disassembly of `native_readahead_bind`:
  the purge from the front page for 0x400 lines, the fix-up over span
  0x8000 at the front page's uncached address, the publish from the front
  page's first byte, the probe called there with the stack top less 32.
- The script test counts the 14 added lines and not where they stand. The
  linker's own checks and the loader test cover the built result. Left.
- Named for the record: commit 1 also changes the report's source (TEST
  103), which is the fifth differing function; SLIM's flag reaches the
  auxiliary's compile as well, with no effect on its bytes; the recipe
  refuses PAGE together with `TOY_WIRE_VMU=1`; the six-word check is a
  script in the evidence folder run by hand, not a target of the suite.
- **One effect this spec did not weigh.** The shared state holds the low
  reader's interrupt-entry code. One page lower, that code lies in the
  other half of the instruction cache's index. It is no question of
  correctness; it is one more thing that may move the rates, to keep in
  mind when the console's reports are read.
- Not covered by the reader, and run here (`host-tests.txt`): the installed
  K-UI's admission, the host counts, `make test-game-vga`.

**Not established by the build**

- That code in the front page runs on a console. The probe is the test;
  its stop page (`PHASE 0000000B`, `DETAIL 00000103`) has not been seen.
- What the moved pages do to cache behaviour on the console.
- Anything on a console.

## Baseline [build]

Test 102's module is 349,196 bytes, SHA-256
`84a2733b555a09658430dd6dffb4d1261220a3918ff503b4bc65ec402b8de1fb`, payload
CRC32 `77B2FC3A`. Its recipe is in
`docs/evidence/cdda-background-test-102/summary-module.txt`.

The reader lives in 0x47000 bytes (the lease) that K-UI takes from the
game's memory. Offsets are from the start of the lease.

| Part | Place | Free |
|---|---|---:|
| Worker (the music's output, the game's hooks, the report); its 3,072-byte stack is the top of its span, 0x11400 to 0x12000 | 0x00000 to 0x12000 | 224 |
| Map of the disc, 2,172 bytes | 0x12000 to 0x1287C | |
| Shared state of the low reader (its interrupt entries, its two receive areas, its variables), 0x760 bytes | 0x12880 to 0x12FE0 | 32 behind it |
| Auxiliary, first page: 64-byte header, then its variables | 0x13000 to 0x14000 | 32 |
| Auxiliary, code (the card stream, the loading window, the music's supply) | 0x14000 to 0x19900 | 15 |
| Auxiliary, its stack | 0x19900 to 0x1A000 | |
| Arena (loading window, stream state, buffers, kept counters, the music's ring) | 0x1A000 to 0x47000 | |

Six parts make the module: the start-up code (the stage), the worker, the
auxiliary, two low readers (`resident-sci`, `resident-legacy`; the game's
disc calls go through one of them) and a small observing worker.

## What the reading found

### 1. The low readers hold the layout as numbers [build, code]

Each delivered low reader has six words that are layout numbers:

| Word | Times in each | What it is |
|---|---:|---|
| `0x00012000` | 2 | The map's place (`kui_vmu_native_background_map_address`, used by `kui_vmu_native_background_manifest_bind`), and the worker's end in the guards of `src/loader/vmu_native_background_resident.c` |
| `0x00011FAF` | 2 | The worker's size less its 80-byte header, less one: the bound for a call into the worker |
| `0x20012000` | 1 | The worker's end, as a step from the cached to the uncached address |
| `0x00012880` | 1 | The shared state's place |

No other form of them is in either low reader. The compiler's own output
for both was searched: these six are its only 32-bit constants of the
layout, it builds none of them from a small number and shifts, and its
16-bit constants of the layout are sizes (the map's 2,172 bytes, the shared
state's 1,888), which do not change.

The start-up code, the worker and the auxiliary hold the same numbers; the
observing worker holds none; K-UI holds none. So wherever the map and the
shared state go, both low readers are compiled again and differ in these
words. The note's gate "the low readers must be unchanged" cannot be met by
a layout that moves that page, and a layout that leaves it gives the
auxiliary no whole page (3, below). **The note was wrong here.** Since
Test 84 the low readers have been held byte for byte to Test 83's; for the
delivered file of this round that check is replaced by an exact one: six
words, each lower by 0x1000, nothing else.

### 2. Moving the whole auxiliary down fails the cache gate [code, build]

The console's data cache has 512 lines of 32 bytes; address bits 5 to 13
pick the line, so two addresses 16 KiB apart share one [record, Test 76].
The stream's two block buffers and its tables are placed on chosen lines,
clear of the auxiliary's stack. One page lower, the auxiliary's first page
would lie on the lines of those buffers and tables: at most 1,536 bytes of
its lines are clear of them (512 if the kept counters' lines count too),
and its EDC table alone is 2,048. The note said the table could be placed
clear. It cannot.

### 3. The loader takes each part as one piece [code]

`src/core/vmu_native_relocate.c` copies a part in one piece to one address
and fixes up the words that point into it, from the part's base upward. A
part with a hole in it, or with a piece below its base, cannot be loaded
without new logic in the loader that every part passes through.

### 4. The layouts weighed

| Layout | Low readers | Auxiliary gains | Verdict |
|---|---|---:|---|
| The whole auxiliary one page down (the note's) | six numbers each | 4,096 | Fails the cache gate (2). Every address in the auxiliary moves |
| The auxiliary in two pieces around the shared page | unchanged | 4,096 | The loader copies one piece (3); a second piece is new start-up logic |
| Only the auxiliary's stack into the freed page | unchanged | 1,792 | Too little, and the three stack addresses in the auxiliary's entry would no longer be fixed up by the loader |
| The auxiliary's variables into the freed page | unchanged | about 4,000 | Needs the loader to take addresses below a part's base as the part's own; moves every variable of the auxiliary, the EDC table among them, to other cache lines |
| **A front page** | six numbers each | 4,084 | **Chosen** |

With the front page the shared page moves down by exactly one page as it
is, the auxiliary's base for the loader moves down by one page, and nothing
else moves. Six constants in each low reader change; no logic does.

## Commit 1: the stand-ins (SLIM)

Switch `TOY_CDDA_SLIM` in `Makefile.vmu-native-toy-suite`, default 0,
passed as `-DKUI_TOY_CDDA_SLIM=1` to the worker's objects only
(`NATIVE_FLAGS`). It builds on Test 102's switches (`TOY_CDDA_PICKUP=1`)
and is written into `toy-suite-config` only when it is 1. In C it is
refused outside the builds in which `reader_only()` is the constant true
(`src/loader/vmu_native_passive.c:337`, `KUI_TOY_SUITE_MODE`). One source
file changes: `src/loader/vmu_native_passive.c`. Every changed line is
under the switch with Main's text in the other branch
(`make test-toy-test-switches`).

In this build `reader_only()` is the constant true [build: the worker's
source preprocessed with Test 102's flags]. What that source still does
with the two blocks:

| Block | Bytes | Linked uses in Test 102 |
|---|---:|---|
| `durable_card` (`struct kui_vmu_durable`) | 4,160 | Cleared at arm. Read: `ready`, `faulted`, `handling`, `inflight`, `commits`. Never written. Its address is compared in two guards and stored as the reply state's context. No `kui_vmu_durable_*` function is linked |
| `overlay` (`struct kui_vmu_readonly_overlay`) | 1,452 | Set up at arm by `kui_vmu_readonly_overlay_init_backend_address`. Read: `admitted`, `pending`. Counted up: three of its counters. The functions that use its large arrays are not linked |

**The stand-in for `durable_card`**: a structure of the five words that are
read, in the real structure's order: `ready`, `faulted`, `handling`,
`inflight`, `commits`. 20 bytes. The existing clear at arm
(`memset(&durable_card,0,sizeof(durable_card))`) stays as it is and clears
it; the two guards and the context keep using its address. The one call
that needs the real type, `kui_vmu_durable_init_address(&durable_card,...)`,
stands behind `!reader_only()` and is left out under the switch.

**The stand-in for `overlay`**: the head of the real structure, the same
members in the same order up to and including `target_count` (`stats`,
`handler`, `admit`, `context`, `magic`, `admitted`, `pending`, `address`,
`frame_count`, `parent_index`, `target_count`). 96 bytes. Build-time checks
hold that `stats`, `context`, `admitted`, `pending` and `target_count` sit
at the real structure's offsets and that the size is 96. With the same
offsets, the code that reads the head keeps its instructions.

- Its set-up at arm: a function of the worker's own, in place of the call
  above, that clears the head and stores the six values the real set-up
  stores: `magic` 0x56524F31, `handler`, `admit`, `address`, `context`,
  `admitted` 1. It returns 0. The real set-up can refuse only a missing
  handler or an address other than 1 or 2; neither can happen with these
  fixed arguments [code].
- The three calls that take the full structure
  (`kui_vmu_readonly_overlay_prepare`, `_complete`, `_complete_absent`)
  come after `reader_only()`'s early returns and none is in Test 102's
  linked worker [build]. Under the switch each is replaced, at its place,
  by its own refusal value `KUI_VMU_OVERLAY_STATE`, so the text compiles
  and still cannot run.

Expected room [inference until built]: the worker's variables shrink by
5,496 bytes and its code by about a hundred. Free room about 5,700 bytes
(Test 102: 224).

What moves besides: the worker's variables behind the two blocks get lower
addresses, and its functions behind the removed set-up function move down
by that function's size. The variables are reached at their uncached
address, so no cache line of data moves. The functions' places in the 8 KiB
instruction cache shift, as in every round that changed the worker's code.

## Commit 2: the page move (PAGE)

Switch `TOY_CDDA_PAGE`, default 0, needs `TOY_CDDA_SLIM=1`. It is passed as
`-DKUI_TOY_CDDA_PAGE=1` to **all** parts that hold the numbers: the stage,
the worker, the auxiliary and both low readers (`FLAGS`, `NATIVE_FLAGS`,
`LEGACY_FLAGS`, and the low residents' own frozen flags, which are fixed
before the stream's switches are added), and to the host tests' flags that
include the layout headers. `KUI_NATIVE_BACKGROUND_MAP160` is the precedent
for a layout switch that reaches every part
(`Makefile.vmu-native-background-compact`). In C it needs
`KUI_NATIVE_BACKGROUND_COMPACT` and `KUI_NATIVE_BACKGROUND_MAP160`, and it
must **not** need `KUI_TOY_WIRE_STREAM`: the low readers are compiled
without the stream's switch. It does not turn `KUI_TOY_TEST_BUILD` on by
itself (`include/kui/toy_test_build.h`), so the low readers' text is
otherwise the text they have today.

### The layout

| Part | Test 102 | With PAGE |
|---|---|---|
| Worker | 0x00000 to 0x12000 | 0x00000 to **0x11000** |
| Worker's stack (3,072 bytes, the top of its span) | 0x11400 to 0x12000 | **0x10400 to 0x11000** |
| Map of the disc | 0x12000 to 0x1287C | **0x11000 to 0x1187C** |
| Shared state | 0x12880 to 0x12FE0 | **0x11880 to 0x11FE0** |
| Spare line behind it | 0x12FE0 to 0x13000 | **0x11FE0 to 0x12000** |
| Front page of the auxiliary (code) | none | **0x12000 to 0x13000** |
| Auxiliary's header and variables | 0x13000 to 0x14000 | the same |
| Auxiliary's code | 0x14000 to 0x19900 | the same |
| Auxiliary's stack | 0x19900 to 0x1A000 | the same |
| Arena | 0x1A000 to 0x47000 | the same |

The map and the shared state keep their order, their sizes, the 4 bytes
between them and the spare line behind them. The shared page is today's
page, one page lower.

### Every number that changes

| What | Where it is written | Test 102 | With PAGE |
|---|---|---|---|
| Worker's span | `KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES` (`include/kui/vmu_native_background.h`), `KUI_VMU_NATIVE_PASSIVE_SPAN` (`include/kui/vmu_native_passive.h`), `__kui_native_worker_span` (`src/loader/vmu_native_performance.ld`), `NATIVE_SPAN` (the recipe: the span of the worker's fix-up table) | 0x12000 | 0x11000 |
| Shared state's place | `KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET` | 0x12880 | 0x11880 |
| Front page's size | new: `KUI_NATIVE_RA_AUX_FRONT_BYTES` (`include/kui/native_readahead_layout.h`), defined for every layout, 0 without the switch; `__native_ra_front_bytes` (`src/loader/native_readahead_aux.ld`) | 0 | 0x1000 |
| Auxiliary's base for the loader | `--link-base` of its fix-up table (`Makefile.vmu-native-readahead`), `reloc[6]` in the stage | 0x8C421000 | 0x8C420000 |
| Auxiliary's span for the loader | `--span-bytes` of its fix-up table, `reloc[5]` in the stage | 0x7000 | 0x8000 |
| Report number | `TOY_WIRE_TEST`, set by SLIM | 102 | 103 |

The map's place is not a number of its own: every site takes it as the
worker's span (`kui_vmu_native_background_map_address`,
`src/loader/vmu_native_passive_stage.inc:452`,
`src/loader/vmu_native_reader_capture.inc:58` and `:431`), so it follows.
The worker's stack follows the span in the linker script and in the stage's
checks of the worker's exports.

Build-time checks that name the old numbers and get the new ones under the
switch, with Main's text kept in the other branch:

- `include/kui/vmu_native_background.h`: "The enlarged map is followed by
  the cache-line aligned reader region and one spare line before the
  auxiliary" compares with `KUI_NATIVE_RA_AUX_OFFSET`; under the switch
  with `KUI_NATIVE_RA_AUX_OFFSET - KUI_NATIVE_RA_AUX_FRONT_BYTES`.
- The same header, `src/loader/vmu_native_passive.c:133` and
  `src/loader/vmu_native_heap_probe_stage.c:135`:
  `KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x12000)`; under the
  switch `0x11000`.
- `src/loader/native_readahead_aux.ld`: `__native_ra_front_bytes` is 0, or
  0x1000 together with Test 84's pair (`__native_ra_extra_code` 0x3900,
  `__native_ra_stack_bytes` 0x700); the front section ends at or before
  0x8C421000.
- New, for the cache (below): the shared page's lines are the arena's last
  quarter, `(KUI_NATIVE_RA_DATA_OFFSET -
  KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES) % 16384 == 4096`, and the map and
  the shared state end inside that one page.

The worker's linker script gets its span through a symbol, as the compact
layout does today: a new four-line script
`src/loader/toy_cdda_page_worker.ld` defines
`__kui_toy_cdda_page_worker_layout` and includes
`vmu_native_background_compact.ld`; `vmu_native_performance.ld` takes
0x11000 when that symbol is defined and its present value otherwise. The
recipe selects the new script with `NATIVE_LAYOUT` under the switch.

### The front page

- A new loaded section of the auxiliary, linked at
  `0x8C421000 - __native_ra_front_bytes`, in front of the header. With the
  size 0 it is empty and the linked image is today's. The recipe sets the
  size with `--defsym`, as it sets Test 84's pair.
- Two things the linker script asks of it [code]. The script names its
  segments, and the header and the variables lie between the front page
  and the code, so the front section gets a segment of its own. And its
  input section must not be named `.text.` anything: the script's code
  section collects those. The script is shared with the other readers'
  auxiliaries, so with the size 0 this reader's image file and fix-up
  table must come out as today's, byte for byte ("Both switches off",
  below).
- The auxiliary's image file then begins one page earlier and is 4,096
  bytes longer: 30,976 bytes against 26,880. From byte 4,096 on it is
  today's image but for its two layout numbers (0x12000 and 0x12880, each
  lower by 0x1000).
- The header stays at `KUI_NATIVE_RA_AUX_OFFSET` (0x13000). Every check
  that finds the header, the entries or the variables from that offset
  keeps its text: the worker's (`reader_readahead_exports`), the
  auxiliary's own (`config_valid`), the stage's after step 4 below.
- In this round the page holds one thing, the probe. No existing function
  moves into it.
- The entries the worker and the low reader call stay in the main code. A
  later round reaches the front page only by calls from main code.

**The probe** (`src/loader/native_readahead_aux_entry.S`, under the
switch): the first bytes of the front page. It has the form of every entry
the stage calls, `int entry(config, result)`: it stores the address of the
auxiliary's visit entry into `*result` and returns 0. Twelve bytes: four
instructions and one address word. That word points from the front page
into the main code, so the loader has to have fixed it up for the answer to
be right.

### The stage's start-up, step by step

`native_readahead_bind` in `src/loader/vmu_native_readahead_stage.inc`,
under the switch. F is `KUI_NATIVE_RA_AUX_FRONT_BYTES`; `load` and `dest`
are the header's cached and uncached addresses, as today.

1. **Size and table.** The image file is between `F + 0x1002` and
   `F + KUI_NATIVE_RA_AUX_IMAGE_BYTES` bytes; `reloc[5]` is
   `KUI_NATIVE_RA_AUX_SPAN + F`; `reloc[6]` is `0x8C421000 - F`. Otherwise
   stop 11/7, as today.
2. **Stale cache lines** are retired from `load - F` (today from `load`) to
   the end of the auxiliary's span.
3. **Load and fix up** to `dest - F`, span `KUI_NATIVE_RA_AUX_SPAN + F`,
   address `load - F`. Otherwise stop 11/8, as today.
4. **`bytes -= F`.** From here the present text runs unchanged: the clear
   behind the image, the header at `dest`, `image_end == load + bytes`, the
   entries' ranges, the stack's marks.
5. **Publish** `load - F` to `load + bytes` (today from `load`).
6. **The probe**, directly before the stage's present first call into the
   auxiliary (its `init`), through the same call gateway and on the same
   stack: the entry at `load - F` must return 0, leave the visit entry's
   address (the header's own `visit` word) in its result, and leave the
   stack's marks whole. Otherwise stop **11 / 0x103**. The code is free:
   this file uses 1 to 13 and 0x36, 0x39, 0x42, 0x47, 0x57, 0x58, 0x60,
   0x61, the numbers of the tests that added them.

The worker's install (`src/loader/vmu_native_passive_stage.inc`) and the
map's and the shared state's (`:452` to `:473`) change by the values of
their constants only.

The tool that writes the fix-up table (`tools/vmu_native_relocations.py`)
refuses a word that looks like an address inside the part and has no
record. With the base one page lower, a constant between 0x8C420000 and
0x8C420FFF (or its other two aliases) would newly look like one. None is
expected; if the tool stops, the word is named and read before anything is
changed.

### What does not change

`KUI_NATIVE_RA_AUX_OFFSET`, `_AUX_SPAN`, `_AUX_IMAGE_BYTES`,
`_STACK_OFFSET`, `_STACK_END`, `_DATA_OFFSET`, `_DATA_BYTES`, `_BLOCKS`,
the lease's 0x47000, the map's and the shared state's sizes, the worker's
stack size; the auxiliary's link addresses (header 0x8C421000, variables
0xAC421040, code 0x8C422000, stack 0xAC427900 to 0xAC428000); the arena;
the observing worker; K-UI. The installed K-UI checks the lease's size, the
one dual descriptor, the map's capacity record and the mode record, and
nothing about the inside [code, against the installed K-UI's source].

## Cache lines

Positions are counted as Test 76 counted them: the place in the 16 KiB of
the cache, taken from the arena's start, which holds wherever the lease
lies. [code and build for the places; inference for what it costs.]

| What | Test 102 | Test 103 |
|---|---|---|
| First block buffer | 0x0000 to 0x0200 | the same |
| Tables | 0x0200 to 0x0800 | the same |
| Second block buffer | 0x0800 to 0x0A00 | the same |
| Kept counters | 0x0C00 to 0x0FDC | the same |
| Auxiliary's variables; EDC table 0x17E0 to 0x1FE0 | 0x1000 to 0x2000 | the same |
| Auxiliary's stack; in use 0x3B98 to 0x3FE0 at its deepest | 0x3900 to 0x4000 | the same |
| Stream's state (1,308 bytes) | 0x39A0 to 0x3EBC | the same |
| **Worker's stack** (its running frames use the cached address) | 0x3400 to 0x4000 | **0x2400 to 0x3000** |
| **Map** | 0x0000 to 0x087C | **0x3000 to 0x387C** |
| **Shared state** | 0x0880 to 0x0FE0 | **0x3880 to 0x3FE0** |
| **Front page** (code; only the constants it loads count) | none | **0x0000 to 0x1000** |

What that means:

- **The map's record of the current track is read for every card block**
  [code]: the stream's loop hands each block to the low reader's `feed`
  (`kui_retail_cursor_feed`, `src/core/retail_cursor.c`), which begins by
  reading that record (12 bytes, at 252 + 12 x the slot, in the map) and
  ends by placing the next position from the records. Today all 160 records
  lie on the lines of a block buffer or of the tables. After the
  move the whole map lies on lines no buffer, table, counter, stack or
  stream state uses. That takes one clash out of the loop.
- **The worker's stack** leaves the lines of the auxiliary's stack and of
  the stream's state.
- **New sharing:** the shared state comes onto the lines of the auxiliary's
  stack and of the stream's state, where the worker's stack is today. Its
  second receive area (0x3DC0 to 0x3FE0) lies on the lines of the top 544
  bytes of that stack. The shared state is read at the start of a visit and
  by the low reader's own stream, which serves the requests the window does
  not; the stream's loop does not go through it block by block [code: the
  loop in `src/loader/toy_wire_ahead.inc`; the low reader's own stream was
  not read line by line for this].
- **Estimate** [inference]: time only, never wrong data. Some dozens of
  line fetches a visit at most, under one part in a hundred of the reader's
  work, against one clash a block that goes away. The console cannot show a
  difference that small; it can show a large one.
- **The existing build-time checks hold unchanged**: they tie the buffers
  and tables to the auxiliary's stack and the arena
  (`src/loader/toy_wire_ahead.inc`), and none of those moves.
- **For the rounds that use the front page:** its lines are those of the
  block buffers, the tables and the kept counters. Code whose constants
  are loaded inside the per-byte or per-block loop should not go there
  unweighed. Colder code can move there to make room in the main code.

The other order in the moved page was weighed and is not a fallback: the
shared state first (0x3000 to 0x3760) and the map behind it (from 0x3780).
It keeps the shared state clear of the auxiliary's stack, but it puts the
map's records for slot 11 and up on that stack's lines, and a disc with CD
music fills those: every track and every extent of the image has a record,
and the reader feeds the music's blocks through them too. It would also
need a separate number for the map's place at about eight source sites.

## Room expected [inference until built]

| Part | Test 102 free | After SLIM | After PAGE |
|---|---:|---:|---:|
| Worker | 224 | about 5,700 | about 1,600 |
| Auxiliary, main code | 15 | 15 | 15 |
| Auxiliary, front page | none | none | 4,084 |

The linker refuses a worker that does not fit below its stack. If the
worker has under 512 bytes free after PAGE, the delivery and the record say
so.

## What the build must show

None of this is a console result. Evidence goes to
`docs/evidence/cdda-background-test-103/`.

**Both switches off**
- The module is Test 102's delivered file, byte for byte, at its build
  label, and so are its parts, the auxiliary's image and fix-up table
  among them. `make test-toy-test-switches` passes.

**Commit 1 (SLIM on) beside Test 102's recipe, one build label**
- Equal in every byte: both low readers, `worker.bin`, the VMU profile, the
  auxiliary and the auxiliary's fix-up table.
- In the linked worker: `durable_card` is 20 bytes and `overlay` 96; no
  `kui_vmu_readonly_overlay_*`, `readonly_overlay_*` or `kui_vmu_durable_*`
  function is linked.
- A function-by-function comparison of the two linked workers, in which a
  word or a call that names the same variable or function in both counts
  as equal (their addresses move). The functions that still differ are
  listed. Expected: `kui_vmu_native_passive_arm` (the
  set-up) and the three that read `durable_card` (`controller_suspended`,
  `kui_vmu_native_passive_complete`, `reader_cooperative_service`). Any
  other name is explained from its source, or the build is not delivered.
- The worker's size line.

**Commit 2 (both on) beside commit 1's build, one build label**
- Equal in every byte: `worker.bin`, the VMU profile.
- Each low reader: the same length; exactly six 4-byte words differ, each
  the old value less 0x1000 (the table in "What the reading found"). Their
  offsets and values are listed. More or fewer: stop and report.
- The auxiliary's image: 4,096 bytes longer; its first page is the probe's
  twelve bytes and zeros; the rest equals commit 1's image except words
  that are layout numbers, each lower by 0x1000 (expected two: 0x12000 and
  0x12880).
- The auxiliary's fix-up table: base 0x8C420000, span 0x8000; decoded, the
  same fixed-up words as commit 1's, one page further in, and the probe's
  one.
- The worker's image: the same length; every differing word is the old
  value less 0x1000 (its stack's addresses and the two offsets). Anything
  of another form is named and explained from the source line that makes
  it, or the build is not delivered.
- The final source with PAGE off, at commit 1's label, is commit 1's module
  byte for byte.
- **The built image and table through the production loader on the
  computer**: the real `kui_vmu_native_relocate` over the delivered
  auxiliary image and table with the stage's arguments, at the link
  address and at a lease two pages lower and two pages higher. Each time:
  the header's words are right, the probe's word equals the header's
  `visit` word, nothing is written outside `dest - F` to the span's end.
  The same for the worker's image with span 0x11000.

**Both commits**
- Test 102's host list, expected with the same counts since nothing they
  model changes (a different count is explained before delivery):
  `toy-cdda-drive-host-test` (14 scenarios, 12,781 checks),
  `toy-cdda-card-host-test` (93,678,260), reader integration
  (468,373,197), the quiet check (fold `6c237de7`, run with
  `TOY_CDDA_RESERVE=0` said on the command line).
- Linked: `toy-wire-linked-check` with both stack audits,
  `tools/check_native_test_vga.py`, `make test-game-vga`,
  `toy-wire-package-test`, the installed K-UI's admission of the delivered
  file and of `CONTROL/`'s (as `owner-admission.log` in Test 102's
  evidence), `python3 tools/check_gui_lines.py --installed-has 72ffad13`.
- A check that names an old number gets the new one under the switch and
  is never loosened. Known places: the build-time checks listed above. The
  suite's parts check (`tests/test_toy_cdda_parts.py`) holds the low
  readers equal to Test 83's; for the delivered file it is replaced by the
  six-word check, and it stays as it is for `CONTROL/`'s.
- Main: merged before building if it has moved from `31279870`.
- One independent read of the two commits against this spec before
  packaging.

Known and left as they are, as in Test 102: `toy-wire-host-tests` stops in
the report's test, which expects TEST 95; `toy-cdda-report-tool-test`
stops at its slot rows; the quiet check's sub-builds do not say RESERVE
off.

## Package

A manual-copy ZIP, module-only, named
`KUI-CD-Music-Reader-Test-103-<DDMMMYYYY>-<HHMM>-<CST|CDT>-<build>.zip`
with America/Chicago time.

- `KUI/apps/games/retail-native-cdda.kui`: both commits, built from commit
  2, labelled with it.
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: commit 1 only, built
  from commit 1, labelled with it. Both report TEST 103; the build label in
  each launch record tells them apart.
- A blank `KUI/SURVEY/STREAM.TXT`, README.txt, INVENTORY.json with the
  changed and retained files, SHA256SUMS.txt. No KUP, no bank, no user
  data.
- The README tells the owner to confirm first that Diagnostics' first line
  reads K-UI build `8e1161da2808`, to boot cold from the CD, and that Test
  102's ZIP is the way back if both files fail.

## Console test

The decision it answers: do the stand-ins and the moved layout leave every
regression game as Test 102 left it, and does code in the new page run?

- The delivered file on the seven regression games: POD SpeedZone, ChuChu
  Rocket, Toy Commander (PAL, a real VMU in A, nine or ten minutes), The
  King of Fighters Dream Match 1999, Mr. Driller, Tetsuman (its VMU in
  before the launch), Sega GT. Three to five minutes each but Toy
  Commander, the report saved in each.
- Virtual VMU Off, Background loading New (X), CD music On: Test 102's
  options.
- The timing file kept after the first and a second launch of POD SpeedZone
  and of Toy Commander. The start-up does the same work plus the probe and
  one more page to load; no change is expected.
- `CONTROL/` only if something differs.

Test 102's numbers for the same games [record]:

| Game | Run dry | Blocks read again /s | Overruns /s | Rebuilt | Seek |
|---|---:|---:|---:|---:|---:|
| POD SpeedZone (two sessions) | 0 | 0.66, 0.49 | 2.71, 1.99 | 6.44%, 6.46% | 1.17%, 0.87% |
| ChuChu Rocket | 0 | 0.28 | 2.58 | 6.78% | 0.74% |
| Toy Commander (two sessions) | 0 | 4.42, 3.07 | 27.74, 23.54 | 8.59%, 8.63% | 7.41%, 5.15% |
| King of Fighters DM 1999 | 0 | 0.30 | 1.38 | 6.45% | 0.55% |
| Mr. Driller | 0 | 0.18 | 0.61 | 6.41% | 0.35% |
| Tetsuman | 0 | 0.34 | 3.42 | 6.93% | 0.70% |
| Sega GT | 0 | 0.24 | 0.91 | 6.46% | 0.49% |

What counts: every game starts and plays as before by ear; no ring runs
dry; no play is refused or lost; no first error. The rates are read beside
the table. One session moves them as far as Toy Commander's two sessions
differ, so only a shift in the same direction in most of the seven, or one
beyond that spread, is followed up, and then with `CONTROL/` on two games
before anything is concluded.

| The owner sees, the report shows | It means | Then |
|---|---|---|
| All seven as Test 102 | Both commits hold | Test 103 is the baseline; the timer rule is next |
| Every game stops at launch on the blue page with fault 11 and code 0x103 | The new page is not loaded or fixed up as designed | `CONTROL/` to go on; read the stage's steps 1 to 6 |
| Every game stops or restarts at launch with the delivered file, and `CONTROL/` runs | The moved layout: one of the numbers | The page's code names the check that failed; back to this spec's tables |
| `CONTROL/` fails too | The stand-ins | Test 102's file; read commit 1's function list |
| All run, the rates are clearly worse with the delivered file and not with `CONTROL/` | The moved pages cost more in the cache than estimated | The card's rows of both files' reports are read first; nothing is built on a guess |
| One game differs, the others do not | Not the layout by itself | The same game on `CONTROL/` and on Test 102's file before anything is concluded |

## Not established

- Every size after the build: what the stand-ins free, and that the worker
  links in 0x11000.
- That the differing words in the worker and the auxiliary have only the
  expected form. The low readers' six are measured in Test 102's files; the
  rebuilt ones are not built.
- That the fix-up tool takes the wider span without stopping on a constant.
- That no check outside the listed ones names an old number. The build
  finds them; none may be loosened.
- What the moved pages do to cache behaviour on the console. The places are
  worked out; the cost is an estimate.
- That code in the front page runs on the console. The probe is the test.
- Anything on a console. Nothing was built.

## Scope (AGENTS.md)

Games loading paths only: one reader file, its build and its checks. No
K-UI, menu, updater, startup or branding change; `f8807cb16561` and every
installed reader stay as they are. Two source commits, no behaviour change
in what a game gets, one module-only manual-copy delivery against K-UI
`8e1161da2808`, Test 102 as the measured baseline. Evidence and records in
commits of their own. The owner's game programs are read in place for the
linked checks and never copied.

## Effort for each step

| Step | Effort |
|---|---|
| This spec | strongest model, max (done) |
| The two commits and their checks, from this spec | high |
| The independent read before packaging | high |
| Packaging, the record, the delivery | medium |
| Reading the console result | medium if all seven are as Test 102; strongest model, max for a diagnosis if anything differs |
| Ultracode | off throughout |
