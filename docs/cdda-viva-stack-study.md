<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Viva Rock Vegas: how deep its stack goes, and where to put it (study)

19 December 2026 (CST). Study only. Nothing was built, no source file
changed, and nothing ran on a console. It follows the
[diagnosis](cdda-viva-stack-diagnosis.md). Scripts and outputs:
[evidence/cdda-viva-stack-study-2026-12-19/](evidence/cdda-viva-stack-study-2026-12-19/README.md).

Tags: [page] the owner's photo of the stop page; [program] the game's
machine code, read privately; [code] this repository's source; [record]
this repository's documents; [count] a host count by the evidence scripts;
[inference]; [design]; [estimate].

## In short

- The page's depth is real. Viva's own frames reach it with no stack switch,
  no interrupt frame and no help from K-UI [program, count].
- Chains of plain calls go about 35,600 bytes deep (34.7 KiB). Function
  pointers leave the true maximum open [count, estimate].
- Viva's program, its cleared data and its heap pool fill all of RAM from
  `8C010000` to `8D000000`. No free span of 48 KiB exists [program].
- Recommended: give Viva the top 64 KiB of RAM as its stack. Two data words
  do it: bootstrap 2's stack literal and the pool's RAM-end literal. The
  CD music reader's accepted top-window rule already admits such a stack
  [design, code].
- First round: trial reader V only (CD music On). It serves Viva alone
  [design, code].

## 1. How deep can Viva's stack go?

### What the page shows [page, program]

- The GD read routine `8C03D662` builds its four parameters on its own
  32-byte frame and calls the firmware's GD vector. Its frame matches the
  page: SP `8C0071C0`, PARAM SP+4, PR `8C03D6A6`.
- So its entry was 33,312 bytes below `8C00F400`. The request itself was
  33,344 bytes deep.
- `8C03D662` is reached only through the GD file system's driver table
  (`8C046920`, entry 1), called at `8C033516` and `8C033600` [program].

### The call graph [count]

`whole.py` found 5,876 function entries; 4,302 have consistent stack
offsets on every path. `depth.py` builds three graphs:

| Graph | Edges | Cycles (functions) | From the entry |
|---|---:|---:|---:|
| A: direct calls | 19,827 | 12 (22) | 2,604 bytes |
| B: A + the GD driver read | 19,829 | 12 (22) | 2,604 bytes; the GD read at 192 |
| C: B + virtual calls by slot | 54,714 | 13 (382) | 7,688 bytes (cut cycles) |

- From the entry, graphs A and B reach none of the big frames. The calls
  that lead to them are indirect [count].
- Graph C reaches `8C07AE60` at 1,520 bytes. Its slot resolution ignores
  the object's type and joins 360 functions, the other big frames among
  them, into one cycle. Cutting that cycle hides their depth, so graph C
  gives no bound [count, inference].
- Graph A's cycles: one of 10 functions (frames of 40 bytes or less), one of
  2 (180 or less) and 10 functions that call themselves. The largest of
  those is `8C072A40`, 1,812 bytes a level. Their repeat counts are not
  known [count].
- Below the big frames, only `8C0C0FC0` recurses (132 bytes a level, below
  `8C0AE880`) [count].

### Below the big frames (graph B, direct calls only) [count]

| Function | Own frame | Deepest below its entry |
|---|---:|---:|
| `8C0AE880` (a slot-2 virtual function) | 28 | 35,428 |
| `8C0509A0` | 15,740 | 34,244 |
| `8C06F9C0` | 22,892 | 25,736 |
| `8C0A5CA0` | 15,784 | 18,512 |
| `8C080DA0` | 6,252 | 8,328 |
| `8C0BB5E0` | 5,068 | 7,852 |
| `8C07AE60` | 4,924 | 6,168 |

- The deepest chain: `8C0AE880` → `8C0876C0` → `8C0859C0` → `8C085900` →
  `8C085BC0` → `8C050740` → `8C0509A0` (15,740) → `8C0A5CA0` (15,784) →
  `8C0CECC0` → `8C109620` → … → `8C0FC54C`. It is 35,428 bytes deep.
- Below `8C0509A0`, eleven calls through pointers stay open. The deepest is
  at 33,836 bytes (`8C0FE916`). Whatever they reach adds to the depth.

### The page fits this chain [count, inference]

- `8C0DE1A0` reads a line from a stream object. Its slot-6 virtual read can
  reach `8C0D0D00`, which reaches the GD read routine 96 bytes deeper.
