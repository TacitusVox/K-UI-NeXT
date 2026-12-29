<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CART Flag to Flag: where SOUND.BIN's buffer `00048B40` comes from (study)

Study, 13 December 2026 (CST, America/Chicago). Read-only: no build, no
source change, no console run. Evidence:
[evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13](evidence/cdda-early-sdk-cart-sound-buffer-2026-12-13/README.md).

**The question.** Under the CD music reader, CART Flag to Flag (U,
MK-51007) asks the disc service to read SOUND.BIN by DMA into physical
`00048B40`. That is not RAM. The reader refuses the request and stops on
its page. Super Speed Racing (HDR-0013) stops the same way. Wetrix+ plays.
1. Where does CART get `00048B40` as SOUND.BIN's buffer?
2. Why is it wrong under this reader, when the game plays on a real
   console?
3. What would fix it?

**Tags.** [program] read from the game's own program, or run on it in the
host model. [code] K-UI source. [record] an earlier document. [console]
the owner's console results. [count] arithmetic on those. [inference]
reasoning that was not checked directly.

## Progress so far

- Done: the read path traced back from the console frame's return
  addresses. The arena's base and its carve-outs found. The pool's units
  counted. The host model run with and without the stage's lease, for
  CART, Super Speed Racing and Wetrix+, and with smaller leases (0x37000
  for both programs; 0x37320 and 0x37340 for CART). Candidates checked.
  Fix directions and a spec written.
- Done: the evidence folder (scripts, outputs, README). A fresh run of
  its `run.sh` gave `model-runs.txt` byte for byte, and check A passed.
- Done: committed, docs only. Not pushed.
- Not done, by the step's limits: no build, no console run, no other
  programs. See "Not measured".

## In short

- **The lease starves CART's pool, all at once, at start-up.** The CD
  music reader's stage takes a 0x47000-byte lease from the bottom of the
  game's SDK pool. The game then asks the pool for two blocks: a
  0x382860-byte vertex buffer, then 0x8E0000 bytes for its own arena. The
  second no longer fits, so syMalloc returns 0. [program] [count]
- **The game does not check.** It keeps 0 as its arena's base and cursor.
  It carves 0x29100 and then 0x1FA40 bytes from the arena. The next
  carve-out is SOUND.BIN's buffer: 0 + 0x48B40 = `00048B40`. [program]
- **The reader is right to refuse it.** Its disc service takes DMA
  buffers only in areas 0C, 8C and AC. `00048B40` is in area 0, the boot
  ROM. [code]
- **The host model gives the console's number.** With only the stage's
  three allocator calls added, the model reaches the SOUND.BIN call with
  buffer `00048B40`, in CART and in Super Speed Racing. Without them, the
  arena starts at `8C39D780` and the buffer is `8C3E62C0`. [program]
  [console]
- **Why a real console plays.** There is no lease. After the game's two
  blocks, 226,112 bytes of the pool stay free. [program] [count]
- **The lease is 64,736 bytes too big** for CART (64,096 for Super Speed
  Racing). The largest lease that fits is 226,080 bytes (0x37320) for
  CART and 226,720 bytes (0x375A0) for Super Speed Racing. Every lease
  size K-UI accepts today is bigger: 0x47000, 0x51000 and 0x55000.
  [count] [code]
- **The game's pool use is fixed.** The program asks the pool for those
  two blocks only. The vertex buffer is freed before it is asked for
  again, at the same size. So a lease that fits at start-up fits for the
  whole session. [program] [inference]
- **Fix direction: a smaller lease for these two programs.** A 0x37000
  lease fits both, with 800 and 1,440 bytes to spare. In the model, the
  game's blocks then land at the same addresses as with no lease.
  The read-ahead window drops from 62 slots to 34. The music's ring stays
  as tuned. It needs a reader layout for these two programs and a K-UI
  route to it. [program] [count] [inference]
- **Confidence: high for the cause.** The model gives the console's
  address to the byte from the stage's three calls alone. Whether the
  game then plays needs the fix's console run.
- **A correction.** The exit diagnosis gave "the lease starves the pool"
  no support, because a starved pool hangs with no reader page. Here the
  game's first use of the missing block that reaches the reader is a DMA
  read, so a reader page came. [record] [program]

## The console facts used

From `evidence/cdda-early-sdk-cart-stop-page/console-2026-12-13/pages.txt`
(K-UI `daa1ec0316e1`, reader `990176ee5645`; Background loading New,
CD music On, Virtual VMU Off). [console]

