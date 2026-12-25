<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: Deep Fighter diag A, the GD STOP page names the failing step

Written 20 December 2026, about 02:30 CST. It follows
[the GD STOP diagnosis](cdda-deep-fighter-gd-stop-diagnosis.md), its
direction A. Docs and host reads only: **not built, not run on a
console.** The build should run at high effort.

Tags: [code] this repository's source, or a module's bytes; [host] read
or computed on the host (a disassembly, a layout, a count); [records] an
earlier K-UI document or the owner's recorded run; [inference] reasoning,
not a reading; [not established] open. Choices made here are untagged:
they are the spec.

## In short

- **What it is.** The fix A standalone reader (`2397bf1951ca`) with its
  reads unchanged. When a read of the disc image ends with
  `KUI_GD_ERROR_IO`, it records one word, STEP: which step ended the
  read, that step's result, whether it was found in the card interrupt,
  whether the card bus had latched a fault, and the SCI status byte. The
  GD STOP page shows STEP and the card stream's eleven totals under the
  existing FN, CMD, LBA, COUNT and DEST rows.
- **Switch.** A new switch, `KUI_NATIVE_STOP_STEP`, and a recipe variable,
  `STANDALONE_STOP_STEP`, on `Makefile.native-standalone-general`. Both
  are off in every other recipe. Host checks must show every other reader
  rebuilds to its delivered bytes.
- **Room.** Fix A left 12 bytes before `.bss` meets the guarded stack
  [records]. The additions cost about 210 to 260 bytes [inference]. Room
  comes from two places, both only under the switch:
  - a stop-page-only line renderer: letters, digits and spaces, and no
    per-line clear, as the DMA and VRAM profiles already use. About 110
    to 160 bytes [host, inference].
  - four GD diagnostic counters the page no longer shows. About 24 to 34
    bytes [host, inference].
  The fit is **not established** until trial T1. Section 4 gives the
  order of what to drop if it does not fit.
- **Control.** A control is needed. The change reaches the read path
  (one store at each read start, and three counters gone from the GD
  calls), not only the stop page. One launch of Speed Devils (US).
- **The run.** One cold launch of Deep Fighter disc 1, Europe. Bring back
  a photo of the whole stop page and `launch-timing.txt`.

## 1. Baseline and scope

- **Base.** The fix A module, label `2397bf1951ca`. File 72,884 bytes,
  payload 72,820, payload CRC-32 `26862E0F`, SHA-256
  `194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b`
  [records: `cdda-deep-fighter-fix-a-delivery.md`]. A copy is
  `docs/evidence/cdda-deep-fighter-fix-a-build/retail-native-standalone-2397bf1951ca.kui`.
- **How the base is made** [records, code]. `tools/build_standalone_disc_header.py`
  replays it:
  - a worktree at `bcbd183be2f94b56ae257b0b2b3e0175cc39a9c2`;
  - Main's VGA stage lines from `5032d31d` (`build_vga_sd.source_update`);
  - a check that this equals installed `5032d31d211d` (`0b657f02…`);
  - `git apply` of fix A's diff (`b3321ec9`), with no fuzz;
  - a build with `STANDALONE_DISC_HEADER=1`.
- **The question.** On three pressings, Deep Fighter's start stops with
  GD STOP after a PIO read of `TEXTURE.PAK` (photo 1: LBA `5750D`, COUNT
  8, DEST `AC4B5DA8`). The read ended with `KUI_GD_ERROR_IO`, and the
  page does not say why [records: the diagnosis, section 1]. This build
  answers which step ended the read, and what the card stream saw before.
- **Not in scope.** No fix. No retry change. No change to France's
  refusal (direction B). No K-UI change. No other reader. No SCI2 or
  other SD driver: the reader stays on the old SCI driver.
- **K-UI.** Installed K-UI `8132389774cc` [records: `docs/gui-lines.json`].
  It admits the standalone by route and capability record, not by bytes
  [records: the fix A spec, section 6]. The record does not change.

## 2. The page (point 1)

### 2.1 Rows

Rows today [code: `retail_resident.c` base 820–840, HEAD 862–887;
`retail_display.c` 253–262, 353–380]:

- `retail_display_restore` clears the frame and draws `BUILD <label>`.
- At row 108: the label, `GD STOP` (or `RET`).
- `FN CMD`, then two words from `service.diag.last_function`.
- `LBA COUNT DEST`, then three words from `service.diag.last_lba`.

Each `retail_display_values` call draws a legend line, then a line of up
to five 8-digit hex words. Lines are 22 pixels apart. A line past y = 444
wraps to 124 [code: `retail_display.c` 152–153].

The diag build adds four rows, inside `native_stream_report`:

| Line y | Legend | Words | Source |
|---|---|---|---|
| 20 | `BUILD <label>` | | existing |
| 108 | `GD STOP` | | existing |
| 130, 152 | `FN CMD` | 2 | `service.diag.last_function`, `last_command` (existing) |
| 174, 196 | `LBA COUNT DEST` | 3 | `service.diag.last_lba`, `last_count`, `last_destination` (existing) |
| 218, 240 | `STEP` | 1 | `service.diag.rejected` (reused as STEP storage, 2.3) |
| 262, 284 | `SD DMA PIO CMD KEEP` | 4 | stream stats 0–3 (existing rows) |
| 306, 328 | `SD OVR CRC TOK FOR` | 4 | stream stats 4–7 (existing rows) |
| 350, 372 | `SD FIX AHEAD DEFER` | 3 | stream stats 8–10 (existing rows) |

- The last line ends at y = 386. Nothing wraps [code: 22-pixel pitch,
  wrap above 444].
