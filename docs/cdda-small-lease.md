# CD music for Sakatsuku 1 and 2: a reader of their own (design)

Design only, 6 December 2026. Nothing is built.

**Shelved by the owner, 7 December 2026:** "I think we should just move on". The owner listened to track 4 from the disc image: it is a song, and the game
plays it only in the opening, before "press start". That settles round 0a
below without a read of the programs. The payoff is that one opening song,
while the reader's lease would stay for the whole session.

The owner, 6 December 2026:

> I think the smaller lease could be useful for other games in the future.
> Looks like the lease would have to come under 100kb then. I approve
> designing this smaller lease at MAX.

> Why would K-UI have to change with it? It could be a reader specific to
> those three games and just be done with those.

> Rewrite it that way and do the design for those two games

- **This file first held a general design:** a smaller lease for any game
  whose pool is 1 to 4 MiB, chosen by pool size (commit `7509e451`). It now
  holds a design for Sakatsuku 1 and 2 alone. It keeps its name, which
  other records link to.
- **The third game, L.O.L., is left out.** K-UI refuses it for another
  reason: it cannot check its 5.5 MB program whole. It was never shown
  short of memory. [record: `docs/cdda-data-word-round-2.md`]
- [The standing note](lease-starves-pool.md) describes the problem itself,
  for any reader and game.

Labels:

- **[build]**: measured in a linked build or computed on the files;
- **[code]**: read in the source or in the game's code;
- **[record]**: from a recorded console result or survey;
- **[inference]**: reasoned, not measured.

The numbers come from [the evidence](evidence/cdda-small-lease/README.md).

## In short

- **Only two programs.** K-UI would know each Sakatsuku by its program's size
  and CRC-32, as it already knows the Toy Commander and MDK2 programs that
  keep their own adapters. Every other program keeps today's route, and so
  does a Sakatsuku program with other bytes. With no rule by pool size, no
  other pool is offered a lease. [code]
- **The music at stake is small.** Each disc has one CD audio track: track
  4, 70 seconds. Whether the game ever plays it is not known. [record] The
  game's other music comes from its own sound files and does not need CD
  music. [inference] So the payoff is at most one 70-second track per game,
  and it may be none.
- **Why the games hang now.** The CD music reader's 284 KiB lease comes
  from the bottom of the game's 1.5 MiB pool. About 4 seconds in, the game
  asks for a 272 KiB table and is 178,272 bytes short. [record]
- **Two homes for the lease. A RAM map decides between them.**
  - **Home 1, outside the pool: the first choice.** The whole lease,
    unchanged, sits in RAM the game never writes. The House of the Dead 2's
    arena is the precedent. It needs three untouched 128 KiB pages in a
    row. The music, read-ahead and card stream stay as the console tuned
    them. Whether the game leaves such RAM is the RAM map's question.
  - **Home 2, a small lease in the pool.** A music-only lease of about
    94–116 KiB. [inference] For the request seen, at most 110 KiB fits
    [record], and later requests are not known. It also shrinks the ring
    the console tuned.
  - **Neither:** CD music Off, as today.