- Page 1: command 0x11 (DMA read), LBA `85BF1`, count `202`, destination
  `00048B40`, status 2.
- Page 2: 6 requests, 1 rejected. The game frame holds `00048B40`, the
  FAD `85C87` (the LBA plus 150), count `202`, and the return addresses
  `8C0BCA42` and `8C090FB0`.
- Round 1's page for CART (`cdda-early-sdk-round-1-delivery.md`): entry
  heap `8C366420` / `00C99BE0`, allocated payload `0C366440`, original
  return `8C01E158`. So the lease sat at the pool's bottom. [console]
  [record]

SOUND.BIN is 1,052,600 bytes, which is 0x202 sectors of 2,048 bytes. That
matches the page's count. [program] [count]

## Where `00048B40` comes from

Addresses are CART's. Super Speed Racing runs the same code; its main
init is at the same addresses, and its globals and library sit elsewhere
(cursor `8C1C53E0`). Short quotes are in the evidence's `quotes.txt`.
[program]

### 1. The read request

- `8C0BC9FE`, the request builder: it stores `buffer & 1FFFFFFF` at
  block + 8 and sends command 17 (0x11) when r7 = 1. Its call returns to
  `8C0BCA42`, the frame's first address. [program] [console]
- `8C090F24`, the DMA read request: it refuses a buffer that is not
  32-byte aligned (−14), then calls the builder at `8C090FAC`, returning
  to `8C090FB0`, the frame's second address. [program] [console]
- `8C090DBE`, the file read: it sets r8 = 0xC350 and r10 = 0x4E20. The
  frame shows r8 = C350. [program] [console]
- `8C022E00`, the game's load-file routine (name, 0, buffer): open, size,
  read (size + 0x7FF) >> 11 sectors, close. [program]
- `8C02939C`, the sound init: r12 = `*(8C1C5660)`; r6 = r12; r4 =
  "SOUND.BIN"; call `8C022E00`. So the buffer is the arena cursor's value.
  [program]

### 2. The arena's base

Main init (`8C010188`), after the pool and the vertex buffer exist:
- `8C0101BE`: r4 = 0x8E0000 (the literal at `8C010270`).
- `8C0101C0`: call syMalloc (`8C0917F6`).
- `8C0101D2`, `8C0101D4`: r0 is stored at `8C1C5664` (base) and
  `8C1C5660` (cursor). Nothing tests r0. [program]

### 3. The two carve-outs before SOUND.BIN

- `8C010A60(8C1C4FC8, base, 32, 0x1400)` lays out block headers from the
  base. `8C010B38(32, 0x1400)` returns (0x88 + 0x1400) × 32 = 0x29100.
  The cursor moves by that (`8C0101E2`–`8C0101E6`). [program]
- `8C056980` takes two buffers of 0xFD20 from the cursor: 0x1FA40 in
  all. [program]
- So SOUND.BIN's buffer is base + 0x48B40. In the model, nothing else
  moves the cursor before the sound init. [program] [count]

### 4. The pool and the lease

- `8C01E10C` builds the pool from `*(8C11DD04)` = `8C366400`: it starts at
  `8C366420` and ends at `8D000000`, the top of RAM. It calls the
  initializer `8C091748(8C366420, 0xC99BE0)`, which returns to
  `8C01E158`. [program] [console]
- At that return the stage asks for a placeholder (pool − lease − 0x40),
  then the 0x47000 lease, then frees the placeholder. The lease lands at
  the pool's bottom, `8C366440`. [program] [record] [console]
- `8C010744` then calls `8C0B4342(0x7A120, 0, 0x61A80, 0, 0x4E20)`. It
  asks the pool for (920,000 × 4) + 0x160 = 0x382860 bytes through the
  stub `8C0917F2`. It does so only while `*(8C12F418)` is 0. That word is
  0 in the file, and its only setter, `8C0B3B3C`, is never referenced.
  [program]
- Main init then asks for 0x8E0000. [program]

## The pool arithmetic

syMalloc 1.05 counts in 32-byte units with a one-unit header:
units = ((size + 31) >> 5) + 1. The pool starts as one free block. It
allocates from the tail of the first block that fits, and returns 0 when
none does. [program] The numbers come from `units.py`. [count]