- The three SD rows are the existing `KUI_NATIVE_STREAM_REPORT` rows,
  unchanged [code: `retail_resident.c` base 774–779, HEAD 789–794]. The
  diag recipe turns that switch on with its own.
- The SD rows add no work during play. They read totals the stream keeps
  in every standalone build. `STREAM_OBSERVE` is empty only for
  `KUI_NATIVE_GD_DMA_STREAM` [code: `sci_stream.c` 55–60].
- The totals count from the resident's start. `kui_sci_stream_open` does
  not zero them [code: `sci_stream.c`, no store to `s.stats` outside the
  counters]. That the region starts zeroed is [inference]; H6 checks it.

The STEP row goes at the start of `native_stream_report`. That function
is identical at the base and today, so the diff applies to both trees
[code]. The `FN CMD` and `LBA COUNT DEST` lines differ between the base
and today (`#if !KUI_NATIVE_RAM_MAP_LOW` at HEAD), so they are not
touched [code].

### 2.2 The STEP word

*Added 24 December 2026:* the table below is for the old card driver. For the reader with SCI3 and runs, use the one in
[cdda-deep-fighter-run-reader.md](cdda-deep-fighter-run-reader.md#reading-the-page).

STEP is one 32-bit word, printed as 8 hex digits. From the right:

| Digit (from the right) | Bits | Name | Meaning |
|---|---|---|---|
| 1 | 0–3 | R | The step's result (table below) |
| 2 | 4–7 | S | The step: 1 bus open, 2 locate at the read's first block, 3 `failure()`, 4 `feed()` |
| 3 | 8–11 | I | `e.in_irq` at the moment: 1 = in the card's SCI interrupt; 0 = in a GD call |
| 4 | 12–15 | F | `port.fault`: 1 = the card bus had latched a fault |
| 5–6 | 16–23 | SSR | SCI1 status register (`FFE00010`) at the moment |
| 7–8 | 24–31 | | always 0 |

R by step:

| S | Step | R |
|---|---|---|
| 1 | `start()`: `open_bus()` failed | 0 |
| 2 | `start()`: `kui_retail_cursor_begin()` failed; its `locate()` found no extent | 9 (`KUI_GAME_RANGE`) |
| 3 | `failure()` ended the read | the stream result: 7 RESET; or 2 BUSY, 3 COMMAND, 4 TOKEN, 5 CRC, 6 OVERRUN at the ninth failure in a row |
| 4 | `feed()` refused a block | 12 = `C` (`KUI_GAME_MODE`, a sector header byte); 9 (`KUI_GAME_RANGE`, no extent for the next block) |

[code: `sci_stream.h` result enum OK 0 … RESET 7; `game_image.h`
RANGE 9, MODE 12; `retail_cursor.c` 6–33, 55–80]

- **RESET's sub-reason** is F with the SSR byte.
  - F = 1: the bus latched a fault. In this build that happens in
    `wait_flag`: an SCI error flag, or no flag within the poll limit
    [code: `sci_sd_bus.c` 234–257]. SSR error bits (`20` ORER, `10` FER,
    `08` PER) then point to an SCI error; none point to a time-out
    [inference: `wait_flag` writes SCR, not SSR].
  - F = 0: a stream register check returned RESET: stream open, token
    wait, card stop, start, module reset, hand-off or DMA start [code:
    `sci_stream.c` base 315, 400–450, 486, 509, 518–557]. Which one is
    not recorded.
- **The ninth failure's last result** is R itself (2 to 6). `failure()`
  ends the read when `++e.retries > RETRIES` (8) [code: `retail_async.c`
  base 457, HEAD 463].
- **I** says where the step ran. In this build `e.in_irq` is 1 in
  `kui_retail_async_irq` and 0 elsewhere [code: base 1692–1697; the
  value 2 is Toy-only, 1444]. I = 1 means the read failed in the
  interrupt, before this call: the diagnosis's case (b). I = 0 means the
  read failed inside a GD call. S = 1 or 2 is always inside the REQUEST
  call that started the read: case (a) [code: `start()` runs only from
  that call, base 1609].
- **The SSR byte** is only a hint. The stream's `finish()` clears SSR's
  flags before it returns [code: `sci_stream.c` base 859, `FLAGS` = `0x38`], so an error
  bit may already be gone [inference]. It is the first thing dropped if
  room is short (4.5).

### 2.3 STEP's storage

- STEP is stored in `service.diag.rejected` (region offset `0x3C4`)
  [host: fix A's resident; static asserts in `vmu_native_passive.c`]. No
  new byte of `.bss` is used.
- Under the switch, the GD service no longer increments `diag.rejected`
  (3.3). This is needed, not only for room. In case (b) the game's next
  REQUEST is refused as owned, and `++diag.rejected` would change STEP
  [code: `retail_gd.c` base 1155, HEAD 1204].
- STEP is cleared to 0 when a read starts (3.1). So STEP always belongs to
  the last read started.

### 2.4 Decode table for the owner

Read the last four digits of STEP as F I S R. Ignore digits 5 and 6
unless the table says so.

| STEP ends in | The read ended at | What it means |
|---|---|---|
| `0010` | Bus open, at the read's start | The card bus or the stream did not open. |
| `0029` | Locate, at the read's start | No card extent covers the read's first block. |
| `x037` or `x137` | `failure()`: RESET | With F = 1 (`1037`, `1137`): the bus latched a fault (an SCI error or a time-out). With F = 0 (`0037`, `0137`): a stream register check failed. |
| `x033` / `x133` | The ninth failure; last: COMMAND | The card refused or did not answer the read command. |
| `x034` / `x134` | The ninth failure; last: TOKEN | No data token in time. |
| `x035` / `x135` | The ninth failure; last: CRC | The block's CRC was wrong. |
| `x036` / `x136` | The ninth failure; last: OVERRUN | The receive overran. |
| `x032` / `x132` | The ninth failure; last: BUSY | The DMA channel was busy. Not expected [inference]. |
| `x04C` / `x14C` | `feed()`: MODE | A sector's sync or mode byte in the image is wrong. |
| `x049` / `x149` | `feed()`: RANGE | No card extent covers the next block. |
| `00000000` | No IO step | The stop is a refusal (place 2 or 3), not an image read. |

- Third digit 1 = found in the interrupt (case b); 0 = in a GD call.
- Digits 5–6 (SSR): `84` is idle (TDRE, TEND) [inference]. `20`, `10` or
  `08` added = an SCI error flag was still set.
- Any other value: record it as seen; it is a new question.

SD rows [records: `docs/native-stream-control-README.md`]:

| Row | Words |
|---|---|
| `SD DMA PIO CMD KEEP` | DMA blocks, PIO blocks, CMD18 starts, kept-block uses |
| `SD OVR CRC TOK FOR` | overruns, CRC errors, token errors, foreign channel events |
| `SD FIX AHEAD DEFER` | overrun repairs, repairs a byte ahead, deferred repairs |

## 3. Where each step is recorded (point 2)

### 3.1 The sites

Line numbers are base (`bcbd183b`) and today (`fc4f805a`) [code].

| Site | File, base line / today | Change under the switch |
|---|---|---|
| Helper `stop_step()` | `src/loader/retail_async.c`, before `failure()` (base 442 / today 448) | New `noinline` function (3.2) |
| Clear at read start | `retail_async.c` `start()`, after `e.failed = 0; e.retries = 0; e.active = 0;` (1025 / 1144) | `R.shared.service.diag.rejected = 0;` |
| S1 bus open, S2 locate | `start()` failure branch, after `e.failed = KUI_GD_ERROR_IO;` (1077 / 1205) | `stop_step(e.opened ? 0x29 : 0x10);` |
| S3 `failure()` | after `if(++e.retries > RETRIES …) e.failed = …;` (457 / 463) | `if(e.failed) stop_step(0x30 \| result);` |
| S4 `feed()` | the feed line (839 / 955) | keep feed's result; on failure set `e.failed` and `stop_step(0x40 \| fed)` |
| STEP row | `src/loader/retail_resident.c` `native_stream_report` (774 / 789) | `retail_display_values("STEP",&service.diag.rejected,1u);` first |
| Counters | `src/core/retail_gd.c` (3.3) | three counter updates left out |

- **S1 or S2.** The branch's condition is `(!e.opened && !open_bus()) ||
  kui_retail_cursor_begin(...) != KUI_GAME_OK` [code: base 1073–1076].
  `e.opened` is set only by a successful `open_bus()` [code: base 411–413]. So
  at the branch, `e.opened` = 0 means the bus open failed, and 1 means
  `locate()` failed. `locate()` returns only RANGE or OK [code:
  `retail_cursor.c` 27].
- **No other IO site in this build.** The other `e.failed =
  KUI_GD_ERROR_IO` stores are Windows CE only (`write_out`, `piece`),
  VMU loan only (`native_loan_fault`, `loan_fault`), or the dead
  synchronous EXEC path [code: `retail_async.c` 499, 508, 524, 1108,
  1261; `retail_gd.c` 568, 780, 871]. H7 confirms in the linked resident.
- **One write per failed read.** After `e.failed` is set, the delivery
  loop returns at its next check (`if(!e.active || e.failed) return;`)
  [code: base 793]. So a second site cannot run for the same read
  [inference; H6 checks it].
- **Replay fit.** Each site's three lines of context are identical at the
  base and today [code: compared windows; `git diff bcbd183b HEAD` hunks
  at base 1064 and 1078 leave 1071–1080 unchanged]. The start branch is
  tight: base 1081 differs (`#ifdef KUI_RETAIL_CE` against `#if
  KUI_RETAIL_CE_READAHEAD`), so the hunk must not reach past base 1080.

### 3.2 The code

The header `include/kui/native_stop_step.h` (5.1) holds the switch and
the step constants. `retail_async.c` and `retail_resident.c` include it.

```c
#if KUI_NATIVE_STOP_STEP
/* Stop page only: the step that ended this read (docs/cdda-deep-fighter-diag-a-spec.md).
 * Runs only where a read ends with KUI_GD_ERROR_IO. */
static void __attribute__((noinline)) stop_step(uint32_t code) {
    code |= e.in_irq << 8 | (uint32_t)R.shared.port.fault << 12;
#ifndef KUI_RETAIL_ASYNC_TEST
    code |= (uint32_t)*(volatile uint8_t *)UINT32_C(0xffe00010) << 16;
#endif
    R.shared.service.diag.rejected = code;
}
#endif
```

In `failure()`:

```c
    if(++e.retries > RETRIES || result == KUI_SCI_STREAM_RESET) e.failed = KUI_GD_ERROR_IO;
#if KUI_NATIVE_STOP_STEP
    if(e.failed) stop_step(KUI_STOP_STEP_FAILURE | result);
#endif
```

At the feed:

```c
#if KUI_NATIVE_STOP_STEP
            {
                enum kui_game_result fed = kui_retail_cursor_feed(&e.cursor, block);
                if(fed != KUI_GAME_OK) {
                    e.failed = KUI_GD_ERROR_IO;
                    stop_step(KUI_STOP_STEP_FEED | (uint32_t)fed);
                }
            }
#else
            if(kui_retail_cursor_feed(&e.cursor, block) != KUI_GAME_OK) e.failed = KUI_GD_ERROR_IO;
#endif
```

- `e` and `R.shared` are the region, reached through
  `kui_retail_async_region_storage` (`8C007010`) [host: fix A's
  disassembly]. The helper uses no `.bss` and no stack beyond its call.
- Every edit sits inside `#if KUI_NATIVE_STOP_STEP … #endif` (or the
  `#else` keeps the original line). So every other recipe preprocesses
  the file to the same tokens (H3).
- Under `KUI_RETAIL_ASYNC_TEST` the SSR read is left out, so the host
  harness needs no hardware.

### 3.3 Counters left out (room source R2)

In `src/core/retail_gd.c`, only when `KUI_NATIVE_STOP_STEP &&
defined(KUI_RETAIL_GD_ASYNC)`:

| Counter | Base / today | Change |
|---|---|---|
| `++diag.calls` | 1052 / 1101 | `#if/#else`: the same `DIAG_OBSERVE` without `++s->diag.calls`; `last_function` and `last_command` stay |
| `sectors_read`, `read_steps` in `kui_retail_gd_progress` | 921 / 970 | left out |
| `++diag.rejected` | 1155 / 1204 | left out (required, 2.3) |

- These lines are identical at the base and today, with no nearby hunk
  [code].
- `diag.requests` and `diag.exec_calls` are not touched. Their lines are
  wrapped in `KUI_NATIVE_GD_SOUND_READ` today and not at the base, so a
  patch would not apply to both [code: HEAD 486, 573].
- The other `read_steps` and `sectors_read` updates are in the Windows
  CE or synchronous paths, not compiled here [code: 566–570, 777–784,
  869–875]. So no code writes them in this build [inference; H7 checks].
- None of these counters is on the page. Whether K-UI reads them after a
  return to the menu: H7 searches the GUI source. Deep Fighter's run
  stops before any return either way.

### 3.4 No change to reads or timing beyond a store

- `stop_step()` runs only after `e.failed` is set. That read is over, and
  the next GD call shows the stop page. At most once per launch
  [code, inference].
- The clear is one store per read start, next to three existing stores
  [code].
- R2 removes a load, an add and a store from each GD call and each
  progress report [host: `++calls` is 6 bytes at `gd_dispatch`,
  `8C005C84`]. Reads, retries, the PIO switch at the third try, DMA,
  interrupt levels and the card lease are untouched [code].
- The renderer change (4.3) runs only on the stop page, after the reader
  has stopped [code: `retail_display_line` is called only by the page;
  H7 checks].
- Timing is not measured. `launch-timing.txt` covers K-UI's preparation,
  which does not change [records: AGENTS.md].

## 4. Room (point 3)

### 4.1 The limit

Fix A's resident [host: `docs/evidence/cdda-deep-fighter-fix-a-build/h4/record.json`
and `h4/on/resident-sci.map`]:

| Item | Address or size |
|---|---|
| Image end (`__retail_resident_binary_end`) | `8C007014` |
| `.bss`, 32-aligned | `8C007020`–`8C007EA0` (`0xE80`) |
| Guarded stack | `8C007EA0`–`8C008000` (352 bytes) |
| Growth that still links | 12 bytes |

- `.bss` starts at the image end rounded up to 32. It must end at or
  below `8C007EA0`, the linker's stack bottom for the 128-slot map [code:
  `retail_resident_async_low.ld`].
- So the image may grow by 12 bytes at most. If it shrinks by 20 bytes or
  more, `.bss` moves down 32 and leaves 32 bytes spare [host].
- This build adds nothing to `.bss`: STEP reuses `diag.rejected`.

### 4.2 Cost of each piece

| Piece | What | Estimate (bytes) | Basis |
|---|---|---|---|
| P1 | `stop_step()` and its four call sites and the clear | 50–64 | [inference] helper about 30–40 with pool; each site 4–8 |
| P2 | `STEP` row: legend and one call | 26–32 | [inference] 8-byte string; argument set-up and call |
| P3 | Three SD rows (`native_stream_report`) | 120–150 | [records: one row cost about 44–52 bytes, `cdda-speed-devils-ram-map-delivery.md`] |
| P4 | SSR byte in the helper | 12–16 | [inference] |
| **Total** | | **about 210–260** | |