- **K-UI changes for these two programs only.** Today it refuses them before
  launch (A2's stage rule), and it accepts only reviewed reader files. On
  the new route it sends them to their own file and accepts that file only
  there. [code]
- **The cheapest step came first:** whether the game plays track 4. The
  owner answered it on 7 December: only in the opening, before "press
  start". [record]

## The two programs

[build: `sakatsuku-programs.txt`; code:
`docs/evidence/cdda-sakatsuku-diagnosis/placement.txt`]

| | Sakatsuku 1 | Sakatsuku 2 |
|---|---|---|
| Product | HDR-0126 | HDR-0183 |
| Program (`1ST_READ.BIN`) | 2,949,120 bytes | 2,949,120 bytes |
| CRC-32, as K-UI computes it | `b5fa50c3` | `597c77e5` |
| SHA-256 | `458dfc32…06659718` | `0a144c5e…afd8bcd0` |
| The program ends at | `8C2E0000` | `8C2E0000` |
| SDK pool | 1.5 MiB at `8CE80000`, `TAIL32` | The same |
| The pool's start | The game calls its initializer at `8C159DCC` | The same address |
| CD audio | Track 4, 5,248 sectors (70 s) | The same length |

- **The CRC.** K-UI checks a program with the standard CRC-32. MDK2's
  program gives `682d90e3`, the value K-UI binds for it. [build; code:
  `include/kui/native_cdda_compat.h`]
- **The size alone.** Of the corpus's 426 boot programs, only these two are
  2,949,120 bytes. [build]
- **The two programs share their allocator's addresses.** [code]

## What the music is worth

- **One track each.** Track 4 is each disc's only high-density audio track.
  The survey notes that a track layout shows candidates only, not whether
  the game plays them. [record:
  `docs/evidence/jpn-cd-audio-survey-2026-11-10.json`]
- **The rest of the game's music** comes from its own sound files, through
  its sound driver. The `SOUND` folder on both discs holds banks such as
  `ENDING`, `VICTORY` and `GAME_OVER`. [build: the corpus's startup
  records] That music does not use CD music, so it should play with CD
  music Off. [inference]
- **The drivers.** Each disc carries three: MANATEE 2.02.07 at the root,
  MANATEE 2.02.05 in `DPETC`, and NAMIHEI 1.00.0d. [build]
  - The reader's music output passes its host check for all three.
    [record: `docs/evidence/cdda-background-test-90/output-drivers.log`]
  - 2.02.05 has played CD music on the console: Jah-Mong, in the 4 December
    sweep, with no dry ring. [record: `docs/cdda-background-test-102.md`]
    The records read for this design show no console play of 2.02.07 or of
    NAMIHEI 1.00.0d.
  - Which driver the game runs is not known. Test 89 found that the build
    that runs is not always the one a disc's files suggest. The reader's
    report names it.
- **No K-UI run has reached it.** The pool-watch run stopped about 4
  seconds in, and B1 hung. [record]

## What the lease must fit

Sakatsuku 2's pool is 1,572,864 bytes at `8CE80000`. Sakatsuku 1's has the
same layout and was not run. [code] The game allocates from the top of the
pool. The lease sits at the bottom, so the free block right after the lease
is the one the game grows into last.

The pool-watch page, 6 December 2026 [record]:

| | Bytes |
|---|---|
| Lease with its headers (`8CE80000`–`8CEC7040`) | 290,880 |
| The game holds | 1,181,696 |
| The one free block, right after the lease | 100,288 |
| Asked for, with its header | 278,560 |
| Shortfall | 178,272 |

- **The largest lease in the pool for this request:**
  100,288 + 290,880 − 278,560 = **112,608 bytes**, headers included. That is
  a payload of at most 112,544 bytes.
- **The game's room at that moment.** With no lease at all, the game would
  have 112,608 bytes left right after this allocation.
- **Against the owner's target.** A 100 KiB lease (102,464 bytes with
  headers) leaves 10,144 bytes for everything the game asks for later.
- **Not known:** whether 10,144 bytes is enough. Only the first failure was
  seen.

### What the game asks for

