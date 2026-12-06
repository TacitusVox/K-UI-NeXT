# A smaller lease for the CD music reader (design)

Design only, 6 December 2026. Nothing is built. The owner asked for it
after the pool-watch run showed that the reader's lease starves Sakatsuku
2's pool:

> I think the smaller lease could be useful for other games in the future.
> Looks like the lease would have to come under 100kb then. I approve
> designing this smaller lease at MAX.

[The standing note](lease-starves-pool.md) describes the problem itself,
for any reader and game.

Labels:

- **[build]**: measured in a linked build;
- **[code]**: read in the source or in the game's code;
- **[record]**: from a recorded console result;
- **[inference]**: reasoned, not measured.

The numbers come from [the evidence](evidence/cdda-small-lease/README.md).

## In short

- **The limit.** For Sakatsuku 2's first failing request to fit, the
  lease can be at most 112,608 bytes with its headers (110 KiB). The game's
  later demand is not known, and it can only lower that limit. [record]
- **Today's lease is 284 KiB.** The read-ahead buffer is 142 KiB of it.
  The other parts already take 104 KiB before the music's ring. Taking out
  only the read-ahead buffer leaves 142 KiB. [build]
- **Trimming today's reader** gives about 104–116 KiB: no read-ahead
  buffer, no virtual VMU, a 16 KiB ring. That is around the 110 KiB limit,
  and not under 100 KiB. [inference]
- **Under 100 KiB** needs two more changes: the worker and the auxiliary
  merged into one image, and an 8 KiB ring. That gives about 90–104 KiB.
  Both change things the console tuned in Tests 67–104. [inference]
- **Measure first.** A gauge run can show how much room Sakatsuku really
  leaves over a whole session, for a small part of the small reader's cost.
  If the room is well under 100 KiB, no lease in the pool can carry the
  music for this game. Then the choice is a home outside the pool, or
  CD music Off.