### 4.3 Where the room comes from

**R1, a stop-page renderer** [host: disassembly of fix A's
`resident-sci.bin`, `sh-elf-objdump -b binary -m sh4 -EL
--adjust-vma=0x8c004000`]. `retail_display_line` is `8C004224`–`8C0043DC`,
about 440 bytes with its pool. Three of its parts can go, under
`(… || KUI_NATIVE_STOP_STEP) && defined(KUI_RETAIL_ASYNC)`, exactly as the
DMA-stream and VRAM profiles already do [code: `retail_display.c`]:

| Part | Lines | Existing condition to extend | Saves |
|---|---|---|---|
| R1a: no per-line clear | 155 | `KUI_NATIVE_GD_DMA_STREAM && defined(KUI_RETAIL_ASYNC)` | about 32–45 (`8C004282`–`8C0042A2` plus set-up) |
| R1b: letters, digits and spaces only | 201, 212 | `KUI_NATIVE_GD_VRAM_DMA && defined(KUI_RETAIL_ASYNC)` | about 100–115 (punctuation at `8C004376`–`8C0043DA`) |
| R1c: pixel pairs as word stores | 222 | `KUI_NATIVE_GD_DMA_STREAM && defined(KUI_RETAIL_ASYNC)` | unknown; keep only if T1 shows it smaller |