- Below `8C0509A0`, those reads are 31,916 bytes deep. So the page puts
  `8C0509A0`'s entry 1,300 bytes below `8C00F400` [count].
- The chain above gives 1,184 bytes from `8C0AE880` to `8C0509A0`. The main
  loop's dispatch calls its callees 136 or 148 bytes deep (graph C). Those
  give 1,320 or 1,332, within 20 to 32 bytes of the page [count, inference].
- Which virtual calls ran on the console is not known.

### The bound [estimate]

- Measured: 33,344 bytes [page].
- Deepest chain found: 35,564 or 35,576 bytes, if `8C0AE880` runs from the
  main loop's dispatch [estimate].
- An interrupt adds at least 228 bytes, once: a 4-byte push, then the
  dispatcher `8C036834` saves 224 bytes of context on the current stack and
  masks further interrupts. The Holly interrupt path adds 40 bytes
  (`8C0F7FC4`) and then moves to its private stack. Other handlers were not
  measured [program].
- Total about 35,850 bytes (35 KiB). Not an upper bound: 761 pointer calls
  and the slot cycle stay open [estimate].
- A new stack should hold at least 36 KiB plus a margin [design].

## 2. Is the 33 KiB (33,344-byte) depth real?

- **No stack switch on the game's path** [program]. Two code paths load r15:
  - `8C0318C0` runs a call on a private 8 KiB stack (`8C2074A0`–`8C2094A0`)
    and restores r15. Its only caller is the Holly interrupt dispatcher
    `8C0F7FC4`.
  - `8C03664E` is the fatal exception path. It sets r15 and jumps to the
    system restart (`AC000010`).
- **K-UI hands over the usual stack** [code, program].
  - `retail_stage.S`, `disc_stage.S` and `disc_vmu_stage_asm.S` enter
    bootstrap 2 at `AC00E000` with r15 = `8C00F400`.
  - Bootstrap 2 then sets r15 itself: `8C00E09E` loads `8C00F400` from
    `8C00E0BC`. VBR comes from its own literal at `8C00E0C8` (`ram_map.txt`).
  - The relay's trampoline pushes 21 words on that stack. The relay pops
    them before it jumps to the game, so the game starts at `8C00F400`
    (`kui_retail_game_resume`).
- **Not an exception frame** [program]. An interrupt costs the game's stack
  at least 228 bytes and does not nest. PR `8C03D6A6` lies in the game's
  own read routine.
- **A plain console writes there too** [inference]. Nothing in the depth
  comes from K-UI. On a plain console the same chain writes down to about
  `8C0071C0`, and deeper paths further.
- **Probably harmless on a plain console** [record, code, inference].
  - Rush 2049 (three programs) clears and uses `8C004000`–`8C007FFF`.
    13 Shenmue programs copy their start code over `8C004000`–`8C007EFF`
    ([low-area-sweep.md](low-area-sweep.md)). These are retail games, so a
    plain console tolerates writes there.
  - The readers keep the firmware's published lower 16 KiB and check that
    the system vectors point below `8C004000` (`retail_stage.c`,
    `low_firmware_code`).
  - The deepest chain found ends near `8C006800`, above `8C004000`.
  - Not run on a plain console with this prototype.
- **What the firmware keeps in `8C004000`–`8C007FFF`**: the repository
  records no live firmware service there. The low readers overwrite it and
  keep only the lower 16 KiB [record, code, inference].
- Viva's library treats `8C004000` as a development monitor's entry. Its
  exception code calls `AC004000` three times (`8C036758`–`8C036830`).
  `8C0EE680` looks for a signature at `8C004020` and runs a debug break when
  it matches [program, inference]. Whether these paths run under K-UI is not
  settled.

## 3. Where could the stack go instead?

### Viva's RAM [program]

| Range | Use |
|---|---|
| `8C000000`–`8C003FFF` | firmware vectors and services |
| `8C004000`–`8C007FFF` | spare on a plain console [inference]; the readers' low resident under K-UI |
| `8C008000`–`8C00F3FF` | IP.BIN. crt0 fills `8C00C000`–`8C00F3FF` with `SEGA`. Today's stack grows down from `8C00F400` |
| `8C00F400`–`8C00FBFF` | VBR: handlers at +100, +400, +600; chain table at +200 |
| `8C00FC00`–`8C00FFFF` | cleared by bootstrap 2 |
| `8C010000`–`8C19212B` | the program file (code to about `8C10E000`) |
| `8C19212C`–`8C1AB707` | cleared by the init routine `8C0B1460` |
| `8C1AB708`–`8C20B4BF` | cleared by crt0 (section table `8C042AA0`); holds the private interrupt stack |
| `8C20B4E0`–`8CFFFFFF` | the library's heap pool, 0xDF4B20 bytes (about 14 MiB) |