| | CART | Super Speed Racing |
| --- | --- | --- |
| Pool | 0xC99BE0 bytes at `8C366420`: 412,895 units | 0xC99E60 bytes at `8C3661A0`: 412,915 units |
| Vertex buffer, 0x382860 bytes | 115,012 units | 115,012 units |
| Arena, 0x8E0000 bytes | 290,817 units | 290,817 units |
| Left after both, no lease | 7,066 units (226,112 bytes) | 7,086 units (226,752 bytes) |
| The 0x47000 lease | 9,089 units | 9,089 units |
| Short with that lease | 2,023 units (64,736 bytes) | 2,003 units (64,096 bytes) |
| Largest lease that fits | 226,080 bytes (0x37320) | 226,720 bytes (0x375A0) |
| A 0x37000 lease | fits, 25 units (800 bytes) spare | fits, 45 units (1,440 bytes) spare |

- The placeholder and the lease fill the pool exactly. The release gives
  back the placeholder's 403,806 units. The vertex buffer takes 115,012
  from the tail. 288,794 remain, 2,023 short of the arena. [count]
- K-UI's quarter rule passes CART. A quarter of the pool is 3,303,160
  bytes, far above the lease. The rule cannot see the game's own demand.
  [code] [count]

## The host model runs

The model is the F-1 study's start-up model
(`evidence/cdda-f1-study-2026-12-11/emu.c`). `make_emu_sound.py` adds
four opt-in options: fixed hardware answers, a skip, the stage's three
calls, and an allocator log. Without them its output is unchanged
(CART to the initializer, 20 million steps). [program]

What the model assumes:
- Five fixed hardware answers: the graphics chip's ID and revision, a
  version byte, and a clock pair. They let the model reach main init.
- The disc library's set-up (`8C08FF22`; Super Speed Racing `8C08FCA2`)
  returns 0 at once. The model has no drive.
- The request sizes are constants in the program. These assumptions only
  let the model reach them. [program] [inference]

| Run | Stage's calls (placeholder, lease) | Vertex buffer | Arena | SOUND.BIN buffer |
| --- | --- | --- | --- | --- |
| CART, no lease | none | `8CC7D7A0` | `8C39D780` | `8C3E62C0` |
| CART, 0x47000 | `8C3AD460`, `8C366440` | `8CC7D7A0` | **0** | **`00048B40`** |
| CART, 0x37000 | `8C39D460`, `8C366440` | `8CC7D7A0` | `8C39D780` | `8C3E62C0` |
| CART, 0x37320 (largest) | `8C39D780`, `8C366440` | `8CC7D7A0` | `8C39D780` | `8C3E62C0` |
| CART, 0x37340 (one unit more) | `8C39D7A0`, `8C366440` | `8CC7D7A0` | **0** | **`00048B40`** |
| Super Speed Racing, no lease | none | `8CC7D7A0` | `8C39D780` | `8C3E62C0` |
| Super Speed Racing, 0x47000 | `8C3AD1E0`, `8C3661C0` | `8CC7D7A0` | **0** | **`00048B40`** |
| Super Speed Racing, 0x37000 | `8C39D1E0`, `8C3661C0` | `8CC7D7A0` | `8C39D780` | `8C3E62C0` |
| Wetrix+ (US), 0x47000 | `8C7C98A0`, `8C782880` | not reached | not reached | not reached |

[program] The model runs no reader code. Only the stage's three calls
differ between the rows. With a lease that fits, the game's two blocks
and its SOUND.BIN buffer sit where they sit with no lease. [program]

Wetrix+ stalls in a wait loop (`8C134Bxx`, `8C1360FA`) before its first
allocation, so its demand was not measured. It plays on the console.
[program] [console]

## Why a real console plays

There is no lease. The vertex buffer takes the pool's top, `8CC7D7A0`.
The arena takes the next 0x8E0000 bytes, from `8C39D780`. 226,112 bytes
stay free at the bottom. SOUND.BIN's buffer is `8C3E62C0`, in RAM.
[program] [count]

On K-UI, no reader but the CD music reader starts CART today (13 December
runs). So no K-UI route without a lease has run it. [record]

## Why a reader page and not a hang

- `lease-starves-pool.md` says a starved pool hangs with no reader page.
  That holds where the game's first use of the missing block is a CPU
  access. [record] [inference]
- CART's first uses are CPU writes from the base: `8C010A60` clears and
  writes block headers there. With a base of 0 they land in area 0, the
  boot ROM's range, not in RAM. The game carried on. [program] [console]
  [inference]