- **Why the page looks the same** [code, inference]:
  - Restore fills the whole frame with `0x0864`, the clear's own colour,
    and the page never reuses a line. So R1a leaves the same pixels.
  - Every string the page draws is letters, digits and spaces: the
    legends, `BUILD <label>` (lower-case hex, folded to upper case), `GD
    STOP`, `RET` and hex words. So R1b draws the same glyphs. H7 lists
    every string that reaches `retail_display_line` in the linked
    resident.
  - R1c writes the same 2×2 pixels; `x` is always even [code: comment at
    `retail_display.c` 188–190].
- The stage compiles `retail_display.c` without `KUI_RETAIL_ASYNC`, so
  its renderer does not change [code].
- Total R1: about 110 to 160 bytes [inference].

**R2, three counters** (3.3). About 24 to 34 bytes: `++calls` 6 [host],
the progress pair 8–12, `++rejected` with its test 10–16 [inference].

**Room in all:** 12 + R1 + R2 ≈ 146 to 206 bytes, against 210 to 260
needed. **It may be short by up to about 110 bytes** before any drop
[inference]. The drops in 4.5 recover about 70 to 100.

### 4.4 The trial builds

Trials run in the replay tree of section 6, in scratch, before commit 1.
They are not committed. Each one records the image end, the `.bss` start
and end, and the growth against fix A, in `trial-room.txt` in the build
evidence.

| Trial | Build | Answers |
|---|---|---|
| T0 | The replay with fix A only (`STANDALONE_STOP_STEP=0`) | Equals `194f92e6…`; growth 0; room 12 |
| T1 | Everything: P1–P4, R1a–c, R2 | Total growth. Fits if growth ≤ 12 |
| T1′ | T1 without R1c | Whether R1c saves bytes; keep the smaller |
| T2 … | T1 with each drop of 4.5 in turn, only as far as needed | The first state that fits |

The draft diff is applied with `git apply` (no fuzz) at each trial. A
failed apply is a stop.

### 4.5 What to drop if it does not fit

In this order, one at a time, until growth ≤ 12:

1. **The SSR byte** (P4). About 12–16 bytes. F still splits RESET.
2. **Short SD legends**: `SD1`, `SD2`, `SD3` in place of the three long
   ones. About 48 bytes. The README's decode table gives the words.
3. **The third SD row** (`SD FIX AHEAD DEFER`). About 25–35 bytes.
4. **The clear at read start.** About 4–8 bytes. Without it, STEP could
   hold an earlier failed read's code when a later REQUEST was accepted
   [inference]. The README then says so.
5. **Stop and ask the owner.** Options to put to them, each with its
   cost: one SD row of five adjacent totals; a smaller guarded stack
   (needs a stack proof first); or dropping `requests` and `exec_calls`
   with a different replay.

Never drop: the S, R, I and F digits; the `FN CMD` and `LBA COUNT DEST`
rows; SD rows 1 and 2.

### 4.6 Stack

- The stop page used 104 of the stack's 352 bytes in the map build
  [records: `cdda-speed-devils-ram-map-delivery.md`].
  `native_stream_report` adds one frame on that path. `stop_step()` adds
  one leaf call in the interrupt path [inference].
- `tools/check_retail_stack.py` (roots dispatch, async IRQ + 44, menu
  return; margin 64) runs on the new resident. Whether it covers the SDK
  SCI route's root in the standalone is **not established**; the builder
  records what it covers.

## 5. Switch, recipe and other readers (point 4)

### 5.1 The header

`include/kui/native_stop_step.h`:

```c
#include "kui/toy_test_build.h"
#ifndef KUI_NATIVE_STOP_STEP
#define KUI_NATIVE_STOP_STEP 0
#endif
#if KUI_NATIVE_STOP_STEP != 0 && KUI_NATIVE_STOP_STEP != 1
#error "KUI_NATIVE_STOP_STEP must be 0 or 1"
#endif
#if KUI_NATIVE_STOP_STEP && !defined(KUI_RETAIL_ASYNC_TEST) && \
    (!defined(KUI_RETAIL_ASYNC) || !defined(KUI_RETAIL_GD_ASYNC) || defined(KUI_RETAIL_CE) || \
     !KUI_NATIVE_STANDALONE_READER || !KUI_NATIVE_STANDALONE_STRUCTURAL || \
     !KUI_NATIVE_STANDALONE_MAP128 || !KUI_NATIVE_STREAM_REPORT || \
     KUI_VMU_NATIVE_BACKGROUND || KUI_NATIVE_STANDALONE_FOREGROUND || \
     KUI_NATIVE_RAM_MAP || KUI_NATIVE_OCRAM_BOOTSTRAP || KUI_TOY_TEST_BUILD || \
     KUI_NATIVE_GD_DMA_STREAM || KUI_NATIVE_GD_LEGACY_STREAM || KUI_NATIVE_GD_VRAM_DMA || \
     KUI_RETAIL_GD_REJECTION_DETAILS || KUI_NATIVE_GD_SOUND_READ)
#error "The stop step page is for the standalone native reader only"
#endif
#define KUI_STOP_STEP_OPEN    0x10u
#define KUI_STOP_STEP_LOCATE  0x20u
#define KUI_STOP_STEP_FAILURE 0x30u
#define KUI_STOP_STEP_FEED    0x40u
```