[code: read in both discs' executables. No game code is kept here.]

- **The failing call** is a table of 4,096 entries of 68 bytes (272 KiB).
  - Just before asking, the game releases the old table.
  - It then stores the new count at `8C230C20` and the pointer at
    `8C230C1C`.
  - The call is at `8C15D66C` and returns to `8C15D670`, the page's CALLER.
- **Two entry stubs.** The allocator has two, both jumping through the
  dispatch cell `8C196B94` to the allocate body `8C01EA26`:
  - `8C01EA1C`, which the pool-watch spec listed with its four callers;
  - `8C01EA12`, which the spec missed. It has eleven callers: `8C024C2E`,
    `8C08EE1A`, `8C08EF40`, `8C15BD36`, `8C15D668`, `8C15E2B6`,
    `8C15E3EC`, `8C15E50C`, `8C15EF80`, `8C16005C` and `8C16168C`. The
    failing call is one of them.
  - The pool watch's hook sits in the body that both stubs reach, so the
    run was not affected.
- **File loads.** Among the second stub's callers are file loads, sized by
  the file at (sectors << 11) + 8 bytes, and 64 KiB buffers. What the game
  holds depends on what it loads. Its peak cannot be totalled from the code.

## Home 1: outside the pool

- **The room.** The game's program ends at `8C2E0000`, and the reader's
  stage starts at `8CE00000`. The 11.1 MiB between them is the game's, and
  how the game uses it is not known. [code] If a stretch of it is never
  written, the lease can live there, and the pool stays whole for the game.
- **How much.** The unchanged lease is `0x47000`, 290,816 bytes. With the
  RAM map's 128 KiB pages, that is three untouched pages in a row. [code]
- **The precedent.** The House of the Dead 2 links no SDK allocator. Its
  lease is a reviewed arena at `8CDB9000`, pinned to the exact program by
  size and SHA-256, ending where the stage begins.
  - The stage borrows the game's one call into the SDK hardware init. It
    makes that call, then installs the worker into the arena.
  - With an arena lease, the worker hooks neither the allocator's release
    nor its initializer.
  - [code: `src/loader/vmu_native_heap_probe_stage.c`; record:
    `docs/native-zr-family.md`]
- **What is new: an arena beside a live pool.**
  - Today an arena goes only to a program without an initializer slot.
    [code: `src/apps/games_native_cache.inc`] Sakatsuku has one, and its own
    pool.
  - The title route would take the arena instead of the pool for these two
    programs. The game keeps its whole pool, and nothing hooks its
    allocator.
- **When to install. Two candidates:**
  - **The SDK hardware init call, as for The House of the Dead 2.** If the
    game makes it before it starts its pool, the stage is gone before the
    game first writes the pool. The stage may then overlap the pool, and B1's
    limit and record are not needed, in the reader or in K-UI. Whether the
    call meets the borrowed-call rules is for the spec to read in the
    programs. [inference; the rules: `include/kui/vmu_native_heap.h`]
  - **The pool's own initializer call, at `8C159DCC`.** The lease installed
    at this moment on the console, in B1 and in the pool-watch run.
    [record] But the game writes its pool's first header at `8CE80000`
    while the stage still runs. So this one needs B1's live limit and
    record, and a K-UI check of the pool against that limit on this route.
    [code]
  - **Recommendation:** the first, if the call qualifies.
- **What stays as accepted:** the lease's layout, the read-ahead window, the
  32 KiB ring, the card stream and the music code. Loading works as with
  the CD music reader. [inference]
- **The risk.** "Never written" rests on the sessions played. A mode not
  played could write the arena and overwrite the worker. The arena route
  notices only an overwrite of the arena's start. [code]
- **With one or two free pages,** home 2's small lease could live there
  instead, free of the pool's limit. [inference]

## Home 2: a small lease in the pool

The lease stays at the pool's bottom, as today, and holds only what the
music needs. It is taken at the pool initializer call, while the stage
still runs, so it needs B1's live limit and record. [record: B1]

### What the lease holds today

[build] These are the CD music reader's link maps. The build is from the
pool-watch branch at `5b44639a2379`, with the recipe's defaults: the watch
is off. Its lease layout is the layout of the delivered A2 and pool-watch
readers. [code: `include/kui/native_readahead_layout.h`]

| Part | Lease offsets | Bytes | Contents |
|---|---|---|---|
| Worker | `0x00000`–`0x11000` | 69,632 (65,874 used) | Code 47,460; constants 2,657; data and stack 15,757 |
| Map page | `0x11000`–`0x12000` | 4,096 | The disc image's map and the shared state (2,172 + 1,888) |
| Auxiliary's front page | `0x12000`–`0x13000` | 4,096 (1,496 used) | Auxiliary code (Test 103) |
| Auxiliary | `0x13000`–`0x1a000` | 28,672 | Code 22,420; context 1,856; data 2,125; stack 1,792 |
| Read-ahead buffer | arena 0–145,824 | 145,824 | 62 slots of 2,352 bytes |
| Card stream's state | arena 145,824–151,544 | 5,720 with gaps | Stream state 1,332; two 512-byte block buffers around the 1,536 bytes of tables; kept counters 1,016 |
| Card stream's ring | arena 151,552–184,320 | 32,768 | What the card's stream receives |
| **Total** | | **290,816** (`0x47000`) | |

The arena starts at `0x1a000`.

- **The worker's code, by part:**
  - the passive Maple framework (`vmu_native_passive`): 18,820 bytes;
  - CD music: output 7,556, player 1,630, card 504;
  - layout 3,988, runtime 2,884, heap 2,064 and live 2,034 bytes;
  - SD storage and reader: 1,994 bytes.
- **The worker's data:**
  - the Maple chain capture (`_captured`): 4,096 bytes;
  - the issued-chain storage, which serves as the exit controller's
    workspace: 4,096 bytes;
  - the stack: 3,072 bytes;
  - the configuration: 2,368 bytes;
  - the music's shared block: 1,312 bytes.
- **The auxiliary's code:**
  - the dispatch: 3,880 bytes;
  - the card stream (`toy_wire_stream`): 4,558 bytes;
  - the music's fill: 1,324 bytes;
  - the read-ahead window's own code: about 6,060 bytes. That is
    `toy_movie_ahead.inc`, named after the movie reads it began with, plus
    the window's pump, write, publish and Mode 1 fill. Some of it may also
    serve the music's stream. [inference]

### What the music needs from it

- **The heartbeat.** The music's work runs in the worker's heartbeat, which
  the game's Maple completion gives.
  - After each batch, the passive Maple framework proves the chain against
    its capture, then calls the music's consumer.
  - So the framework and its capture stay even with virtual VMU Off.
  - [code: `src/loader/vmu_native_passive.c`, the `KUI_TOY_CDDA_CARD`
    calls]
- **The card stream.** The music reads the card through the read-ahead
  buffer's own stream: the same state, ring and tables. So the stream and a
  ring stay. [code: `src/loader/toy_cdda_aux_card.inc`]
- **The music's own buffer is not in the lease.** The sound ring is in
  sound RAM. [code: `include/kui/toy_pilot_ring.h`]
- **Game reads.** With no read-ahead buffer, every read takes today's miss
  path, where the auxiliary hands it to the low reader's own delivery.
  Loading is then about as with CD music Off. [code; the loading speed is an
  inference]
  - Today the window serves whole requests of up to 60 sectors from its
    slots. [code: `src/loader/toy_movie_ahead.inc`]
  - The build must check that no path a read can reach still uses the
    arena.
- **The low residents.** They sit outside the lease with 0–32 bytes spare,
  so nothing can move into them. [build]

### Size budget

All estimates are [inference]. The "Today" column is [build].

| Part, KiB | Today | Two images, 16 KiB ring | One image, 8 KiB ring |
|---|---|---|---|
| Worker | 68 | 60–64 | Merged below |
| Map page | 4 | 4 | 4 |
| Auxiliary with its front page | 32 | 20–24 | Merged below |
| Worker and auxiliary as one image | — | — | 76–84 |
| Stream state, buffers, tables, counters | 6 | 6–8 | 6–8 |
| Ring | 32 | 16 | 8 |
| Read-ahead buffer | 142.4 | 0 | 0 |
| **Total** | **284** | **106–116** | **94–104** |

What each trim is:

- **Worker, 68 to 60–64 KiB.** Test 103's SLIM already replaced the virtual
  VMU's data with stand-ins, so what is left to take out is code: the
  framework's VMU paths and the card backing (`vmu_backing`, 638 bytes).
  The estimate is 2–6 KB, which the build measures.
  - The SD storage and reader stay if the report's save uses them.
  - A further 4 KiB if the exit controller's workspace can share the chain
    capture. That needs the exit path's review.
- **Auxiliary, 32 to 20–24 KiB.** Leave out:
  - the read-ahead window's own code (about 6 KB) and part of the
    dispatch;
  - the front page, by laying the auxiliary out as one span.
- **Ring, 32 to 16 to 8 KiB.**
  - The music alone needs about 3 KB of card data a frame.
  - When the ring is full, the stream stops; the card waits.
  - But the supply's margin is thin. With today's 32 KiB ring, the sound
    ring ran dry 9.7 times a minute in Test 100, and Test 101 retuned the
    stream's waits. So a smaller ring is a console question, not a host
    one.
- **One image.** One stack, no page rounding between the two images, and
  one copy of the shared helpers: 4–6 KiB.

**What the budget says.**

- Two images land around the 110 KiB that the first request allows. They
  may not even get past that request.
- One image reaches the owner's 100 KiB only at the low end. It then leaves
  10–16 KiB for every later request.
- So home 2 needs a gauge that shows the pool's least room clearly above
  the lease.

## The reader file

- **`KUI/apps/games/retail-native-cdda-sakatsuku.kui`.** Manual copy only,
  with no updater catalog entry, like the CD music reader (the owner's 29
  November decision).
- **The source** is the CD music reader's source and recipe, with one title
  switch. The switch:
  - stops on a page for any program other than the two, by size and
    SHA-256;
  - gives the reader's descriptor a title flag. K-UI's other routes refuse a
    file with that flag, and the title route accepts no file without it;
  - for home 1, binds the arena plan for the two programs;
  - for home 2, builds the trimmed layout and its lease size.
- **B1's stage limit.** Home 2, and home 1 at the pool-initializer moment,
  also set B1's `TOY_STAGE_LIVE_LIMIT=0x8ce80000`, which writes the
  `KUISTL01` record. The pool-watch branch reapplied B1's reader commits as
  `2cd718eb` and `24c176ea`.
- **With the switch off,** the accepted CD music reader and every other
  recipe rebuild byte-identical. Check after each commit, as B1's round
  did.
- **No virtual VMU,** as with the CD music reader. Saves need a real VMU.

## K-UI's route

Where: the CD music branch in `src/apps/games_retail.c`, beside the
exact-adapter binding, and the native cache step in
`src/apps/games_native_cache.inc`. [code]

- **Recognize.** With CD music On and Background New (X), K-UI reads the CRC
  of a program of 2,949,120 bytes once, as it does for the adapters'
  programs, and the map step reuses it. One of the two values takes the
  title route. Any other value takes today's route.
- **Virtual VMU On:** refused, with today's sentence.
- **The file.** If it is missing, or its descriptor is refused, the launch
  is refused. The reason names the file, and CD music Off as the setting
  that starts the game. This is the owner's 29 November exception: the
  reason where it cannot.
- **The lease.**
  - **Home 1:** the arena from the title plan, in place of the pool.
    - The checks for any arena apply: outside the program and outside the
      stage window.
    - The quarter rule does not apply: nothing comes from the pool.
    - With the pool-initializer moment only: the pool's start must be at or
      above the stage's recorded live limit.
  - **Home 2:** the pool's bottom, as today.
    - The quarter rule applies, and passes: about 7% of the pool.
    - The stage window ends at the file's recorded live limit, read as B1's
      `kui_vmu_native_stage_live_limit` read it, on this route only.
- **Stored proofs.** K-UI keeps a program's proved resolution between
  launches. The title route's resolution must not reach any other route,
  CD music Off included. [code: the repeat cache in
  `games_native_cache.inc`]
- **Unchanged:**
  - every other program, and A2 for each of them;
  - Sakatsuku with CD music Off;
  - the CD music reader's route;
  - menus, Diagnostics and the updater.
- **One K-UI for every thread** ([gui-lines](gui-lines.md)).

## The gauge: a RAM map first

[code: [the RAM-map test](native-ram-map-test.md),
`src/loader/native_ram_map_stage.inc`]

- **The vehicle.** `Makefile.native-standalone-ram-map` builds the New
  standalone reader with a RAM map.
  - Before the game starts, it marks every 128 KiB page from the program's
    end to the end of RAM. It skips its own stage's pages, from
    `8CE00000`, and the last page.
  - At menu return it shows a RAM row: the pages no write touched.
  - It installs as `KUI/apps/games/retail-native-standalone.kui`. With CD
    music Off, New (X) sends Sakatsuku to that file today, because A2
    refuses the combined module. [code]
  - It needs no new code: the recipe is rebuilt at the current source.
- **What it answers:** home 1's question, over the 89 pages from
  `8C2E0000` to `8CE00000`.
- **The sessions.** Two or more long sessions of each game, across its
  modes, each from a full power-off. A page counts only if no session wrote
  it. [record: the RAM-map test]
- **Not home 2's question.** 128 KiB pages are too coarse to size a 100 KiB
  lease. That needs a second run with smaller pages over the pool.
  - Every allocation writes its header at its own start. So the lowest page
    written above the pool's first page marks the game's deepest
    allocation, to one page. [code: the tail allocator; inference]
  - The page size must be a power of two: 8 or 16 KiB. The earlier version
    of this design gave 12 KiB, which the recipe cannot use.
  - The run skips the stage's own pages. Whether it can mark the pool's
    bottom depends on where the standalone stage ends.
- **Open before the build:** whether the recipe still fits. When the test
  was written, its resident ended exactly at its guarded stack, with no
  spare bytes. [record]

## Decision after the gauge

| Pages no session wrote below `8CE00000`, in both games | Next |
|---|---|
| Three or more in a row | Home 1 with the unchanged lease |
| One or two in a row | The small lease as an arena there; or home 2, if a second run shows room in the pool |
| None | Home 2 only if a second run shows the pool's least room clearly above the small lease. Otherwise CD music Off stays |

## Rounds

Each source commit makes one behaviour change, and each delivered round
gets its console result before the next, per the checkpoint rule. Before
any build, read `docs/accepted-progress.md` and `docs/gui-lines.json`.

| Round | What | Answers | Console |
|---|---|---|---|
| 0a | Read both programs for the drive's play command | Does the game ever play track 4? Answered by the owner, 7 December: only in the opening | — |
| 0b | The RAM-map build, and a run sheet | Which RAM outside the pool the game never writes | Each game in long sessions: CD music Off, New (X), Virtual VMU Off. A photo of the RAM row at each menu return |
| Decision | Read the rows | Home 1, a small arena, home 2, or stop | — |
| 1 | The title reader's spec, docs only | The arena or layout, the moment, the switch, K-UI's route, the checks | — |
| 2 | Builds, one behaviour per commit | — | Sakatsuku 2 and 1 with CD music On, and the no-change games |

**The commits for home 1,** one behaviour each:

1. reader: the title switch, with its program check and the descriptor's
   flag;
2. reader: the arena plan beside a live pool;
3. K-UI: the title route: recognition, the file and the refusals;
4. K-UI: the arena in place of the pool for the two programs;
5. only with the pool-initializer moment: B1's limit and record, in the
   reader and in K-UI's check.

**For home 2:** B1's limit and record; the worker without its VMU paths;
the auxiliary without the window; the 16 KiB ring; the layout and its size;
K-UI's route and size. Then, only if needed, the merged image and the 8 KiB
ring.

**Checks for each build:**

- the byte comparisons with the switch off;
- `make test-game-vga`, and the reader's own VGA handoff check;
- the placement check (`placement.c`) on both programs;
- K-UI's host tests with title cases: both programs, a one-bit CRC change,
  Virtual VMU On, a missing file, a file without the flag, and the general
  file;
- K-UI's functions over the 426-program corpus. The answer changes for
  exactly the two programs;
- `check_gui_lines.py` and `--verify-gui`;
- the production admission path against the packaged bytes.

**On the console:**

- Diagnostics' first line names the K-UI, and the title reader's pages name
  its build.
- Sakatsuku 2, then 1: CD music On, New (X), Virtual VMU Off, a real VMU.
  Play long, save once, note where the CD music plays, and save
  `STREAM.TXT`.
- No change expected: one accepted CD music game, and Sakatsuku with CD
  music Off.

**Rough cost** [inference]:

- 0a: one short reading session, no console.
- 0b: one small build and package, and the owner's sessions.
- Home 1: one spec, one round of four or five commits, one or two console
  rounds.
- Home 2: a second gauge run, one spec, six to eight commits, two to four
  console rounds.

## Not proposed

- **A rule by pool size for every game,** and **giving memory back** at the
  first failure. Both are in the earlier version (commit `7509e451`). The
  owner chose a route for two programs.
- **A purpose-built core with another heartbeat.** It would give up the
  Maple-completion heartbeat and the card rules that the console settled in
  Tests 85–104.

## Not measured

The owner's standing request asks to stop at the step. So each of these is
left open:

- ~~whether either game plays track 4~~: answered by the owner, only in the opening;
- which sound driver the game runs;
- the game's use of its RAM outside the pool;
- the pool's least room over a session, after the first 272 KiB table;
- Sakatsuku 1 with any lease: not run;
- whether the RAM-map recipe still fits its resident;
- whether the hardware init call meets the borrowed-call rules and comes
  before the pool's start;
- the VMU-only share of the worker's code: estimated from the link map by
  part, not built;
- whether the music holds with a 16 or 8 KiB ring;
- whether the exit controller's workspace can share the chain capture.

## Model and effort

| Step | Model and effort |
|---|---|
| This design | Max effort, as the owner approved. Ultracode off |
| 0a, the play-command read | Opus at high: a narrow question. If the answer is not clear, stop and report |
| 0b, the RAM-map build and run sheet | Opus at high; packaging at medium |
| Reading the RAM rows | Medium if clear; Fable at max if the decision is close |
| The title reader's spec | Fable at max: it sets the console rounds |
| The builds | Opus at high; packaging and records at medium |