- Its next use is a DMA read through the disc service. That service
  checks the buffer's area, so the reader stopped on its page. [code]
  [console]

## Ruled out

| Candidate | Verdict | Evidence |
| --- | --- | --- |
| K-UI or the reader changed the cursor or the base (a leftover clear, the low keep, the SCI route) | Ruled out | The game writes both from syMalloc's result at `8C0101D2`–`8C0101D4`, before any use. The model gives `00048B40` with no reader write at all, only the stage's three calls. [program] |
| The disc service mistranslated a good address | Ruled out | The game's own block holds `buffer & 1FFFFFFF` (`8C0BCA24`). The game frame holds `00048B40`. [program] [console] |
| Stale or wrong data: the cache, `ocbi`, a bad earlier read | Ruled out | The value comes only from syMalloc's return and two constants. No disc data takes part. [program] |
| A deliberate low address (sound RAM, another memory) | Ruled out | The same code gives `8C3E62C0`, main RAM, when the allocation succeeds. [program] |
| Another pool user squeezes the arena | Ruled out | Only the vertex buffer comes before it. Its size and place are the same with and without the lease. [program] |
| The lease sits somewhere else | Ruled out | Round 1's page shows the payload at `0C366440`, the pool's bottom. The model's stage calls give the same. [console] [program] |
| The quarter rule is wrong as written | Not the fault | It refuses a lease over a quarter of the pool. CART's lease is 2.2% of it. The rule cannot see what the game will ask for. [code] [count] |

## What is established and what is inferred

Established:
- The console's request: a DMA read of 0x202 sectors into `00048B40`,
  from the game's DMA read request and its builder. [console] [program]
- The buffer is the arena cursor. The cursor is syMalloc(0x8E0000)'s
  return plus 0x29100 plus 0x1FA40. The return is not tested. [program]
- The pool, the two requests and the shortfall, in units. [count]
- In the model, the stage's three calls alone make that allocation
  return 0 and the buffer `00048B40`, in both programs. [program]
- In the model, a lease up to 0x37320 bytes leaves the game's layout as
  with no lease; 0x37340 fails. [program]
- The disc service refuses a DMA buffer in area 0. [code]

Inferred:
- That the console's syMalloc returned 0 for this reason. The console
  page does not show the allocator's return. The exact match makes any
  other cause very unlikely. [inference]
- That the game reaches the pool by no pointer the scan missed. The scan
  found three uses of the allocator (main init, the stub, a calloc with
  no callers), one of the stub (the vertex function), and four of the
  free routine (the vertex function, shutdown, the initializer, a
  realloc with no callers). (`refs.txt`) [program] [inference]
- That a lease which fits at start-up fits for the whole session. The
  other two calls to `8C0B4342` (from `8C010848` and `8C010920`) pass the
  same sizes, and it frees before it asks. [program] [inference]
- That a 34-slot read-ahead window changes only loading speed. [inference]
- Why Wetrix+ plays: its 8.5 MiB pool must leave room for the lease. Its
  demand was not measured. [inference]

## Fix directions

### F1: a smaller lease for these two programs (recommended)

- **What.** On the CD music route, CART and Super Speed Racing get a
  reader whose lease is 0x37000 bytes. That is the largest 4 KiB size
  that fits both. [count]
- **What it costs.** The read-ahead buffer shrinks from 62 slots to 34.
  The window then serves whole requests of up to 32 sectors, not 60.
  Larger reads take the miss path, as with no window. The ring (32 KiB),
  the stream's state, the worker and the auxiliary stay. [inference]
  - The 34 comes from the layout's asserts. The same rules give today's
    62 slots and kept counters at 150,528 (`units.txt`). [code] [count]
- **Parts it touches.**
  - Reader: a title layout in `include/kui/native_readahead_layout.h`
    (lease 0x37000; data area 0x1D000, 232 blocks); `AHEAD_SLOTS` in
    `src/loader/toy_movie_ahead.inc`; the kept counters' offset, tied
    today to 64 × 2,352 = 150,528 (`src/loader/toy_wire_ahead.inc`,
    `include/kui/toy_wire_report.h`, `tools/toy_cdda_report.py`); the
    descriptor's lease word; a title switch in the recipe. [code]
  - K-UI: a title route on the CD music route, by program size and
    CRC-32; the reviewed lease sizes in `include/kui/native_dual_reader.h`
    gain 0x37000 for that route only. [code]
  - Delivery: a new reader file and a K-UI pair.