- Only `retail_async.c` and `retail_resident.c` include it. Both build
  only into the resident [inference; H3's make logs confirm]. The macros
  it tests are `-D` flags or defaults from headers those files already
  include.
- `KUI_RETAIL_ASYNC_TEST` passes the guard so the host harness can
  build it (H6).
- `retail_gd.c` and `retail_display.c` use the switch only in `#if`
  conditions. An undefined macro is 0 there; the build has no `-Wundef`
  [code].

### 5.2 The recipe

After fix A's `STANDALONE_DISC_HEADER` block in
`Makefile.native-standalone-general`:

```make
# Deep Fighter diag A: the stop page names the step that ended a failed
# image read and shows the card stream's totals. Off unless asked for.
STANDALONE_STOP_STEP ?= 0
ifeq ($(STANDALONE_STOP_STEP),1)
FLAGS += -DKUI_NATIVE_STOP_STEP=1 -DKUI_NATIVE_STREAM_REPORT=1
else ifneq ($(STANDALONE_STOP_STEP),0)
$(error STANDALONE_STOP_STEP must be 0 or 1)
endif
```

- A variable on the general recipe, not a new recipe file. A recipe that
  includes the general one is not first in `MAKEFILE_LIST`, so it gets
  `KUI_NATIVE_STANDALONE_MAP128 = 0` and 64 slots [code: line 19]. That
  is the stream-report recipe's trap. The header's `MAP128` guard stops
  such a build.
- The variable is 0 in every other recipe. No other recipe sets it.

### 5.3 Every other reader

- With the switch off, the replay gives fix A's bytes exactly (H4).
- The 15 CD music readers, the installed non-CD readers, the physical
  root and the 24 Windows CE recipes rebuild to their delivered bytes
  (H1, H2).
- Every touched file preprocesses to the same tokens for every recipe,
  line markers aside (H3).
- **The reader-inputs fingerprint** moves. Today it is
  `09bb25b3ed7999719873db684e134e9a4d217c6e1d5253bed968e178db9007f9`
  [code: `config/distribution.json`]. Commit 1 changes reader inputs:
  the new header, `retail_async.c`, `retail_gd.c`, `retail_display.c`,
  `retail_resident.c` and the general recipe. The hash moves because
  their text changes. No reader's bytes change (H1 to H3). Commit 1b
  pins the new value only after H1 to H3 pass.

## 6. How it is built

A new tool, `tools/build_standalone_stop_step.py` (commit 2), on the
pattern of `tools/build_standalone_disc_header.py`. It may import that
tool's replay steps.

1. A temporary detached worktree at `bcbd183b`, `.deps` linked.
2. `build_vga_sd.source_update(tree, 5032d31d…, False)`. Build with
   `BUILD_ID=e5af01888606`; the envelope with build `5032d31d211d` must
   equal `0b657f02…`. Else stop.
3. `git apply` fix A's diff (`b3321ec9`), no fuzz. Build with
   `STANDALONE_DISC_HEADER=1`, `BUILD_ID=2397bf1951ca`; the module must
   equal `194f92e6…`. Else stop.
4. `git apply` commit 1's diff, no fuzz, limited to the reader inputs in
   5.3. Build again with `STANDALONE_STOP_STEP=0`: the module must again
   equal `194f92e6…`. Else stop.
5. Build with `STANDALONE_DISC_HEADER=1 STANDALONE_STOP_STEP=1` and
   `BUILD_ID=<label>`. Envelope with the same label.
6. Write the module, both stage and resident binaries, the resident map,
   and a JSON record: base and new SHA-256, payload CRC, room (image end,
   `.bss` start and end, growth), and the moved symbols.

- **The label** is commit 2's 12-character hash, as fix A's was. The page
  and `launch-timing.txt` then name it.
- **VGA.** The tree carries Main's VGA stage from `5032d31d`. Main's VGA
  catalog has not changed since then [records: the fix A spec, section
  6]. So the reader keeps the installed VGA behaviour. H10 checks it.

## 7. Commits and host checks (point 5)

**Step 0** (host, before commit 1). Stop and ask if any differs.
- S0.1 Verify remote Main's head; merge it if it moved. Run
  `python3 tools/check_gui_lines.py --installed-has 5032d31d211d56389ed2c845f7a8663cf79aae63`.
- S0.2 `tools/build_standalone_disc_header.py --revision 2397bf1951cae3c11b1d1d84d0af5ec7a9c13aa1`
  gives `194f92e6…` exactly.
- S0.3 Fix A's room on that resident is 12 bytes (`room.py` from
  `docs/evidence/cdda-deep-fighter-fix-a-spec-2026-12-19/`).
- S0.4 The trials of 4.4. Their result fixes which pieces commit 1
  carries.

**Commits.** One behaviour change, in one source commit:
1. **Diag A:** the header (5.1), the recording (3), the counters (3.3),
   the renderer conditions (4.3), the STEP row, the recipe variable, and
   the host tests below. Default off. All of it serves one behaviour, the
   diag stop page, and none of it builds without the switch.
2. 1b. **The reader-inputs pin** (`config/distribution.json`), after H1
   to H3 pass. No source change.
3. **The replay tool** (section 6). Its commit is the label.

Then the evidence and the delivery record go in docs-only commits.
`docs/gui-lines.json` does not change: no K-UI is delivered.

**Host tests in commit 1:**
- **The harness.** A variant of `tests/test_retail_async.c` (Makefile,
  `-DKUI_RETAIL_ASYNC_TEST=1 -DKUI_SCI_STREAM_TEST=1`) with
  `-DKUI_NATIVE_STOP_STEP=1`. It already drives the ninth failure (a
  corrupt card, `retries == 9`), a bus open failure (`hw.busy_bus`) and a
  latched fault (`m.healthy = false`) [code]. New cases:
  - bus open fails: STEP = `0x10`;
  - a manifest with no extent for the first block: `0x29`;
  - nine CRC failures: `0x35`; nine token time-outs: `0x34`;
  - RESET with the fault latched: `0x1037`; RESET without it: `0x0037`;
  - a block with a bad mode byte: `0x4C`;
  - the same failure from the interrupt entry: I = 1;
  - a new read start clears STEP;
  - one failure writes STEP once;
  - a refused REQUEST after a failure leaves STEP unchanged.
  Whether the harness compiles with the standalone's `-D` flags is
  **not established**. If it does not, the builder keeps the harness's
  own flags with the switch (the guard admits it), and says so.