- **Few known games need it.** The CD music reader admits 154 programs.
  Only three have pools between 1 and 4 MiB: Sakatsuku 1, Sakatsuku 2 and
  L.O.L. [build] The ten under 1 MiB stay refused. Their pools are sized
  for the game alone (K-UI's comment), and no lease can fit beside Tokyo
  Xtreme Racer's.
- **K-UI must change with it.**
  - K-UI accepts only three reviewed lease sizes. [code]
  - With a 100 KiB lease, the quarter rule alone would newly admit some
    small pools. Among them are the 448 KiB pools of Tokyo Xtreme Racer and
    its two siblings, and those games take the whole pool at startup.
    [code]

## What the lease must fit

Sakatsuku 2's pool is 1,572,864 bytes at `8CE80000` [code]. The game
allocates from the top of the pool. The lease sits at the bottom, so the
free block right after the lease is the one the game grows into last. A
smaller lease makes that block larger by the difference.

The pool-watch page, 6 December 2026, [record]:

| | Bytes |
|---|---|
| Lease with its headers (`8CE80000`–`8CEC7040`) | 290,880 |
| The game holds | 1,181,696 |
| The one free block, right after the lease | 100,288 |
| Asked for, with its header | 278,560 |
| Shortfall | 178,272 |

- **The largest lease for this request:**
  100,288 + 290,880 − 278,560 = **112,608 bytes**, headers included. That
  is a payload of at most 112,544 bytes.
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

## What the lease holds today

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

## Size budget

All estimates are [inference]. The "Today" column is [build].

| Part | Today | Trimmed: two images, 16 KiB ring | Merged: one image, 8 KiB ring |
|---|---|---|---|
| Worker | 68 KiB | 58–64 | merged with the auxiliary below |
| Map page | 4 | 4 | 4 |
| Auxiliary with its front page | 32 | 20–24 | merged |
| Worker and auxiliary as one image | — | — | 72–84 |
| Stream state, buffers, tables, counters | 6 | 6–8 | 6–8 |
| Ring | 32 | 16 | 8 |
| Read-ahead buffer | 142.4 | 0 | 0 |
| **Total** | **284** | **104–116** | **90–104** |

What each trim is:

- **Worker, 68 to 58–64 KiB.** Compile out the virtual VMU for a
  music-only module, which runs with VMU Off:
  - the framework's VMU paths;
  - the card backing;
  - the SD storage and reader (2 KB), if the report's save does not use
    them.

  The estimate is 4–8 KB of code.
  - A further 4 KiB if the exit controller's workspace can share the
    chain capture. That needs the exit path's review.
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
  one copy of the shared helpers. The estimate is 4–6 KiB.

**What the budget says.**

- Trimming the two images lands around Sakatsuku's 110 KiB limit for its
  first failing request. It may not even get past that request.
- Under 100 KiB is within reach only with the merged image and the 8 KiB
  ring, and even there it is not certain until built.
- A purpose-built core with a different heartbeat could be smaller. But it
  would give up the Maple-completion heartbeat and the card rules that the
  console settled in Tests 85–104. It is not proposed.

## Where else the memory could come from

- **The low residents:** full. [build]
- **Sound RAM and video RAM:** the game's. The music's sound ring already
  lives in sound RAM, and no reader code runs there or in video RAM. [code]
- **The game's own RAM outside the pool.**
  - Sakatsuku's program ends at `8C2E0000`. The 11.6 MiB from there to
    `8CE00000` is the game's own, and how the game uses it is not known.
    [code: `docs/evidence/cdda-sakatsuku-diagnosis/placement.txt`]
  - A stretch the game never writes could hold the whole lease, read-ahead
    included, as a reviewed fixed arena. The precedent is the
    [RAM-map test](native-ram-map-test.md) and the fixed arenas.
  - The limits:
    - it works per title;
    - "never written" rests on the sessions played;
    - a fixed arena beside a pool is a new route. Today K-UI gives a fixed
      arena only to a game with no initializer slot.
      [code: `src/apps/games_native_cache.inc`]

## Giving memory back (a safety net, later)

The pool watch's hook sits in the allocate body's failure tail. It costs
nothing while allocations succeed. A later design could use the same place,
at the first failure, to give part of the lease back and retry, instead of
the game hanging.

- **Level 1:** give back a part at the lease's top, which borders the free
  block. Today the ring sits at the top, so the layout would change.
- **Level 2:** stop the music and give back the rest. This is not possible
  as things are. The low residents route the game's reads through the
  auxiliary [inference], and they have no room for another route.
- **Coverage.** Both allocator families the reader admits are the same
  32-byte tail allocator [code; counts: build]:

  | Family | Programs | Failure tail |
  |---|---|---|
  | `TAIL32` | 93 of the 154 | Reviewed for the pool watch |
  | `DIRECT32` | 61 | Not reviewed |
- **For Sakatsuku, level 1 is not enough with today's core.** The lease
  without its read-ahead buffer is 145,056 bytes with headers, 32,448 over
  the limit.

So giving memory back helps only once the core is small. It is a safety net
for games that fill their pool gradually, not a way to fit the music.

## How K-UI would choose it

- **The size.** K-UI admits a combined module only with one of three
  reviewed lease sizes: `0x47000`, `0x51000` and `0x55000`.
  [code: `include/kui/native_dual_reader.h`]
  - A small lease is a fourth size, so the small reader needs a K-UI
    change. A module-only delivery cannot bring it.
- **A separate build.** The small reader would be a second build of the
  same source, with its own switches and layout, installed as its own file.
  - The accepted CD music reader stays byte-identical.
  - A later fix reaches both builds through the same source, and each change
    is checked in both.
  - Like the CD music reader, it is manual-copy only, with no updater
    catalog entry (the owner's 29 November decision).
- **By pool size, not by title.** Proposed bands [inference]:

  | The game's pool | Lease offered |
  |---|---|
  | Under 1 MiB | None, as today |
  | 1 to 4 MiB | The small lease if that reader is installed; otherwise none, with the reason shown |
  | 4 MiB or more | Today's lease |

  The bands come from the sweep and the two known cases. No pool of 4 MiB
  or more has shown the problem. None has been run with CD music to show
  that it does not.
- **The quarter rule stays,** and the under-1 MiB band is needed beside it.
  - With a 100 KiB lease, the quarter rule alone admits pools from
    409,728 bytes.
  - That would offer Tokyo Xtreme Racer's 448 KiB pool, where the game
    asks for 458,480 of its 458,752 bytes at startup, leaving 272.
  - It would also offer the three 512 KiB Pro Yakyuu pools.
- **The reason shown** where K-UI refuses, under the owner's 29 November
  exception.
- **One K-UI for every thread** ([gui-lines](gui-lines.md)).
- **For Sakatsuku, B1's stage limit as well.**
  - The stage meets the pool at `8CE80000`, so A2's rule refuses the disc.
  - B1's live limit (`KUISTL01`) let the stage finish on the console. The
    pool-watch reader is B1's reader with the watch. It installed through
    COLD 45 and ran the game until the pool ran out. [record]
  - A smaller module may also shrink the stage. Whether the stage then ends
    below `8CE80000` is for the build to show.
- **No game in this band is offered a lease today.**
  - Sakatsuku is refused by A2's stage rule.
  - L.O.L. is refused because K-UI cannot check its 5.5 MB program whole.
    [record: `docs/cdda-data-word-round-2.md`]
  - Lifting either refusal without the band rule would offer today's lease
    into this band.

## The gauge: measure the room first

The gauge measures the least room the game leaves in its pool over a real
session. It must run with no lease that changes that room.

| Vehicle | What it reads | Cost | Open question |
|---|---|---|---|
| A. The RAM-map recipe with its pages set to the pool: 128 pages of 12 KiB from `8CE80000` for Sakatsuku | The lowest page the game ever wrote above the first, to 12 KiB. The first page holds the free block's header, so it is always written. With the recipe's usual settings, a second run also finds pages below the pool the game never writes | An existing recipe with two constants changed. Runs with CD music Off on New (X) | Its stage starts at `0x8CE00000` and is skipped by its own marking. If the stage reaches past the pool's start, it cannot mark the pool's bottom, where the answer lies. And if the game clears its pool at startup, every page reads as written |
| B. A pool sampler in a small worker's heartbeat, for example the 72 KiB VMU-lite candidate | The smallest free block beside the lease, sampled each heartbeat. On a failure, the watch's page | A new switch in a candidate module that is not accepted. Virtual A2 is forced on | It misses peaks shorter than a heartbeat |
| C. The small reader itself, built with the watch and a sampler | Whether it fits, and by how much | The whole small reader first | It spends the large build before knowing |

**Recommendation.** Use A if its stage leaves the pool's bottom free;
otherwise use B. A short gauge spec settles which. It reads the
standalone stage's end from a build map and checks the game's pool set-up
in its code. Running New (X) on Sakatsuku should work: the CD music reader
ran the game, and it needs the same SDK SCI family as the standalone
reader [inference].

**What the result decides.**

| The least room seen | Next |
|---|---|
| 100 KiB or more, over sessions that cover the game's modes | The small reader |
| Clearly under 100 KiB | No lease in the pool can carry the music. Use a home outside the pool if the RAM map finds one; otherwise CD music Off for this game |

## Rounds

Each round makes one behaviour change and gets its console result before
the next, per the checkpoint rule. Before any build, read
`docs/accepted-progress.md` and `docs/gui-lines.json`.

| Round | What | Question | Console |
|---|---|---|---|
| 0a | Gauge spec, docs only | Which vehicle, and its exact settings | — |
| 0b | Gauge build and package | Sakatsuku's least room | The owner plays Sakatsuku 2, and 1 if possible, through long sessions with CD music Off, and photographs the RAM row at menu return |
| Decision | Read the gauge | Small reader, home outside the pool, or CD music Off | — |
| 1 | Small-reader spec, docs only | The exact layout, switches and checks | — |
| 2 onward | Small-reader builds, one change per commit | See the list below | 2–4 rounds |
| Later, only if needed | Merged image, 8 KiB ring | Only if the first build does not fit | As needed |
| Later | Giving memory back | | |

The small-reader builds, one change per commit:

1. the worker without virtual VMU;
2. the auxiliary without the read-ahead buffer or movie code;
3. the 16 KiB ring;
4. the layout and its lease size;
5. in K-UI, the fourth size and the band rule.

Each has its host and linked checks: `make test-game-vga`, the linked
catalog, and the module the GUI selects. On the console, first one accepted
CD music game is forced onto the small reader by a test K-UI, to compare
its music and report rows with the full reader on the same game. Then come
Sakatsuku 2 and 1.

**Rough cost** [inference]:

- Round 0 is one short spec, one small build and one console session.
- The small reader is about the size of the room round (Tests 103–104):
  five to seven commits and two to four console rounds.

## Not measured

The owner's standing request asks to stop at the step. So each of these is
left open, and none is needed for this design:

- Sakatsuku's room after the 272 KiB table.
- Sakatsuku 1: same pool layout, not run.
- L.O.L.'s pool use: never run with a lease.
- Whether pools of 4 to 8 MiB fill gradually.
- The VMU-only share of the worker's code. It is estimated from the link
  map by part, not built.
- Whether the music holds with a 16 or 8 KiB ring.
- Whether the exit controller's workspace can share the chain capture.
- `DIRECT32`'s failure tail: not reviewed.
- The gauge's open questions: where the standalone stage ends, and whether
  Sakatsuku clears its pool at startup.

## Model and effort

| Step | Model and effort |
|---|---|
| This design and the note | Max effort, as the owner approved. Ultracode off |
| Gauge spec | Fable at max: a design decision that sets console rounds |
| Gauge build | Opus at high; packaging and records at medium |
| Reading the gauge | Medium for a clear row; Fable at max if the decision is close |
| Small-reader spec | Fable at max |
| Small-reader builds | Opus at high |