- **Size: medium.** It is the Sakatsuku design's "home 2" in kind
  (`cdda-small-lease.md`), but simpler. CART's demand is known and fixed,
  so no RAM map or gauge is needed first. [record] [inference]
  - The record costs a similar route for Speed Devils (its own reader
    file and a K-UI route, "option 3") at about six to eight commits over
    two to four rounds (`cdda-speed-devils-ram-map.md`). [record]
  - F1's reader change is smaller: one layout, and no part is removed.
    The K-UI route is the same work. [inference]
- **Why Speed Devils could not do this.** Its fix study rejected "a
  smaller lease alone": "Room at the bottom is 31,776–39,936", below the
  smallest designed lease, 94 KiB (`cdda-speed-devils-fix-study.md`).
  CART leaves 226,112 bytes. [record] [count]
- **Why it is safe for the pool.** The game's two requests are constants,
  and the vertex buffer is freed before it is asked for again. [program]

### F1b: share the Sakatsuku small-lease reader, if it is built

- Its home 2 is a music-only lease of about 94–116 KiB. CART and Super
  Speed Racing would fit it with over 100 KiB to spare. [record] [count]
- It drops the read-ahead window and shrinks the ring, which is a console
  question. It is designed, not built. [record]
- If it is built, adding these two programs to its title list is small.
  Until then, F1 is the smaller step, and it keeps the tuned ring.
  [inference]

### F2: shrink the game's own request (not proposed)

- The stage could lower the literal at `8C010270` from 0x8E0000 to
  0x8D0000 in RAM, as Speed Devils fix 5b changed a request size.
  [program] [record]
- The code is small. But the arena's peak use is not known. If the game
  uses its last 64 KiB, it writes over the vertex buffer's header, which
  it frees and asks for again later. [inference]
- Speed Devils 5b loaded races but garbled the menu's textures. The cause
  was not found. [record]
  *Corrected 25 December 2026:* the cause is found, and it is not 5b's
  smaller requests. A 128 KB picture block no longer fitted beside the
  reader ([study](cdda-speed-devils-music-study.md)).
- Measuring the peak needs the game running with its full arena under a
  reader that can watch the cursor. That needs F1 first. [inference]

### F3: refuse these two programs with CD music On (a guard, not a fix)

- K-UI would give a reason before launch, in place of a stop page.
  Small: one title check in K-UI. [inference]
- No other setting starts CART on K-UI today, so the reason could not
  name one that works. [record]

### Not a fix for this question

- Background loading New without CD music also leases from this pool,
  with 0x47000 bytes or more. Once it learns the early SDK, it would
  starve the pool the same way. [code] [count] [inference]
- Background loading Off uses the standalone New reader, which takes no
  lease. It lacks the early SDK rule today. Teaching it would play CART
  without CD music. That is a separate question. [record] [code]
- A lease outside the pool would need RAM the game never writes. The
  pool already runs from `8C366420` to the top of RAM. Finding such RAM
  would take a RAM map, which F1 does not need. [program] [inference]

## Spec: a 0x37000 lease for CART and Super Speed Racing

For a later build. Not started here.

**One behaviour change.** With CD music On and Background loading New,
these two programs take a 0x37000-byte lease, with a 34-slot read-ahead
window. Every other program, setting and file stays as it is.

**Base.** Identify it at build time, as `AGENTS.md` requires. The last
CART run used K-UI `daa1ec0316e1` and reader `990176ee5645`, the stop-page
build. [record] Keeping the stop page in the new file would show any later
refusal. That is the owner's choice.

**The programs.** [program]

| Program | 1ST_READ.BIN bytes | CRC-32 |
| --- | --- | --- |
| CART Flag to Flag (U, MK-51007) | 1,219,876 | `FAB286DD` |
| Super Speed Racing (HDR-0013) | 1,219,236 | `0F4FD98F` |

Full SHA-256 values are in the evidence's `inputs.txt`. The build must
use the same CRC that K-UI computes for its adapters' programs. [inference]

Two source commits. The behaviour changes only when both are in place,
with the new file installed.

**Reader commit.** A title switch, off by default. With it on:
- The lease is 0x37000. The data area is `0x1A000`–`0x37000` (0x1D000
  bytes, 232 blocks).