- The pool's end comes from one literal: `8C0B15FC` holds `0D000000`, and
  one load reads it (`8C0B14C4`). With `0CFF0000` the pool ends at
  `8CFF0000` and holds 0xDE4B20 bytes (`ram_map.txt`) [program].
- The file, the two cleared areas and the pool follow each other with no
  gap larger than 32 bytes. The program names the two cleared areas 1,625
  times. So no unused span of 48 KiB exists outside the pool [program,
  count].
- So the stack must come out of the pool [design].
- The top 64 KiB is the cheapest place. The program names it nine times:
  `0CFF0000` eight times and `0CFFFFFF` once (`8C0374D0`). A library table
  at `8C046340` sets several DMA address registers to `0CFF0000` (G2 and
  Maple DMA among them) and their enable registers to 0 [program]. A real
  transfer sets its own address first [inference].

### What the readers already take [code, record]

- **CD music reader V** (`eefb4ae97ab7`): the lease at the pool's bottom,
  `0x47000` plus 64 bytes, holds its running code
  ([lease-starves-pool.md](lease-starves-pool.md)). Its low resident is at
  `8C004000`. Its rule needs everything of the reader below the game's top
  stack (`include/kui/native_top_stack.h`).
- **Background New** (`5032d31d211d`): the combined module also takes a lease
  at the pool's bottom [record]. Where its map lives for Viva was not traced.
- **Background Off** (`f8807cb16561`): the low resident and its guarded hook
  stack below `8C008000`. The stage (`8CE00000`–`8CFDFFFF`) and the relay's
  stack (below `8CFF0000`) serve the launch (`include/kui/retail_loader_layout.h`,
  `retail_stage.S`). That they are idle once the game runs is an inference.
- None of the three keeps anything in `8CFF0000`–`8CFFFFFF`, as far as the
  layout header and the top-window rule show. Confirm by linked symbols in
  the spec.

## 4. Design options

The top window below is the readers' existing one: a stack pointer from
`0CFF0100` to `0D000000`, admitted only if the game's pool ends at or below
`0CFF0000` (`kui_native_owner_stack_ok`).

| | (a) New initial r15, Viva only | (b) Patch Viva's frames | (c) Move or shrink the resident | (d) The relay moves the stack |
|---|---|---|---|---|
| How | Bootstrap 2's literal `8C00E0BC` → `8D000000`; pool literal `8C0B15FC` → `0CFF0000`; keyed by Viva's SHA-256 pins | Shrink or move the big locals | Resident out of `8C004000`–`8C007FFF` | Relay copies its 84-byte frame to the top and returns there |
| Parts touched | The serving reader's stage; K-UI's Viva start row (size 0xDE4B20) and trial row | A patch table of many code words; static space for the locals | Every native reader's layout and hooks | The shared relay assembly in every reader |
| Stack checks | The top window, unchanged; a reader whose heap hook serves Viva needs `KUI_NATIVE_TOP_STACK` (V has it). GD parameters admitted (`8C008000`–`8D000000`); stop pages read the stack | IP window, unchanged | IP window, unchanged | As (a) |
| VBR `8C00F400` and handlers | Unchanged: VBR has its own literal | Unchanged | Unchanged | Unchanged |
| `SEGA` fill | Still written, now over dead IP bytes | Unchanged | Unchanged | As (a) |
| All three routes | Yes, once each stage carries it | Yes | Yes | Yes |
| Risk | 64 KiB less pool; peak pool use unknown | Re-entrancy of the locals; static space also needs a pool cut | Breaks accepted geometry; 10 KiB would remain | Every game's relay changes |
| Cost | Two words, two K-UI rows, one reader | High | Highest | Global rollout |

- (b) gains nothing. Moving the three largest frames' 54,272 bytes of
  locals into static data also needs space, which also comes out of the
  pool [design].
- (c) does not fit. The page already sits at `8C0071C0`, and the deepest
  chain found reaches about `8C006800`. That leaves about 10 KiB for a
  16 KiB resident and its stack [count, design].