- **The linked page.** `tools/check_native_stream_report.py` already runs
  the linked report helper on the SH model with a display-only sink
  [code]. Extend it (or add a sibling) to run `native_reader_report` on
  the new `resident-sci.elf`, with set region values, and compare the
  exact rows of 2.1. Its layout proof reads
  `Makefile.native-standalone-stream-report` (64 slots); point it at the
  general recipe with the switch, as a tool option.
- **The guards.** Preprocessing `retail_async.c` with the switch and each
  excluded macro of 5.1 stops with the `#error`.
- `tests/test_native_stream_report_scope.py` passes.
- Known failures at the base must fail the same way. No other test may
  fail.

**Checks for the build.** These and no more.

| # | Check | Command or method | Pass |
|---|---|---|---|
| H1 | CD music readers unchanged | As fix A's H1 (`build_readers.sh` with `VPRIME=639839a7adba`, plus S by `cdda-looney-tunes-l1-build/build_s.sh`), at commits 1 and 2, from empty build folders | All 15 equal `reader-builds-c3.txt` |
| H2 | Installed non-CD readers, physical root, 24 Windows CE recipes unchanged | As fix A's H2 (`scripts/readers.sh`), base against commit 1 | BEFORE and AFTER equal for each |
| H3 | Touched files preprocess as before | As fix A's `scripts/h3_pp_compare.py`, for the five C files, with each recipe's own flags from H1's and H2's make logs; base against commit 1, line markers aside. Sensitivity: the standalone's flags plus the switch must differ | All equal; the sensitivity line differs |
| H4 | The new file | The tool (commit 2). Off: `194f92e6…`. On: only `resident-sci.bin`, `stage.bin` and the envelope differ; stage objects equal; moved symbols listed | As stated |
| H5 | The linked page | The linked page test on H4's resident; plus a frame comparison of the shared rows (`BUILD`, label, `FN CMD`, `LBA COUNT DEST`) against fix A's resident for the same values, on the SH model | Rows exact; shared rows' pixels equal |
| H6 | The harness | The harness cases above | All pass; existing cases pass |
| H7 | Callers and readers | From the `-fcallgraph-info=su` files and the linked disassembly: `stop_step()` is called only from the four sites; `retail_display_line` only from restore, `retail_display_values` and the page; every drawn string is letters, digits and spaces; `diag.rejected` is read only by the STEP row; `calls`, `read_steps`, `sectors_read` and `rejected` have no writer left; no other `KUI_GD_ERROR_IO` store is linked; and a search of the GUI source for readers of those four counters | As stated; findings listed |
| H8 | Two named mutations | In scratch: (a) the STEP row points at `diag.last_error`; (b) `failure()` records `0x30` without `result`. Run H5 for (a), H6 for (b) | Each fails |
| H9 | Room | The record of H4 | Growth ≤ 12 bytes; `.bss` size `0xE80`; `.bss` end ≤ `8C007EA0`; stack bottom `8C007EA0` |
| H10 | VGA | `make test-game-vga`; `tools/check_native_test_vga.py` on the new module | Handoff, linked catalog and packaged stage pass |
| H11 | K-UI admits it | `docs/evidence/cdda-b1-map-round/admission.py --gui 8132389774cc` on the actual packaged module, with fix A's file as control | Both admitted on the standalone route with the same answers (`standalone=1 layout=1 map_slots=128 emulation_on=1`, the rest 0) |
| H12 | Reader inputs | `PYTHONPATH=tools python3 tools/stage_distribution.py --print-reader-inputs` at each commit; `tests/test_stage_distribution.py`, `tests/test_nightly.py` | Pinned at 1b; tests pass |
| H13 | Stack | `tools/check_retail_stack.py` on the new resident | Margin ≥ 64 on its roots; what it covers recorded |

H11 is the production admission path on the actual packaged bytes, as
AGENTS.md asks before a release.

## 8. Independent read and packaging

- **One independent read** (high effort) of commits 1 and 2 and H1 to
  H13. It checks:
  - each site against 3.1, and that S1/S2 are told apart correctly;
  - that `++diag.rejected` is gone wherever STEP is live;
  - that no read, retry or timing path changed beyond 3.4;
  - the renderer conditions, and that no drawn string needs
    punctuation;
  - the guards, and that the switch cannot reach another reader;
  - the replay's fidelity to fix A.
- **Packaging** (medium effort). A manual-copy ZIP, by AGENTS.md's
  delivery rule: `KUI-Deep-Fighter-Diag-A-<DDMONYYYY>-<HHMM>-CST-<label>.zip`
  (America/Chicago time):
  - `KUI/apps/games/retail-native-standalone.kui`: the diag build;
  - `RESTORE/KUI/apps/games/retail-native-standalone.kui`: fix A
    `2397bf1951ca` (`194f92e6…`), the file the owner's 19 December runs
    used [records: launch records 60, 62, 64, 65], to put back after the
    run;
  - `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`.
  - No K-UI, no KUP, no bank, no other module, no user or game data.
- **Retained:** K-UI `8132389774cc` (`boot.kui` = `runtime.kui`), every
  other reader and helper, banks, settings, cards, saves, games.
- **Module-only delivery.** Before packaging, run
  `python3 tools/check_gui_lines.py --installed-has 5032d31d211d56389ed2c845f7a8663cf79aae63`.
  The README tells the owner to confirm the Diagnostics page's first line
  first. It must show `8132389774cc`.
- The README holds the decode tables of 2.4.