- `AHEAD_SLOTS` is 34. The request limit follows (32).
- The state sits at 79,968, the block buffers at 81,920, the kept
  counters at 84,992, and the 32 KiB ring at 86,016. These come from the
  layout's own rules; the build's asserts confirm them. [inference]
- The report offset and `tools/toy_cdda_report.py` follow the kept
  counters.
- The descriptor's lease word is 0x37000, and a title flag marks the file.
- The stage refuses any other program, as the Sakatsuku design's title
  switch does. [record]
- With the switch off, every recipe rebuilds byte-identical. Check that
  after the commit.

**K-UI commit.** The title route.
- With CD music On and Background New only. A program with one of the
  two sizes and CRCs takes the title file. A proposed name:
  `KUI/apps/games/retail-native-cdda-cart.kui`.
- 0x37000 is a reviewed lease size only for a file with the title flag,
  and only on that route. Other routes refuse such a file.
- If the file is missing or refused, the launch is refused, and the
  reason names the file.
- Virtual VMU On: refused, as on the CD music route today.
- Every other check applies as today: the quarter rule, the stage window,
  the pool's overlap with the program.
- Run `python3 tools/check_gui_lines.py` first ("One K-UI for every
  thread").

**Host checks.**
- This study's model with a 0x37000 lease: done. The game's layout is as
  with no lease. (`model-runs.txt`) [program]
- The model with the built stage's real lease size and calls, if cheap.
- K-UI's production admission against the packaged bytes.
- Every other recipe byte-identical with the switch off.

**Delivery.** A manual-copy ZIP: the new reader file and the K-UI pair
(`KUI/boot.kui` and `KUI/runtime.kui` identical). Manual copy only, with
no updater catalog entry, like the CD music reader.

**Console run.** One cold boot each. Background loading New, CD music On,
Virtual VMU Off. CART (U) first, then Super Speed Racing.

| Result | Reading |
| --- | --- |
| The game plays past its start; music plays | The cause is confirmed and the fix works. |
| The same page, destination `00048B40` | The lease is still too big. Check the file's lease word and the stage's calls. |
| A page for another request | The pool is no longer the cause. A new question; read the page. [inference] |
| A hang later, with no page | A pool use the scan missed, or the exit diagnosis's nesting-mode question. A new study. |
| It plays, but loads slowly | The smaller window. Measure only if the owner asks. |

## The console run that settles the rest

The cause needs no console run of its own. The model gives the console's
address from the stage's three calls alone. [program] [console] What the
host cannot settle is whether the game then plays. The cheapest run that
answers it is the fix's own run, above. A diagnostic build would need
the same layout work and answer less. [inference]

## Records this corrects (not edited here)

- `cdda-early-sdk-cart-exit-diagnosis.md`, hypothesis table: "The lease
  starves the pool: No support". It is the cause. [program]
- `lease-starves-pool.md`, "What it looks like": a starved pool can show
  a reader page, where the game's first use that reaches the reader is a
  DMA read. [program]
- `lease-starves-pool.md`, "Two ways a pool runs out": for "all at once",
  "Can a smaller lease help? No: 272 bytes are spare" holds for Tokyo
  Xtreme Racer. For CART it is yes: 226,112 bytes are spare. [count]
- Its "Known cases" table could gain a row: CART and Super Speed Racing,
  12.6 MiB at `8C366420`, all at once at start-up, a 0x8E0000 request,
  64,736 bytes short, smaller lease fits up to 0x37320. [program] [count]

## Not measured

- Wetrix+'s start-up demand. The model stalls before its first
  allocation. [program]
- The arena's peak use, which F2 would need.
- Whether the game plays past SOUND.BIN with a smaller lease. Console.
- Loading time with a 34-slot window. Console.
- Pool calls through pointers that a literal scan cannot see. [inference]
- The model's runs stop 33 million steps after the pool initializer,
  just after the SOUND.BIN call. They show nothing later. [program]
- Other programs with the same pattern. No sweep was made, by the step's
  limits.

## Model and effort for the next steps

The owner's standing request.
- **Choosing F1, F1b or F3:** the owner's decision. No model work.
- **F1's build from this spec:** high effort, not the strongest model.
  Ultracode off.
- **Its ZIP and records:** medium effort.
- **Reading its console result:** low effort if it plays. If it stops
  somewhere new, a diagnosis on the strongest model at max effort. That
  step would run on Fable and use the owner's Fable usage: ask them
  first.
