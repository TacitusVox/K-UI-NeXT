<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the CD music reader delivers a game's disc read into sound memory (Roadsters)

Written 15 December 2026 (CST), from the round 2b console diagnosis
([diagnosis.md](evidence/cdda-f1-later-round-2b/console-2026-12-14/diagnosis.md),
"Fix direction"). The owner asked for it on 15 December ("Accept S5 and
spec"). **Not built. Not run on a console.**

- Intended build effort: high (section 13).
- Evidence: [`evidence/cdda-sound-memory-read-spec/`](evidence/cdda-sound-memory-read-spec/README.md).
- Form: it follows the S5 spec ([cdda-s5-cached-route-bind-spec.md](cdda-s5-cached-route-bind-spec.md)).
- No prototype was built. Every byte count below is an estimate, with a
  stop rule.

Tags:
- [code]: this repository's source at `d95b3d6e`.
- [linked]: read in the bytes of our own builds: round 2b's reader
  `9d30e9155a1e` (a local rebuild whose low resident is the delivered
  module's, SHA-256 `68c11f86…`, as in the diagnosis).
- [program]: read from the owner's Roadsters programs in place, by
  `check_reads.py`. No game byte is in the evidence.
- [record], [console], [count], [estimate], [inference], [design].

## In short

- **The stop** [console, code; the diagnosis]. Both Roadsters stop at
  start-up on the 0x100 page. The game sent a GD REQUEST whose buffer is
  sound memory (`A0830040`). The disc service's `guest()` takes buffers
  in main RAM only, so the REQUEST returns 0, and the dispatch stops the
  game.
- **The read** [program] (section 1). The game's start-up loads three
  sound catalogues (`engines.kat`, `drivers.kat`, `shell.kat`) into its
  audio heap in sound memory. Each one is a single **command 17 (DMA)**
  read of its whole sectors to the physical address
  (`buffer & 1FFFFFFF`, first `00830040`). The game copies the tail of
  each file itself. In all, 769 sectors, 1,574,912 bytes, per launch.
- **The change** [design]. One behaviour change in the CD music reader,
  under a new switch `KUI_NATIVE_GD_SOUND_READ` (recipe flag
  `TOY_GD_SOUND_READ`):
  - the low resident lets the map decide a read destination outside main
    RAM. It rebases a read's destination without forcing it into main
    RAM, and it hands the map the source bytes of each piece;
  - the worker gets a **sound map**. It admits a read into sound memory
    clear of the reader's own rings, and it writes each piece by CPU over
    the G2 bus, by the rules the CD music output already uses. For every
    other address it jumps to the resident's map unchanged;
  - the stage publishes the sound map in the service's map pointer, once,
    with publish and verify.
- **Why the CPU path** (section 3). The reader's bytes come from the SD
  card, not from the drive, so a GD-drive DMA is not available to it at
  all. The DMA alternative would be a G2 DMA, which nothing in the reader
  does today and which the game's own sound code may own. The CPU path
  reuses accepted G2 rules. Whether a real drive's DMA reaches sound
  memory is not established (3.1).
- **Room** (section 4.6). The low resident has **4 bytes** free. The
  change needs about 12 to 22. Under the switch, the resident gives up
  three diagnostic counters that nothing in this recipe reads, one at a
  time, until it fits. Stop if three do not suffice.
- **Reach** (section 5). By code, Roadsters PAL and US. A census of the
  426 programs is not run (unmeasured; it would be a new sweep).
- **K-UI**: no change. Round 2b's K-UI `fdec3387be2a` is kept, and the
  ZIP brings its delivered bytes (section 8).
- **Console** (section 9): Roadsters PAL and US, one launch each, and one
  control, Suzuki Alstare US.

## 1. The read, by program

All [program], from `check_reads.py` (35 checks, all pass;
[check_reads.txt](evidence/cdda-sound-memory-read-spec/check_reads.txt)).
US (`1019`, CRC `F918AAE8`) and PAL (`1018`, CRC `702D56A6`) are the
same code at other addresses. The table gives US / PAL.

| Step | US | PAL | What it does |
|---|---|---|---|
| Start-up | `8C064C5E` | `8C06847E` | Loads `engines.kat`, then `drivers.kat`, then `shell.kat`, each by `bsr` to the loader |
| Loader | `8C063D60` | `8C067580` | File size (`8C074A50` / `8C078F90`); `amHeapAlloc(&buf, size, 32, 2)` (`8C073840` / `8C077D80`, the **audio heap**: its first message is "amHeapAlloc - audio heap not initialized"); `amFileLoad` (`8C074944` / `8C078E84`) |
| File callback | `8C0635C0` | `8C066DE0` | Operation 1 (read) → the read routine |
| Read routine | `8C063790` | `8C066FB0` | Refuses a buffer that is not 32-byte aligned. Reads all **whole sectors straight into the buffer** through the library read. Reads the tail (under 2,048 bytes) into a 32-aligned stack buffer and copies it with the game's CPU |
| Library read | `8C0A8E5E` | `8C0AF1DE` | A 32-aligned buffer takes the aligned path (`8C0A8FC4` / `8C0AF344`). That path passes the handle's halfword +78 as the transfer mode |
| Mode | `8C0A8400` | `8C0AE780` | At open, the handle takes the default halfword (`8C0CD540` / `8C0D38C0`), which is **1**. The per-handle setter (`8C0A8E44` / `8C0AF1C4`) is named by no literal and no `bsr` |
| Request builder | `8C0B5B06` | `8C0BBE86` | Keeps the buffer in r13. Mode 1: **command 17** with `buffer & 1FFFFFFF`. Mode 0: command 16 with `buffer \| A0000000`. Any other mode: error −18 |

So:
- **The command is 17 (DMA)**, with destination `00830040` for the first
  file. That matches the page: r13 `A0830040` at a REQUEST that returned
  0 [console].
- **The form `A08…`** reaches the service only through command 16 (PIO),
  which this program does not use (mode 1 from open, never changed). The
  design admits both forms (section 4.2), and the host model tests both.
- **After the read**, the builder skips its cache maintenance for a
  buffer in area `A0`/`B0` (the `shad #-28; and #14; cmp/eq #10` test
  after the request). The game then reads its data through `A08…`,
  uncached.
- **The library refuses this itself** elsewhere: its `amBankLoad` has the
  message "amBankLoad - can't read an asset into aica memory using gdfs".
  Roadsters' own callback does not use that path.

**Lengths** (the image's file table, `startup-info.json`):

| File | Bytes | Whole sectors by one read | Tail by the game's CPU |
|---|---:|---:|---:|
| `ENGINES.KAT` | 869,152 | 424 (868,352 bytes) | 800 |
| `DRIVERS.KAT` | 349,048 | 170 (348,160 bytes) | 888 |
| `SHELL.KAT` | 359,624 | 175 (358,400 bytes) | 1,224 |
| All three | 1,577,824 | 769 (1,574,912 bytes) | 2,912 |

- `A0830040` is the first allocation (`engines.kat`) [inference: the
  first load, the page's r13]. The heap places the other two above it.
- From `00830040`, the three end below `009B13A0` unpadded [count]. They
  lie above every reader region in sound memory (3.3) and below the
  survey window `009F4000`. The heap's padding and its other allocations
  are not known [unmeasured].
- Other reads into sound memory later in play (for example a track's own
  sounds) are not read here. The same path would carry them.

## 2. Baseline and scope

- **The base** [record: [cdda-f1-later-round-2b-delivery.md](cdda-f1-later-round-2b-delivery.md)].
  - K-UI `fdec3387be2a` (`runtime.kui` and `boot.kui` SHA-256
    `ed78eb95…6fdd1a00`), with the CD music reader `9d30e9155a1e`:
    - 377,272 bytes, SHA-256
      `ed8915b1954d012e26e1003fe5c951d4ffa85807d25a37059283088e8e30d03c`;
    - stage end `8CED8588`.
  - Round 2b's recipe: `docs/evidence/cdda-f1-later-round-2b/build.sh new`
    (A1's flags plus `TOY_HEAP_DIRECT=1`).
  - Round 2b's console run (14 December): the controls played. Roadsters
    stopped as above. Cool Boarders Burrrn 169 played.
- **The source**: the branch head (`d95b3d6e` or later), which holds round
  2b, S1 and S5. Round 2b's recipe does not set S1's or S5's flags, so step
  0 must show that the head rebuilds `9d30e9155a1e` exactly.
- **The recipe**: round 2b's, plus `TOY_GD_SOUND_READ=1`. Not S1's
  `TOY_ZERO_TAIL_CACHED` nor S5's `TOY_ROUTE_BIND_CACHED` (section 12).
- **Kept as it is:**
  - K-UI `fdec3387be2a`; K-UI `5e555cf70a86` (S2, installed) and its
    S5 reader `713ffc33dbcf`;
  - S1's reader `84b6a23bde6c`; the CART lease reader `be05b52800ec`;
    every other reader and module;
  - the delivered native candidate `f8807cb16561`, under AGENTS.md's
    measurement checkpoint.
- **Conditions before commit 1:**
  1. The owner approves this spec (section 10, decision 1).
  2. Verify remote Main's head and merge it if it has moved (AGENTS.md,
     VGA in native reader tests).
  3. `python3 tools/check_gui_lines.py --installed-has 9d30e915` (round
     2b's K-UI side). The installed K-UI is `5e555cf70a86`, which is
     expected to lack it [inference], so the delivery brings K-UI
     `fdec3387be2a` (section 8). Record the result.
  4. The build's step 0 (section 7).
- **In scope:** the resident's three edits (4.1), the worker's sound map
  (4.2), the stage's bind (4.3), the switch and recipe (4.5), the room
  trade (4.6), host tests, the reader-inputs record.
- **Out of scope:** K-UI; every other reader; the CD music output and its
  rings; the drive emulation of CD audio; S1 and S5 (section 12); any read
  into memory other than sound memory (for example video memory).

## 3. Delivering the read: the CPU copy, not DMA

### 3.1 The choice [design]

| | CPU copy over G2 | DMA |
|---|---|---|
| Where the bytes come from | The SD card, through the reader's existing pieces (`write_out`) | — |
| A GD-drive DMA | Not available: the drive does not supply these bytes. The reader answers command 17 from the card | |
| A G2 DMA (RAM → sound memory, `A05F7800`) | Not needed | Possible in principle. Nothing in K-UI's readers programs it. The game's sound code may own those channels. It needs completion handling inside the GD service. No precedent |
| Bus rules | The CD music output's accepted rules (3.2): 32-bit writes, the FIFO empty before each 8, no G2 DMA running | Its own rules, to be designed |
| Cost | About 0.2 to 0.8 s per launch for 1.57 MB [estimate: 2 to 8 MB/s over G2] | Lower, if it worked |

**The CPU path is chosen.** It is the only one with accepted machinery.

**Can a real drive's GD DMA write sound memory?** Not established.
- For: Roadsters is a retail program that issues command 17 to
  `00830040` from its disc [program]. That suggests the hardware path
  works [inference].
- Against: the library's own bank loader refuses such a read, and KOS
  names a "GD-ROM DMA illegal address" event.
- Either way it does not decide this design: the reader's bytes come from
  the card.

### 3.2 The bus rules kept, and the one not kept [code, design]

The CD music output's rules (`src/loader/toy_cdda_output.c`, header) are
kept for every word written:
- the interrupt mask at 15 for the whole copy (the GD service already
  holds it; the map raises it again and restores SR after);
- no write while any of the four G2 DMA channels is enabled or running
  (`A05F7800 + 0x20·n`, +0x14 and +0x18 bit 0). The map waits, bounded;
- the G2 FIFO (`A05F688C`, mask `0x31`) empty before each burst of at
  most 8 writes, and once at the end. Bounded polls (40,000, the output's
  `POLL_LIMIT`);
- 32-bit stores only, through P2 (`A0800000 + offset`).

**Not kept: "nothing with SR.BL set."** The GD service runs every call
with BL set and IMASK 15 (`retail_resident.S`, `.Lirq_mask` =
`0x100000f0` in this profile; "GD calls run with BL set") [code]. So
every piece of a read is delivered with BL set, whether in a GD call, the
stream interrupt or a cooperative visit. The output's rule is a
scheduling rule for optional work that can skip a heartbeat. A game's
read cannot be skipped.
- The copy makes no access that can raise an exception: P2 addresses, the
  MMU off, aligned words.
- Its waits are bounded, so a stuck bus ends on a page, not in a hang.
- This is the one element with **no console precedent** (section 13).

The TMU0 rules (clock profile, 3 ms a stretch) are not applied. The GD
service already masks interrupts for longer than one piece takes. A piece
of 2,048 bytes is 512 writes in 64 bursts [count].

### 3.3 The reader's own sound memory, refused [code, design]

The reader writes sound memory only for the CD music ring. With
`TOY_CDDA_SPARE=1` (round 2b's recipe), its places are fixed
(`place()`, `SPARE_*`):
- AUDIO64: `0xD040` to `0x10000`, guard lines included (fix A);
- MANATEE 1, MANATEE 1 before 1.01.37 and NAMIHEI: `0x15000` to
  `0x18000`; MANATEE 2: `0x16000` to `0x18000`.

The sound map refuses any read whose span meets **`[0xD040, 0x10000)`
or `[0x15000, 0x18000)`** (offsets in sound memory), whatever the
driver. Two static spans keep the check small. They are wider than one
family's ring.

What happens then:
- **At the REQUEST** (validation), the map returns NULL. The REQUEST
  returns 0 and the dispatch stops on check B: **the same 0x100 page as
  on 14 December.** The page cannot tell this from the other refusals.
  The read's address (r13, for Roadsters' builder) tells.
- **At a piece** (a write that fails a recheck, or a bus wait that runs
  out), the map calls the low failure: the same page, with the reason in
  two of its cells (4.2).

Roadsters' reads start at offset `0x30040`, far above both spans [count].

## 4. Design

### 4.1 The low resident: three edits [code, design]

All under `#if KUI_NATIVE_GD_SOUND_READ`. Without the switch, every
translation unit is the same (check 2).

**(a) `guest()`** (`src/core/retail_gd.c`, the `return NULL` for an area
other than `0C`/`8C`/`AC`):

    if(area is not 0c/8c/ac)
        return writing == KUI_RETAIL_MAP_VALIDATE
            ? s->ops.map(s->ops.context, address, bytes,
                         KUI_RETAIL_MAP_SOUND_VALIDATE + align)
            : NULL;

- `KUI_RETAIL_MAP_SOUND_VALIDATE` is `0x40`. The codes are `0x60` (a
  DMA read's destination, align 32), `0x42` (a PIO read's, align 2) and
  `0x41` (GETSCD, align 1). They cannot collide with the map's existing
  codes 0 to 4.
- The map that sees these codes is either the resident's
  (`native_background_map`, before the bind: it stops on any non-RAM
  address, the same page as today) or the worker's (after the bind).
- Only `KUI_RETAIL_MAP_VALIDATE` callers reach it. In this recipe those
  are the REQUEST's read destination and GETSCD. Step 0 lists the
  compiled callers (the stream functions must be absent, as
  `toy_resume_copy.inc`'s `#error` already requires).
- Estimate: +12 to +20 bytes.

**(b) The start rebase** (`src/loader/retail_async.c`, the line that
writes `e.destination`):

    e.destination = (s->destination & 0x1fffffffu) | 0x80000000u;

in place of `(s->destination & 0x00ffffffu) | 0x8c000000u`.
- For every destination `guest()` admits today (`0C`, `8C`, `AC` in
  main RAM), the two give the same value. Check: the host model runs both
  over the whole admitted range.
- For sound memory it gives `0x8083xxxx`, not `0x8C83xxxx`. **Without
  (b), a sound read would be written to main RAM at `8C830040`**, which
  the resident's map may accept after the lease. A mutation drops (b),
  and the host model must catch it.
- Windows CE's piece code already uses this form (`retail_async.c`, the
  CE `piece()` call).
- Estimate: 0 bytes (two literals for two).

**(c) `write_out`'s map call** (the non-stream branch, the only one
compiled):

    uint8_t *out = s->ops.map((void *)bytes, e.destination + offset, count, 1);
    if(out) memcpy(out, bytes, count);

- The first argument is the piece's source, in place of
  `s->ops.context`. The resident's map ignores it (`map_guest`:
  `(void)unused`), so every RAM write is unchanged.
- The sound map copies the piece to sound memory and returns the source
  pointer. `memcpy` then copies the source onto itself, which leaves it
  as it was. Check: the linked `memcpy` is read, and the self-copy is in
  the host model.
- Estimate: 0 to +2 bytes.

Nothing else in the resident changes. The dispatch's stop checks A, B
and C stay as they are.

### 4.2 The worker's sound map [design]

A new file, `src/loader/native_gd_sound.c`, in the worker (NATIVE_SRC,
under the switch), with its own G2 helpers in the form of
`toy_cdda_output.c`'s (`budget`, `drain`, `turn`; host hooks for
`read32`, `write32` and SR, as `KUI_TOY_CDDA_OUTPUT_HOST_TEST` does).
`toy_cdda_output.c` itself does not change.

    uint8_t *kui_native_gd_sound_map(void *context, uint32_t address,
                                     uint32_t bytes, int access)

**Sound form**: area `00` (below `20000000`), `80` or `A0`, and physical
address in `[00800000, 00A00000)`.

1. **Access below `0x40`** (the existing codes):
   - not a write (`access != 1`), or not the sound form: **jump** to the
     resident's `native_background_map` with every argument register
     unchanged. No frame. The linked check pins this as a tail jump.
     RAM reads and writes therefore behave as today.
   - a write to the sound form: step 3.
2. **Access `0x40` or above** (from 4.1 (a)):
   - not the sound form: return NULL (refused; the dispatch stops as
     today);
   - `0x41` (GETSCD): return NULL;
   - `0x60` (DMA) or `0x42` (PIO): admit only if `bytes` is non-zero, a
     multiple of 4, within `00A00000`; the physical address is 32-byte
     aligned for DMA and 4-byte aligned for PIO; and the span meets
     neither refused span (3.3). Then return the address's P2 form
     (non-NULL; the service only tests it). Otherwise return NULL.
3. **A write** (access 1, the sound form; only `write_out` makes one):
   - **recheck**: the source (`context`) is non-NULL; `bytes` is 4 to
     2,048 (`KUI_GAME_DATA_BYTES`, the largest piece: the resume path
     writes whole sectors) and a multiple of 4; the address is 4-byte
     aligned; and the span is in sound memory and meets neither refused
     span. A failed recheck stops (reason 1);
   - save SR and raise IMASK to 15 (BL unchanged);
   - wait until no G2 DMA channel is enabled or running, bounded. On
     timeout, stop (reason 2);
   - for each word: before each 8, the FIFO empty, bounded. On timeout,
     stop (reason 3). Write the word through P2. A source not 4-byte
     aligned is read in bytes and assembled;
   - drain the FIFO once more, bounded (reason 3); restore SR;
   - return the source pointer (4.1 (c)).

**Stop**: the map calls `kui_vmu_observe_low_failure()`, the resident's
existing routine, which ends on the 0x100 page. Before the call it loads
two callee-saved registers:
- one with `0x534D0000 | reason` ("SM", reasons 1 to 3);
- one with the address.

The low failure saves them, and the page's GAME PR, R14 … R8 cells show
the stack words at SP+8 to SP+36, as on 14 December. The build's check
reads the linked low failure, names which two cells carry them, and
gives the SP and PR the page will show for a stop in the sound map.

**Stack**: the sound path's frame is at most 16 bytes, and it calls
nothing but the low failure. It runs on the 352-byte GD stack, the
interrupt stack or the worker's stack. The existing call-graph check of
the 352-byte stack adds the sound map as a node; no bound is loosened.

**Estimate**: worker `.text` +300 to +450 bytes; `.rodata` +12 (4.3);
`.bss` unchanged.

### 4.3 The stage publishes the map [design]

Round 2b added a typed descriptor behind the CD music player's, in the
worker's trace table (`KHR1`, the heap restart handler at table +68)
[linked: the table at `8C10CEC8`: `KTR1` +0, `KLT1` +40, `KCD1` +52,
`KHR1` +68]. This change adds one more behind it, at table +80:

    .long 0x314d534b /* "KSM1" */, 1, C(kui_native_gd_sound_map)

The stage binds it in the same place and the same way as `KHR1`
(`native_heap_restart_stage.inc`, line 274 on), after the region has moved
into the live lease, after the worker is relocated and checked, and
before the game resumes from the heap call:
1. The descriptor lies inside the worker image, with magic `KSM1`,
   version 1 and an entry inside the image (`passive_entry`). Otherwise
   `native_report(8u, …)`.
2. The live region's `shared.service.ops.map` (region + `0x324`) holds
   the resident's `native_background_map` (its address from the
   generated resident symbol header, as `hook_putback_symbols.h` is
   made). Otherwise `native_report(11u, …)`.
3. Write the entry there, `native_publish`, and read it back through P2.
   It must equal the entry. Otherwise `native_report(11u, …)`.

The report details are new values, chosen at step 0 from the free ones
and recorded.

**Before the bind** (bootstrap reads, before the lease), a sound read
reaches the resident's map, which stops on the same page as today, by
another path. Roadsters' reads come after the heap call [console: the
14 December page's region lies in the lease, so the stage had run].

**Every writer of `ops.map`** must be traced at step 0: the resident's
`kui_vmu_native_background_init` (the first value), `manifest_bind`
(copies the region before the stage's bind; it requires
`ops.context` 0 and does not write `ops.map`), the DIRECT32 heap restart
and any other restart path in this recipe. **If any path writes
`ops.map` after the bind, stop and report**; do not add a second bind
without the owner.

### 4.4 What the game sees

- **A read into sound memory, clear of the reader's spans**: the REQUEST
  is accepted. Every piece is written into sound memory by the CPU. The
  read completes as a RAM read does, with the same status and byte count.
- **An overlapping read, or any other non-RAM destination**: refused, the
  same page as 14 December (3.3).
- **A read into main RAM**: unchanged (4.1, 4.2 step 1).
- **The resume fast path** (`toy_resume_fast_publish`, aux): it requires
  `engine.destination == (s->destination & 0x00ffffff) | 0x8c000000`, so
  for a sound read it returns false, and the pieces go through
  `write_out`, one sector at a time. For RAM reads it is unchanged. The
  aux's bytes do not change.

### 4.5 The switch and the recipe [design]

`Makefile.vmu-native-toy-suite`, in the form of the `TOY_DISC_CHECK_PASS`
block:

    ifeq ($(TOY_GD_SOUND_READ),1)
    FLAGS += -DKUI_NATIVE_GD_SOUND_READ=1
    NATIVE_FLAGS += -DKUI_NATIVE_GD_SOUND_READ=1
    NATIVE_SRC += src/loader/native_gd_sound.c
    else ifneq ($(TOY_GD_SOUND_READ),0)
    $(error TOY_GD_SOUND_READ must be 0 or 1)
    endif

- `$(error …)` unless `TOY_CDDA_SPARE=1` and `TOY_CDDA_AUDIO64=1` (the
  static spans of 3.3 assume them).
- The toy-suite-config line prints `TOY_GD_SOUND_READ=1`.
- The legacy resident's flags filter `-DKUI_NATIVE_%`
  (`Makefile.vmu-native-dual-readers`, `LEGACY_FLAGS`), so it builds
  without the switch.

**Which readers.** The CD music reader on round 2b's line only.
- This is a **correctness change** (a read is now delivered that was
  refused), not a performance mechanism. AGENTS.md's shared-loader rule
  ("apply performance mechanisms to every applicable launch family")
  does not require a wider rollout. The disc-check spec (A1) made the
  same call.
- Every native reader shares `guest()`. Whether the Standard, dual or
  CART readers get this is an **owner decision** (section 10). Each would
  need its own spec for its own map and room.
- With CD music Off and Background New, K-UI refuses Roadsters before
  launch [record: the diagnosis], so this reader is the one that meets
  this read.

**K-UI**: no change. The reader's route and records do not change, so K-UI
`fdec3387be2a` admits the new reader as it did `9d30e9155a1e` (check 5).

### 4.6 Room [linked, estimate, design]

**The low resident** (`resident-sci.bin`, 15,868 bytes):
- image end `8C007DFC`; `.bss` (32-byte aligned) `8C007E00` to
  `8C007E80`; the 352-byte hook stack `8C007E80` to `8C007FE0`, fixed by
  symbols; the linker asserts `bss_end ≤ hook_stack_bottom`;
- so **4 bytes** are free. Any growth past 4 bytes moves `.bss` to
  `8C007E20` or later, and it then ends past the stack's bottom.

The change needs about +12 to +22 (4.1). The trade, under the switch
only, one step at a time, rebuilding after each, until the image ends at
or below `8C007E00`:

| Step | Drop | Line | Who reads it | Saves [estimate] |
|---|---|---|---|---:|
| T1 | `++s->diag.exec_calls` | `retail_gd.c` 545 | Nothing in any build; only the host test `test_retail_pace.py`, built without the switch | 6 to 10 |
| T2 | `++s->diag.requests` | 463 | Only the GD stop-page build (`KUI_TOY_GD_STOP_PAGE`), not in this recipe | 6 to 10 |
| T3 | `++s->diag.calls` | 1072 | The same | 6 to 10 |

- The service's layout does not change (the counters stay, at 0). The
  static asserts on their offsets still hold.
- **Stop rule:** if T1 to T3 do not make it fit, stop and report. Do not
  take any other trade without the owner.

**Options rejected:**
- Moving `manifest_bind` (672 bytes) or `background_init` (822 bytes) out
  of the low resident: far more than needed, and both are shared checkers.
- Moving the hook stack: its top must stay below `8C008000` (the linker's
  assert), and it ends at `8C007FE0`.
- A bounce buffer in the resident, flushed later: a completion race, and
  no room.
- Letting `memcpy` write sound memory directly through a P2 pointer: it
  breaks the FIFO rule.
- Admitting sound memory inside the resident's own map: no room, and the
  resident would need the G2 code.

**The worker** (53,056 bytes): its `.bss` ends at `AC10FB20`, and its
stack begins at `AC110840`: 3,360 bytes of gap [linked]. +312 to +462
[estimate]. Stop above +640.

**The stage**: the bind is about +120 to +200 bytes [estimate]; stop
above +384. The stage end moves from `8CED8588`.

**The auxiliary** (30,656), front page (2,236) and the hook (320):
unchanged, byte for byte.

### 4.7 What must stay byte-identical

- With the switch off: the whole reader, `ed8915b1…d03c` (check 1).
- With the switch on: `resident-legacy.bin`, `native-ra-aux.bin`, the
  front page, the hook (check 7).
- Every other module and recipe (check 7), and K-UI `fdec3387be2a`.

## 5. Reach

- **By code** [program]: Roadsters PAL (`702D56A6`) and US (`F918AAE8`).
  Both are K-UI READY programs since round 2b and reach this read at
  start-up.
- **Other programs**: any program whose disc read is refused today for a
  sound-memory destination would now proceed. Which ones is **not
  measured**:
  - a census of the 426 programs for reads into sound memory would answer
    it. The start-up model cannot reach these reads (the diagnosis,
    "The host model"), so it would be a static scan, per SDK family, of
    read builders and audio-heap loaders;
  - cost: a new sweep at high effort, roughly one session [estimate]. It
    is not run (AGENTS.md: ask first). The owner may ask for it
    (section 10).
- **Every other program's route and record** are unchanged: K-UI does
  not change, the reader's records do not change, and RAM reads take the
  same path. Checks 4 to 7 show it on the host.

## 6. Commits

One behaviour change in one source commit, then a record:
1. **The change**: 4.1 (a) to (c), the trade steps taken (4.6), 4.2, 4.3,
   4.5, and the host tests below.
2. **The reader-inputs record** (`config/distribution.json`), after the
   comparisons. No source change.

Then the build's evidence and the delivery record in docs-only commits.
`docs/gui-lines.json` does not change (no K-UI is built).

**Host tests** [design]:
- **`tests/test_native_gd_sound.c`** (a fake bus and SR, as the output's
  host test does), the map's model:
  - **Forms and spans** (validate codes `0x60` and `0x42`): areas `00`,
    `80`, `A0` and `0C`/`8C`/`AC`/`04`/`A5`; physical `007FFFE0`,
    `00800000`, `0080D000`, `0080D040` − 32, each refused span's first
    and last 32 bytes, `00810000`, `00814FE0`, `00818000`, `00830040`,
    `009FFFE0`, a span crossing `00A00000`; bytes 0, 4, 2 MiB and
    2 MiB + 4; DMA misaligned by 4 and 16; PIO misaligned by 2.
  - **GETSCD** (`0x41`) is refused for every address.
  - **Writes**: counts 4, 32, 36, 512, 2,048 and 2,052; sources aligned
    and misaligned by 1, 2 and 3; the FIFO busy for 0, 7 and 39,999 polls
    and for ever; a G2 DMA channel enabled, running, both and neither,
    for a while and for ever; SR before with IMASK 0 and 15, BL clear
    and set.
  - **Each write case shows**: exactly the words of the span written, in
    order, 32-bit, through P2; no other address written; the FIFO tested
    empty before each 8; no write while a channel was busy; SR restored;
    the source returned; and on each stop, the reason and the address in
    the two registers.
  - **The chain**: for codes 0 to 4 on RAM, the resident's map gets the
    same four arguments, and its result is returned.
  - **The rebase**: (b) and the old form give the same value for every
    admitted RAM destination (`0C`, `8C`, `AC`, from `guest_begin` to
    `guest_end`, every 4 KiB and both ends). For `00830040` and
    `A0830040` the new one gives `80830040`.
  - **Mutations**, each of which must be rejected:
    1. no check of the AUDIO64 span;
    2. no check of the MANATEE span;
    3. each span's end taken as inclusive; and, separately, one word
       short (two mutations);
    4. GETSCD admitted;
    5. DMA with 4-byte alignment;
    6. no recheck at the write;
    7. no FIFO wait; and, separately, bursts of 9 (two mutations);
    8. no G2 DMA check;
    9. SR not restored;
    10. NULL returned after a write;
    11. the last word not written;
    12. (b) left out: the write lands at `8C830040`;
    13. (c) left out: the map sees the old context and stops;
    14. sound writes chained to the resident.

    That is 16 in total.
- **Linked pins** (a runner on the built ELFs, in the form of
  `same_code.py`):
  - `guest()`'s new branch passes `0x40 + align` and returns the map's
    result; its RAM path is the same code as `9d30e9155a1e`'s;
  - the rebase literals are `1FFFFFFF` and `80000000`;
  - `write_out` passes the source register as the map's first argument;
  - the sound map's non-sound path is a frame-free jump to
    `native_background_map`'s linked address;
  - the stage's bind writes region + `0x324` and verifies it through P2;
  - the descriptor `KSM1` sits at the trace table + 80;
  - every caller of `ops.map` in the resident, worker, aux and stage is
    listed, with what it passes as the first argument (only `write_out`
    may pass a source).
- **Stack**: the existing 352-byte call-graph check with the sound map
  as a node. The deepest path must stay within its bound.
- **Known failures at the base** (those round 2b's build record names)
  must fail the same way, and no other test may fail.

## 7. Checks for the build

These checks and no more. No game file is needed except check 6's stage
check, which reads the originals in place as round 2b's did.

**Step 0** (host, before commit 1):
- Rebuild `9d30e9155a1e` from the merged head by round 2b's recipe
  (`docs/evidence/cdda-f1-later-round-2b/build.sh new 9d30e9155a1e`). It
  must give SHA-256 `ed8915b1…d03c`.
- List the compiled `KUI_RETAIL_MAP_VALIDATE` callers of `guest()` and
  every caller of `ops.map` (4.1, 6).
- Trace every writer of `ops.map` (4.3).
- Confirm that `execute()` returns before its own `guest(…, 1)` writes
  for a read in this recipe (`KUI_RETAIL_GD_ASYNC`), so `write_out` is
  the only writer of a read's bytes.
- Read the linked low failure: which two page cells the sound map's
  registers reach (4.2).
- **Stop rule:** if the rebuild differs, a stream caller is compiled,
  or a writer of `ops.map` runs after the bind, stop and ask.

1. **Switch off** (the deciding check). At commits 1 and 2, round 2b's
   recipe without `TOY_GD_SOUND_READ` gives `ed8915b1…d03c` exactly.
2. **Preprocessing, switch off.** Every translation unit of the installed
   recipes and K-UI is preprocessed without the switch, in the new tree
   and the base. They must be equal, line markers and blank runs aside.
3. **Host cases**: section 6's tests, with all 16 mutations rejected; the
   existing `retail_gd`, `retail_pace`, output and heap tests unchanged
   and passing.
4. **The linked pins** (section 6).
5. **K-UI's answers with the actual file.** Round 2b's route check
   (`docs/evidence/cdda-f1-later-round-2b/check4.sh`, route E) with K-UI
   `fdec3387be2a` and the new reader. Every row must equal
   `check4-route-E-new-new.jsonl`, the module's digest aside: READY 198,
   Roadsters READY. The production admission of the packaged reader
   passes.
6. **The stage's answers at the new end**: round 2b's stage check
   (`check6.sh`) at `8CED8588` and at the new end: 198 records, the same
   records, the same answers.
7. **Other modules keep their bytes**: round 2b's module comparison
   (`check5.sh`) between the base and commit 2. Within the new reader,
   `resident-legacy.bin`, `native-ra-aux.bin`, the front page and the hook
   are identical to `9d30e9155a1e`'s.
8. **VGA**: `make test-game-vga`, and `tools/check_native_test_vga.py` on
   the new reader.
9. **Room** within 4.6's stop rules (round 2b's `room.sh`, base and new).
   Record which trade steps were taken.
10. **gui-lines**: `python3 tools/check_gui_lines.py --installed-has
    9d30e915`, before the build and before packaging. Record the result.

Then one independent read of commit 1, which checks section 13's three
named elements.

## 8. Delivery

A manual-copy ZIP, named in America/Chicago time with the builds:
`KUI-CD-Music-soundread-<DDMMMYYYY>-<HHMM>-CST-fdec3387be2a-<reader build>.zip`.

It holds:
- `KUI/apps/games/retail-native-cdda.kui`: the new reader;
- `KUI/boot.kui` and `KUI/runtime.kui`: K-UI `fdec3387be2a`, the
  delivered bytes (`ed78eb95…6fdd1a00`, both identical), copied from
  round 2b's evidence, not rebuilt. Needed because the installed K-UI
  `5e555cf70a86` does not admit Roadsters (check 10);
- `KUI/SURVEY/STREAM.TXT`: blank, 100 slots, a new ID;
- `CONTROL/KUI/apps/games/retail-native-cdda.kui`: round 2b's
  `9d30e9155a1e`, the way back;
- `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.

Not in it: the CART lease reader; S5's reader; KUPs, banks, selection
records, settings, cards, saves, games.

The README's first step: confirm that the Diagnostics page's first line
names K-UI `fdec3387be2a` (no photo). The README also says that going
back to S5's state means copying back K-UI `5e555cf70a86` and the reader
`713ffc33dbcf` from their own ZIP.

Before packaging, run `runtime_package verify` on the reader and K-UI.

## 9. The console round

**Settings**: Background loading New (X), CD music On, Virtual VMU Off;
a cold CD boot from the copied root before each launch, not Restart K-UI.
**One launch per game, no repeats.** End each with the report gesture
once the game plays (for Roadsters, at the menus or in a race), so
`STREAM.TXT` names the reader's build and the program's CRC-32.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Role |
|---|---|---|---|---|
| R1 | new | Roadsters (PAL, T22901D 50) | `702D56A6` | target |
| R2 | new | Roadsters (US, T22901N), if at hand | `F918AAE8` | target |
| C1 | new | Suzuki Alstare Extreme Racing (US, T17703N) | `3F0D3574` | the one control |

**Why C1.** After the bind, **every** read of every game goes through
the changed code: the rebase (b), the new first argument (c) and the
sound map's jump to the resident's map. Suzuki US is round 2b's control
on the same K-UI, reader line and settings. It played with CD music on
14 December (MANATEE 1, the ring at `0x15000`, 9,619 KiB of music)
[console]. It shows that RAM reads and the CD music ring are as before
with the sound map in place. Host checks 4 to 7 cover every other
program's route, record and bytes, so there is no second control.

**Not run**: Rippin' Riders (its heap restart is outside this change,
and step 0 traces the restart path); other CD music games; repeat
launches (the change acts on every launch alike).

**The decision it answers**: does Roadsters pass its start-up sound load
and play, with CD music, on both pressings? Does Suzuki play as before?

**Expected** [estimate]:

| Run | Expected |
|---|---|
| R1, R2 | Past the bootstrap with no page. Start-up about 0.2 to 0.8 s longer than a RAM load of the same bytes would take. The game's own sounds play (they are the loaded catalogues). The title, menus and a race. CD music in the race, if it uses it |
| C1 | As on 14 December |

| Result | Meaning | Next |
|---|---|---|
| R1 and R2 reach the menus and race; C1 as before | The fix works | Accept. Then the combining build (section 12) |
| R1 or R2: the 0x100 page, rows as on 14 December (PR `8C006EAA`, SP `8C007F7C`, r13 `A08…`) | The REQUEST was still refused: the bind did not happen, a check refused the span, or the old reader ran | Check `STREAM.TXT`'s build line first. Then the span against 3.3. Diagnosis at medium effort |
| The page with "SM" and a reason in its cells (4.2) | A piece was refused at the write: 1 recheck, 2 a G2 DMA channel stayed busy, 3 the FIFO did not drain | The reason names the check. Diagnosis at high effort; reason 2 may need the owner's decision on the G2 DMA rule |
| A stage report (8 or 11) with a new detail | The bind's checks failed: the descriptor, the old map value, or the readback | High effort; the detail names the check |
| Past the sound load, then a different page | The next blocker in Roadsters, not this read | Run the same disc on CONTROL to confirm the old stop. Diagnosis at high effort if the page names its check; max if not |
| A hang or a blank screen with no page | The copy with BL set, the bus, or wrong data in sound memory (silent sound driver) | Same disc on CONTROL. Max effort; the strongest model only with the owner's go-ahead |
| The game plays, but its sounds are wrong or missing | The bytes written differ from the disc's | High effort: compare the host model with a captured piece |
| C1 differs from 14 December | The change broke RAM reads or the ring | Stop. Run C1 on CONTROL. High effort |

## 10. Owner decisions

1. **Approve** this change as specified: the CPU path, the two static
   refused spans, the diagnostic-counter trade, the CD music reader on
   round 2b's line only, built at high effort.
2. **Other readers.** Recommended: none now. The Standard, dual and CART
   readers share `guest()` but need their own map and room. Each would be
   its own spec.
3. **The census** of sound-memory reads over the 426 programs (5).
   Recommended: not now. It would find other titles this change reaches
   and is a new sweep of about one session at high effort.
4. **Games**: Roadsters PAL and US (if at hand), plus one control (Suzuki
   Alstare US): three launches.

## 11. Not established

- Nothing here was built or run on a console. No prototype exists; every
  byte count is an estimate.
- **Whether a real drive's GD DMA can write sound memory** (3.1). It does
  not decide this design.
- **A G2 write with SR.BL set** from inside the GD service. Every write is
  bounded and exception-free by design; it has no console precedent.
- **The G2 DMA state at these reads.** If Roadsters keeps a G2 DMA channel
  enabled while it loads, the map stops with reason 2.
- **Whether the room trade fits.** If T1 to T3 do not suffice, the build
  stops.
- **The copy's time** (0.2 to 0.8 s): not measured.
- **Whether Roadsters' sound driver or its ARM touches the heap while the
  catalogues load.** Not read.
- **Whether any restart path rewrites `ops.map`** (4.3): traced at
  step 0, not yet.
- **The heap's later allocations**, and any later read into sound memory
  in play: not read.
- **The census** of other programs (5).
- **What comes after the sound load** in Roadsters: no host model reaches
  it.

## 12. Later

- **The combining build** (A1 + S1 + S2 + S5 + round 2b + this). Do not
  design it here, and do not combine in this round.
  - After this change is accepted, one build on the head: round 2b's
    recipe plus `TOY_ZERO_TAIL_CACHED=1`, `TOY_ROUTE_BIND_CACHED=1` and
    `TOY_GD_SOUND_READ=1`, with the one K-UI that carries both round 2b's
    and S2's K-UI sides.
  - The sites look disjoint: this change touches the low resident, a new
    worker file and one stage bind. S1 and S5 touch the stage's cached
    scopes. Room in the low resident is the one shared constraint: S1 and
    S5 add nothing there [inference, to be checked by that build's room
    check].
  - That build reruns its own route, stage and room checks. Whether it
    needs a console round is the owner's decision then.
- **Other readers** (section 10, decision 2).

## 13. Effort per later step

Under AGENTS.md's 14 December rule. The strongest model is used only with
the owner's go-ahead, and only after max effort has tried.

| Step | Effort | Ultracode |
|---|---|---|
| The build from this spec (step 0, commits 1 and 2, checks 1 to 10) | high | off |
| The one independent read | high, a separate agent | off |
| Packaging, records | medium | off |
| Reading a console result that is as expected | medium | off |
| The 14 December page again (a refusal) | medium | off |
| An "SM" page, or a stage report with a new detail | high | off |
| A different page after the sound load | high (max only if unsettled) | off |
| A hang or blank screen with no page | max; the strongest model only with the owner's go-ahead | off |
| The census (if the owner asks) | high | off |

**Why high, not max, for the build.** It reuses accepted machinery:
- the CD music output's G2 rules (32-bit, FIFO before each 8, G2 DMA
  idle, IMASK 15);
- round 2b's typed descriptor and stage bind (`KHR1`), and the stage's
  publish and verify;
- the resident's existing map, failure and stop page;
- a switch in the form of `TOY_DISC_CHECK_PASS`.

Three elements have **no console precedent**. The independent read
checks each:
1. G2 writes with SR.BL set, from inside the GD service (3.2);
2. a disc read completed by a CPU copy into sound memory, with the map's
   context carrying the source (4.1 (c));
3. the service's map pointer replaced after start-up by the stage (4.3).

Each is covered by the host model and its mutations. None needs a
mechanism beyond those listed.

## 14. Working names

- **Switch**: `KUI_NATIVE_GD_SOUND_READ`; recipe flag `TOY_GD_SOUND_READ`.
- **Sound map**: `kui_native_gd_sound_map` in
  `src/loader/native_gd_sound.c`; descriptor `KSM1`.
- **Access codes**: `KUI_RETAIL_MAP_SOUND_VALIDATE` (`0x40`) + alignment:
  `0x60` DMA, `0x42` PIO, `0x41` GETSCD.
- **Refused spans**: `[0xD040, 0x10000)`, `[0x15000, 0x18000)` in sound
  memory.
- **Stop marker**: `0x534D0000 | reason` ("SM"), reasons 1 recheck, 2 G2
  DMA busy, 3 FIFO.
- **Room steps**: T1 `exec_calls`, T2 `requests`, T3 `calls`.
- **Runs** R1, R2, C1: section 9.