## 9. Console round (point 6)

Settings: Background loading New (X), CD music Off, Virtual VMU Off, RAM
patches Off. Cold boot before each launch. One launch per game. No video.

| Run | Disc | Look for | Bring back |
|---|---|---|---|
| Test | Deep Fighter disc 1, Europe, 226 (T17704D 05, V1.002, executable CRC-32 `A0CB8AAD`) | The GD STOP page. Expected at the same read: LBA `5750D`, COUNT 8 [inference] | A photo of the whole stop page, every row readable; `launch-timing.txt` (`source_module_build` = the new label, `metric.module_crc32` = the new payload CRC) |
| Control | Speed Devils (US), 1220 (T17702N, V1.004, executable CRC-32 `5CC79176`) | It boots and races | `launch-timing.txt`; a photo of any page; how far it got |

**Why this control.** The change is not stop-page-only. Every read start
runs the new clear, and every GD call runs without three counters (3.3).
The resident layout may move (4.4). Speed Devils played on the installed
standalone with CD music Off [records: 7 December]. It was fix A's
control, and its fix A result was not reported [records: the fix A
delivery]. So one pass shows the changed read path and layout still
serve a game. It uses the reader hard (a 3.5 MB program, streamed
races) [records].

**Why no second control.** No other title has a standalone console run
to compare. Host checks show every other reader's bytes unchanged (H1 to
H3).

**Disc 1, Europe only.** Three pressings stop at the same read [records:
the diagnosis]. One answers the question. France stops on a refusal,
which needs no new page.

**Yield** [inference]:
- A readable STEP and SD rows: high, if the stop repeats.
- The stop repeats at the same read: likely, as on three pressings.
- No stop: possible if the cause is timing-sensitive. Then the page
  answers nothing; see 10.

## 10. What each answer means (point 7)

| STEP (last four digits) | Then the next step is |
|---|---|
| `0010` | Why the bus did not open at the game's first read. A host study of `open_bus()` and the card lease. Not expected [records: the diagnosis] |
| `0029` or `x049` | The launch map and extent coverage for the track 20 file. A map study, then a fix spec |
| `1037` / `1137` (F = 1) | A bus fault (SCI error or time-out). With SSR error bits, an SCI error; without, a time-out. A study of SCI and port contention around the game's channel 2 DMA and interrupt routine, then a fix spec |
| `0037` / `0137` (F = 0) | A stream register check failed. A trace build naming which check, or a study of what the game writes to the SCI, DMA or port registers |
| `x033`–`x036` | The ninth failure, with its last result. A targeted fix spec for that result (for example a TOKEN or COMMAND retry policy, or PIO while channel 2 is busy) |
| `x04C` | A sector header in the image. The owner checks their own image's track 20 file locally at that offset with a script; no game data leaves their machine |
| `00000000` | A refusal, not an image read. Read the FN and LBA rows; direction B may apply |
| No stop | Timing-sensitive [inference]. Ask the owner before any further run |
| Another page | A new diagnosis from that page |
| Speed Devils fails | The change or the layout is suspect. Put `RESTORE/` back and stop |

The SD rows add to each answer:
- PIO above 0: the stream fell back to PIO for some blocks.
- OVR, CRC or TOK above 0: errors before the stop, even if repaired.
- FOR above 0: another DMA channel took the transfer (channel 2
  contention) [inference].
- I = 1 against I = 0 settles case (a) or (b) for this run.

## 11. Effort

| Step | Effort | Ultracode |
|---|---|---|
| Build: step 0, trials, commits 1, 1b and 2, H1 to H13 | high (it extends the accepted stream-report rows and the existing compact renderer) | off |
| Independent read | high | off |
| Packaging and the delivery record | medium | off |
| Recording the console result | medium | off |
| Commits and evidence copies | low | off |

No step needs the strongest model. Not established: whether these
efforts suffice; a missed detail costs a fix round.

## 12. Corrections to the diagnosis

- **`KUI_RETAIL_SCI_DIAGNOSTIC` cannot be reused here.** Its header
  refuses it outside an observer or host test build [code:
  `sci_sd_bus.h` 21–23]. Its record (16 words) is also far larger than
  the room. This build records RESET's sub-reason with the F bit and SSR
  instead.
- **Rows.** Each value row is two lines (legend and values). The page
  ends at y = 386, not about 350 as first estimated [code].

## 13. Not established, and not measured

- **The fit.** Whether all pieces fit in 12 bytes plus R1 and R2. Trial
  T1 answers it.
- **R1c's effect** on size.
- **Whether the async harness compiles** with the standalone's flags.
- **Stack coverage** of `check_retail_stack.py` for the standalone's SDK
  SCI root.
- **Which register check** returned RESET when F = 0.
- **Whether SSR still holds** an error bit at the moment of recording.
- **Timing.** Not measured; argued in 3.4 only.
- **The root cause** of the failed read. This build names the step only.
- **The other pressings** (Germany, USA), France's refusal, and Star
  Gladiator 2.
- **The game's DMA and interrupt timing** during the read.
- **The RESTORE choice.** Fix A is what the owner's last runs used. The
  owner may prefer `5032d31d211d`, which the two earlier ZIPs carry in
  their `RESTORE/`.

## 14. Files

- [The GD STOP diagnosis](cdda-deep-fighter-gd-stop-diagnosis.md), its
  direction A and its console run draft.
- [The fix A spec](cdda-deep-fighter-fix-a-spec.md), its replay and
  checks.
- [The fix A delivery](cdda-deep-fighter-fix-a-delivery.md) and its build
  evidence, `docs/evidence/cdda-deep-fighter-fix-a-build/`.
- [The stream report rows](native-stream-control-README.md).