- (d) works but changes cold code that every installed reader embeds
  (AGENTS.md, global launch policy) [design].
- A variant of (a) writes the game's own entry instead: its first six
  instructions are no-ops, so `8C010000` and `8C010008` can set r15 and
  continue. That is one more code word than the bootstrap literal [program,
  design].
- Writing executable words after the stage's integrity check has precedent:
  the game RAM patches (`include/kui/game_ram_patches.h`) [code].

**Recommended: (a).** Two data words, each with one reader, move the stack
to the top 64 KiB. Everything else reuses accepted rules: the top window
(console-run with Unreal Tournament's first heap call, 7 December 2026,
[cdda-unreal-stack.md](cdda-unreal-stack.md)), Viva's start row, and the
stage's executable writes [design, record].

The window holds 65,280 bytes. That is about 29,400 bytes (28.7 KiB) more
than the deepest chain found plus an interrupt [count, estimate].

## 5. Is any other game affected? (counts only) [count]

`corpus_frames.py` read all 426 corpus programs. Their sizes and SHA-256 all
match `games.json`.

| Count | Programs |
|---|---:|
| a fixed frame of 8 KiB or more | 141 |
| largest frame 8–16 KiB | 45 |
| largest frame 16–32 KiB | 86 |
| largest frame 32 KiB or more | 10 |
| two or more frames of 8 KiB or more | 80 |
| two such frames together larger than the IP window (29,440 bytes) | 63 |

- A frame size is not a depth. A game fails only if big frames nest on one
  path while its stack is in the IP window [inference].
- Unreal Tournament (a 32 KiB frame) moves its own stack to the top window
  [record].
- No other program was traced. Which of the 63 nest their frames is
  unmeasured. Each would need a trace like this study's. Ask the owner
  first.

## Recommendation

**Next step: a spec for "Viva's stack at the top of RAM", trial reader V
only.**

- Scope: under `TOY_VIVA_START`, reader V's stage writes the two words when
  Viva's pins match. The spec must settle:
  - where the stage writes bootstrap 2's literal before `AC00E000`, and
    whether any later check reads the IP bytes;
  - where it writes the pool literal: after the executable integrity check;
  - Viva's start row with pool size 0xDE4B20, in the GUI and in V;
  - K-UI's trial row for the new V;
  - by linked symbols, that V keeps nothing in `8CFF0000`–`8CFFFFFF`.
- Not in this round: Background Off (`f8807cb16561` is under the console
  checkpoint in AGENTS.md) and Background New (Main's shared reader). Viva
  stays broken there until a later round.
- Model and effort: **the session model, high effort, ultracode off.** The
  new part is two data words; the admission and pool rules are accepted
  machinery. Use max only if the spec finds the IP bytes checked after
  bootstrap 2. No step here needs the strongest model.
- The build from the spec: the session model, high. Packaging and records:
  medium.

**Console run (one launch).**

- Game: Viva Rock Vegas (PAL), T-45003D50, V1.002, `1ST_READ.BIN` CRC-32
  148A42B9.
- Settings: CD music On, the other settings as in the 19 December V run
  ([cdda-combined-19dec.md](cdda-combined-19dec.md)).
- Do: start a new game, pass the VMU screen, choose a race type and a
  vehicle, and start a race.
- Look for: no stop page; past the race-type and vehicle menus; a race
  loads with music. If a page appears, photograph it: its SP and PARAM rows
  show where the stack is.
- Controls: **none.** Reader V is selected only for Viva (its trial row is
  bound to Viva's SHA-256). Host checks must show every other program's
  route, record and reader bytes unchanged (AGENTS.md, few controls).
- Bring back: the launch record, as on 19 December, and a photo of any
  page.

## Not measured, not settled

- No upper bound on the depth: 761 pointer calls, the slot cycle, ten
  self-calling functions and 1,574 inconsistent function candidates stay
  open.
- The run tests only the menu path to a race, not the deepest path.
- Viva's peak pool use. The cut takes 64 KiB of about 14 MiB (0.4%).
- The frames of interrupt handlers other than the Holly path.
- Whether a DMA ever moves data at the parked `0CFF0000`.
- Whether V's stage can write bootstrap 2 without tripping a later check.
- Where Background New keeps its map for Viva.
- The development-monitor calls at `AC004000` and `8C004020` under K-UI.
- The prototype on a plain console; the retail disc.
- Which of the corpus's 63 programs with two big frames nest them.
