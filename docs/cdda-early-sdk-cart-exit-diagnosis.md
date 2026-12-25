<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Early SDK CART round: the "caught exit" page, diagnosis

13 December 2026 (CST, America/Chicago). Host reading only. No source
change, no build for delivery, no console run. Evidence:
[evidence/cdda-early-sdk-cart-exit-2026-12-13](evidence/cdda-early-sdk-cart-exit-2026-12-13/README.md).

Status: **finished as far as the host can go.** The host settles who
stopped the games. It does not settle which of two remaining checks did.
One console run is named below.

Tags: [program] read from a game's own program or disc record;
[code] read from K-UI's source or the delivered reader's linked bytes;
[record] an earlier K-UI document; [console] the owner's run;
[count] a number computed here; [inference] reasoning, not a reading.

## The finding in short

1. The page is **not a game exit**. The reader's own GD service stopped
   both games, from `kui_retail_resident_dispatch` at `8C006EA6`. The
   page looks like a caught exit only because that stop borrows the
   worker's exit page. [code] [console]
2. The page's register row and dump do not show the failing call. They
   show older contents of the same stack slots. [code] [console]
3. Three checks lead to that stop. One is ruled out for this game. Two
   remain: **a failed image read**, or **a disc request the service
   refused for its parameters**. The page cannot tell them apart.
   [code] [program]
4. Nothing ties the stop to nesting mode. Nothing clears nesting either.
   [code] [inference]
5. The two games are one game in two regions. The round has one failing
   title, not two. [program] [inference]
6. The cheapest run that helps needs no build: CART with CD music Off.
   The run that settles it needs one small build: the same reader with a
   stop page that prints what the GD service already records. See
   "Console runs that separate the candidates".

## Progress so far

1. [code] Code `0x100` is only the default the worker's report uses when
   no error code was set (`kui_vmu_native_passive_report`,
   `src/loader/vmu_native_passive.c:1945`).
2. [code] [console] SP `8C007F7C` fits one caller only: the GD dispatch's
   `report_fault()`. A real hooked exit arrives with SP `AC007FB8`.
3. [code] AT/VALUE/EXPECT/RESULT are the worker's last Maple sample, not a
   fault.
4. [code] [console] The register row is read from RAM behind the cache. It
   is stale. Super Speed Racing's dump equals the low resident's own bytes
   at `8C005A54` (128 of 128). CART's dump is the boot record's track
   table.
5. [program] The game cannot send an unsupported command or function: the
   stream and seek routines have no caller, function 7 needs a status the
   reader never gives, function 5 needs the real drive's interrupt.
6. [code] [console] The reader's guard against a buffer inside its own
   memory did not fire. The interrupt entry cannot reuse the hook stack
   during a GD call.
7. [count] The low resident Wetrix+ played on and the one CART stopped on
   differ in 12 bytes: the build label.
8. [program] No file leaves its track in either disc record.
9. Open: failed image read, or refused request parameters. Host reading
   cannot go further. Stopped here.

## The page, word by word

Both pages are in
`docs/evidence/cdda-early-sdk-cart-round/console-2026-12-13/pages.txt`.
The code that fills them is `src/loader/vmu_native_passive.c`, lines
1599-1650 and 1765.

| Word | CART | Super Speed Racing | What the code puts there |
| --- | --- | --- | --- |
| CODE | `00000100` | `00000100` | The default when the worker's state holds no error (line 1945). It names nothing. [code] |
| AT | `A05F6C18` | same | The last address the worker's Maple boundary check sampled (`boundary_read`, line 2148): Maple's start register. [code] |
| VALUE | `00000000` | same | What it read there: Maple idle. [code] |
| EXPECT | `FFFFFFFF` | same | A constant that routine stores. Not an expectation. [code] |
| RESULT | `00000000` | same | The runtime check's result: valid. [code] |
| HEAP RESTARTS | 0 | 0 | `kui_native_heap_restart_block.count` (line 1765). [code] |
| SP | `8C007F7C` | `8C007F7C` | r15 when the worker's terminal was entered (`kui_toy_exit_witness[1]`). A register, so it is live and exact. [code] |
| GAME PR | `8C005644` | `8C006D8A` | The word at SP+8, read from RAM at `AC007F84`. Stale, see below. |
| R14 | `8C00F33C` | `8C0052B0` | SP+12 (`AC007F88`). Stale. |
| R13 | `00000011` | `00000001` | SP+16 (`AC007F8C`). Stale. |
| R12 | `8C007E14` | `8C005644` | SP+20 (`AC007F90`). Stale. |
| R11 | `8C005658` | `00000100` | SP+24 (`AC007F94`). Stale. |
| R10 | `00000000` | `8C007E14` | SP+28 (`AC007F98`). Stale. |
| R9 | `00000000` | `00000000` | SP+32 (`AC007F9C`). Stale. |
| R8 | `00000000` | `8C0048C4` | SP+36 (`AC007FA0`), the next cache line. Stale. |
| FROM | `8C008224` | `8C005A54` | The R12 column plus `0x410`. A rule written for another game's exit. Here it points nowhere useful. [code] |
| Dump | 100 bytes FF, then three words | 128 bytes of code and literals | 128 bytes at FROM. See below. |
| Page 2 FROM | `FFFFFFDF` | `112C326C` | The word at FROM+`1C`, minus 32. Both values check against the dump (`dump_rows.txt`). [code] [count] |
| LINE NOT IN RAM | `FFFFFFFF` | `112C328C` | That address plus 32, when it is not in RAM. [code] |

The labels are those of a caught exit. The stop that happened is a
different one. Only SP and the fault words are live.

### The dump rows

- **Super Speed Racing.** FROM is `8C005A54`, inside the low resident.
  The page's 128 bytes equal the delivered low resident's bytes there,
  128 of 128. That span is the tail and literal pool of
  `kui_vmu_native_background_manifest_bind` and the first two
  instructions of `kui_vmu_observe_low_failure` (`8C005AD0`). So the
  installed low resident is this build's, and intact there.
  [code] [console] [count]
- **CART.** FROM is `8C008224`, inside the boot record (IP.BIN) that the
  console loads at `8C008000`. The page shows 25 unused entries, then
  first track 3, last track 24, lead-out FAD 549300. That is the tail of
  the boot record's track table. It agrees with the disc record: 24
  tracks, the last ending at LBA 549150. [console] [program] [count]

Neither dump says anything about the stop. FROM only followed a stale
word.

## Who stopped the games

`kui_vmu_observe_low_failure` (`8C005AD0`) pushes eight registers and 8
more bytes, then enters the worker's terminal. So the terminal's SP is the
caller's SP minus 40. Three callers exist in the delivered low resident.
[code]

| Way in | SP at the terminal | Fits the page? |
| --- | --- | --- |
| The hooked game exit: `kui_vmu_observe_return_hook` (`8C00750C`) sets r15 to `AC007FE0` and jumps in | `AC007FB8` | No. This is what a real caught exit shows (the Kanon record has it). |
| The destination guard: `native_background_map` (`8C005CBE`) calls it when a buffer lies in the reader's own memory | `8C007F6C` or lower (its callers reach it at `8C007F9C` or lower) | No. |
| The GD dispatch's `report_fault()`: `jsr` at `8C006EA6` in `kui_retail_resident_dispatch` (`8C006D10`) | `8C007FD0` - 32 - 12 - 40 = **`8C007F7C`** | Yes, exactly. |

So the reader's GD service stopped both games. [code] [console]
`docs/freestyle-low-keep-result.md` decoded the same page shape the same
way on 9 December (SP `8C007F7C`, the same fault words) and left "which
disc call, and why" open. [record]

## What the register row really shows

The hook stack is written through the cached address (`8C007Fxx`). The
page reads it through the uncached one (`AC007Fxx`). It sees what RAM
held when the cache last wrote that 32-byte line back, not the newest
frame. [code] Proof that the row is stale: a live row would show the
return address `8C006EAA` under GAME PR. Neither page does. [console]

Decoded as older frames, both rows fit K-UI's own code word for word.

- **CART** [console] [code]: an auxiliary (read-ahead) visit made from
  inside a GD call. `8C005644` is the return address inside `deliver`
  (`8C005638`). The saved registers are the dispatch's: `8C00F33C` is the
  call's parameter block (on the game's boot stack, under `8C00F400`),
  `00000011` is command 17 (DMA read), `8C007E14` and `8C005658` are the
  dispatch's own pointers, and function 0 is REQUEST. The zero next to
  them fits the `deliver(0)` that follows an accepted read
  (`kui_retail_async_after`). [inference] So the last time RAM got this
  stack line, the reader was serving a DMA read request, and the visit did
  enough memory work to push the line out of the cache.
- **Super Speed Racing** [console] [code]: two older frames in one line.
  The lower three words are the foot of a `kui_retail_gd_dispatch` frame
  (`8C006D8A` is its return address in the dispatch). The upper words are
  an auxiliary visit from the **interrupt** path: `8C005644` again, then
  `kui_retail_async_irq`'s registers (`8C007E14`, 0, `8C0048C4`).

What this gives:

- [console] [code] In Super Speed Racing the reader's SCI interrupt entry
  ran at least once, reached an auxiliary visit, and returned. At least
  one more GD call followed: the one that stopped. So interrupt delivery
  through the game's nesting handler worked at least once. [inference]
- [inference] In CART the stop came at, or soon after, a DMA read request.
  The row cannot say whether it was that very call.
- The failing call's own frame is not on the page. Nothing on the page
  names the function, the command or the reason.

## What can stop the GD service

The dispatch stops on three checks, in this order, after every GD call
(`src/loader/retail_resident.c`, lines 1797, 1802 and 1809). All three
share the one `jsr` at `8C006EA6`. In the ordinary readers each has its
own words on the stop page (the Standard reader's dispatch makes the same
three checks at lines 1958-1964). In this reader `report_fault()` only
calls the low failure (line 899), so all three look the same. [code]

| | Check | Ordinary readers' words |
| --- | --- | --- |
| A | The service's error is "I/O" and no recovery is running | IMAGE READ FAILED |
| B | Function 0 (REQUEST) returned 0 and no command is owned | GD REQUEST REJECTED |
| C | A negative result from function 5, 6, 7 or above 10 | GD FUNCTION UNSUPPORTED |

### C is ruled out for this game

[program] Each program has thirteen GD wrappers: functions 0 to 10 and
two set-up variants (`gd_wrappers.txt`). They are the only users of the
GD vector cell, and no program uses the second GD vector `8C0000C0`
(`bios_vectors.txt`). The reader answers the two set-up variants with 0
and no check (`retail_resident.c:1727`). [code] The disc library reaches
the wrappers through a 20-slot driver table (`cart_driver_table.txt`).

- Function 6 is used only by the stream transfer routine (CART
  `8C0910EC`). Nothing in the program refers to that routine. [program]
- Function 7 is called only when the status call returns "stream active"
  (the driver maps status 3 to its own 7, at `8C0BCB38`; the server calls
  slot 9 at `8C08FB24`). This reader refuses stream commands, so it never
  returns that status. [program] [code]
- Function 5 is called only from the handler the library registers for
  event `0xA40`, and only then with a callback. That event is the real
  drive's DMA-end interrupt. The reader does not use the real drive's
  DMA. [program] [inference: the event number is read as the GD-ROM
  DMA-end bit; the table of event numbers was not checked]

### B is narrowed to parameters

[program] Every GD request in CART goes through twelve builders. The
REQUEST wrapper (`8C072BC0`) has two literal references and twelve loads,
all in the driver layer (`cart_refs.txt`). Super Speed Racing is the same
at its own addresses (`ssr_refs.txt`).

- Commands the builders can send: 16, 17, 19, 20, 21, 22, 23, 24, 27, 28,
  34, 36, 40.
- The reader refuses 28 (the old stream read) outright. But the routine
  that sends it (CART `8C09100E`) has no caller. Same for the seek
  routine (`8C0911B2`, command 27). [program]
- So every command the game can send is one the reader accepts. A refusal
  can only come from a parameter check in `request()`
  (`src/core/retail_gd.c`, 265-470): [code]
  - a read whose buffer the mapper will not take, or whose sectors are
    not in the image;
  - a status request (36) with a pointer that is not a 4-aligned RAM
    address (one of its four comes from the game's caller);
  - a parameter block or result buffer below `8C008000`.
- Checked and fine: the read builder always sends 0 as the fourth word;
  the library refuses unaligned DMA buffers itself and clamps reads to
  the file; the two subcode calls use formats 1 and 0 with lengths 14 and
  100; no file leaves its track in the disc record (`layout.txt`).
  [program]

### A stays fully open

The service's error becomes "I/O" in these places
(`src/loader/retail_async.c`): [code]

- A1. A sector's raw header fails the check. All three data tracks of
  this image are raw 2352-byte tracks, so every sector's sync bytes and
  mode byte are checked as it is fed (`header_byte`,
  `src/core/retail_cursor.c:34`; line 941 turns a failure into "I/O").
  One sector that is not a plain Mode 1 sector stops the game, the same
  way every time.
- A2. Nine failed fetches in a row of one card block, or a stream reset
  (`failure()`, line 445; `RETRIES` is 8).
- A3. The bus will not open or the cursor will not start, right after an
  accepted read (`start()`, line 1185).

The host has no disc image, so A1 cannot be tested here. A2 and A3 are
timing and hardware. [inference]

## The hypotheses, one by one

| Hypothesis | Verdict | Why |
| --- | --- | --- |
| A game exit taken because of nesting mode (the lead) | **Refuted as stated** | The stop is the reader's GD service, not a hooked exit: SP `8C007F7C`, not `AC007FB8`. [code] [console] |
| Nesting mode breaks the reader's interrupt work | **Not shown, not excluded** | The game's nesting handler calls a handler by `jsr` with BL clear, all interrupts masked, and the event code in r4 [program]. That is the contract the reader's entry is written for (`src/loader/retail_resident.S:771`) [code]. The entry ran at least once in Super Speed Racing [console]. But more time per interrupt could still give failed fetches (A2). No nesting-mode program has yet played on this route [record]. |
| The fix's own effect | **Refuted for the low resident** | The low resident in `8f3c7caca525` and in `2e92c839c1aa` (which Wetrix+ played on) differ in 12 bytes at `8C007C96`: the build label [count]. The GD service, the dispatch and the stream code are the same bytes. The stage's admission did change (+252 bytes) and Wetrix+ was not rerun on the new build, so "the new stage breaks plain mode" is untested [record]. |
| The game's own fatal-error path | **Refuted** | Same reason as the first row. The game did not exit. |
| Low memory or hook stack overlap | **Refuted where it can be seen** | The low resident's code ran the stop and its bytes at `8C005A54` are intact [console]. The interrupt entry leaves the hook stack alone while a GD call is active, and both entries mask interrupts [code]. A buffer inside the reader's memory would have stopped through the guard, with a lower SP [code]. |
| The lease starves the pool | **No support** | A starved pool hangs with no reader page (`docs/lease-starves-pool.md`) [record]. Here a reader page came. |

*Corrected 13 December 2026:* the last row is wrong. The lease starving
the pool at start-up is the cause: the game's arena request returns 0,
and SOUND.BIN's read into `00048B40` stops on the reader's GD page
([study](cdda-early-sdk-cart-sound-buffer-study.md)). With a 0x37000
lease, CART and Super Speed Racing both played with music on the console
([result](cdda-early-sdk-cart-lease-delivery.md#console-result-13-december-2026)).

## Why Wetrix+ does not stop

As far as the host can say: [program] [count] [inference]

- Not because of the reader build. Its low resident is the same code.
- Not because of the disc library. Wetrix+ has the same wrappers, the
  same driver table shape and the same read builder.
- What differs is the game and its disc. CART is 131 files (79 BIN, 31
  MPB, 19 SFD movies, 1 PVR) on 24 tracks. Wetrix+ is 607 files (no
  movies) on 13 tracks. CART nests interrupts. Wetrix+ does not.
- So either CART reads a sector, or sends parameters, that Wetrix+ never
  does (A1 or B), or CART's interrupt timing fails fetches (A2).

Which one is not known. The call that differs was not found.

CART and Super Speed Racing are the same program at a fixed shift: the
three library routines compared are equal byte for byte (222, 172 and 144
bytes, shift `0x280`), and the file lists have the same shape. Two stops,
one game. [program] [inference]

## Reach: Sydney 2000 and the pd 1.07 nesting programs

- Sydney 2000 (all eight) is still refused by K-UI before launch for its
  exits (`docs/cdda-early-sdk-cart-spec.md`). This cause cannot reach
  a game that is not launched. [record]
- For the pd 1.07 nesting programs it depends on the cause. If it is A1
  or B, the cause follows CART's own data and calls, and reaches no other
  game by itself. If it is A2 under the nesting handler, it would reach
  every nesting program on this route. No sweep was run. [inference]

## Fix directions

Sizes are rough. None was measured. None is started.

| If the cause is | Change | Parts | Rough size |
| --- | --- | --- | --- |
| Not yet known (do this first) | The stop page prints what the GD service already records: last function, command, LBA, count, destination, error, result. This reader keeps those words (`src/core/retail_gd.c:1072` and `:1174`; `DIAG_OBSERVE` is on for it; only the refusal reason word is off). Add the reader's failure word and retry count. | The worker's page code only, `src/loader/vmu_native_passive.c`. It reads the region through the pointer at `8C007E14`. No low resident change. | About a hundred bytes of worker code and two labels. Worker room not measured. |
| A1, a sector that is not plain Mode 1 | Decide what the game should get: the sector's data, or a drive read error. Today it is a stop. | `src/core/retail_cursor.c` (`header_byte`) or the report path in `src/loader/retail_async.c`; both are in the low resident. | A few instructions. The low resident has 4 bytes free (image ends `8C007DFC`, data starts `8C007E00`) [count], so room must be traded. |
| A2, failed fetches under nesting | Find why fetches fail there, then fix the stream or the route. | `src/loader/retail_async.c`, the SCI stream, or the stage's route (`src/core/native_sdk_sci_family.inc`). | Unknown until measured. |
| B, a refused parameter | Accept or answer that one request. | `src/core/retail_gd.c` `request()`, in the low resident. | A few instructions; same room problem. |

The first row is the option `docs/freestyle-low-keep-result.md` already
named and never built. It would answer that shelved question too.
[record]

## Console runs that separate the candidates

The host cannot settle A against B. Two runs, cheapest first. Neither is
requested here; the owner decides.

### Run 1: no build

**Run 1 as first written was wrong (13 December, owner's run).** With
CD music Off and Background loading New, K-UI `daa1ec0316e1` does not
fall back to the Standard reader. It loaded `retail-native-dual.kui`
(package `116aa23527c4`), which refused before launch: "Native reader:
SDK not recognized; the stage would stop. Background loading cannot
recognize this game's system library. Set Background loading Off".
[console] (`evidence/cdda-early-sdk-cart-round/console-2026-12-13-run1/diagnostics.txt`).
Only the CD music reader learned the early SDK in round 1, so this
refusal is expected and says nothing about the stop. [code] [record]
The run that tests the common disc service is **Background loading
Off**, CD music Off, Virtual VMU Off.

**Background loading Off was run too (13 December): it cannot run CART
either.** K-UI used the standalone New reader (build `9e2427c951f6`,
"LOW FOREGROUND CONTROL / PHYSICAL VMU / NO SDK CALLBACKS"). Its stage
stopped before the game: "NEW STANDALONE NEEDS SDK SCI FAMILY", detail
`FFFFFFFF` (`src/loader/native_standalone_reader_stage.inc:75`)
[console] [code]. That reader has neither the early SDK rule nor the CART
fix. So no reader but the CD music reader can start CART today, and Run 1
cannot be made without a build
(`evidence/cdda-early-sdk-cart-round/console-2026-12-13-run1b/page.txt`).

- Same card, K-UI `daa1ec0316e1`, cold boot.
- Games options: **CD music Off**. Background loading and Virtual VMU as
  they were (New, Off).
- Game: CART Flag to Flag (U). One launch. Super Speed Racing adds
  nothing; it is the same program.
- K-UI should then pick its ordinary reader for this game. The library
  table lists the game as Standard reader only
  (`docs/library-compat-us.md:245`). [record] Which reader file that is
  on the owner's card was not checked here; its page or launch record
  names it.
- Worth noting in any run: what the screen showed before a stop (nothing,
  the logo, a movie, a menu). The 12-13 December record does not say.

What each outcome means:

| Outcome | Meaning |
| --- | --- |
| A stop page with a reason in words (IMAGE READ FAILED, GD REQUEST REJECTED, or that reader's stop title) and its function and command rows | The cause is in the image or in the common GD service, not in the CD music reader. The rows name the call. A1 or B is then settled without a build. |
| The game plays past the point where it stopped before | The game's disc calls are fine for the common service with plain demand reading. The stop belongs to what this reader adds: interrupt-driven fetching under the nesting handler, read-ahead, or a check only it makes. Go to run 2. |
| A hang or a black screen | The ordinary reader has its own problem with this game. It says nothing about this stop. Go to run 2. |

Limit: the ordinary reader reads the image through its own path. If it
plays, A1 is unlikely but not excluded. [inference]

Optional in the same sitting, one launch: Wetrix+ on `8f3c7caca525`
(Background New, CD music On). It should play. If it stops, the changed
stage admission is at fault, not CART.

### Run 2: one small build, and it settles it

- The CD music reader with the stop page of "Fix directions", first row.
  It needs a short spec and the owner's go-ahead. It is a source change,
  so it was not started here.
- Same settings as the failing round: Background loading New, CD music
  On, Virtual VMU Off, cold boot. CART once.

| The page shows | Meaning |
| --- | --- |
| Error 1 after a read; retry count 0 | A1 or A3. The LBA and count name the sectors. One look at those sectors in the image settles A1. |
| Error 1 after a read; retry count 9 | A2: fetches failed nine times running. Timing under the nesting handler is then the lead. |
| Function 0, result 0, no error | B. The command and its words name the refused request. |
| A negative result on function 5 | C after all. |

## Seen on the way, not measured

[program] All three programs, Wetrix+ included, do this after an accepted
read into a buffer given by a cached address: they invalidate the
buffer's cache lines without writing them back (`ocbi`; CART `8C0BD370`,
Super Speed Racing `8C0BD0F0`, Wetrix+ `8C140280`; `read_builder.txt`).
On a real drive no data has arrived yet at that moment.

[code] This reader, after an accepted read, starts the read and makes one
delivery visit inside the same request call (`kui_retail_async_after`).
It writes through the cached address and does not write the lines back.

[inference] If read-ahead already holds the sectors, bytes could reach
the buffer before the game's invalidate and be dropped. That would give
the game wrong data. It would not give this page. Wetrix+ plays with the
same code, so it may never happen in practice. It was not measured. It is
written down so that it is not rediscovered later.

## What remains unmeasured

- Which check stopped the games: A or B. No host reading can show it.
- What the screen showed before the stop.
- Whether either game runs with CD music Off or on any other reader. No
  record was found (`docs/*.md` searched for MK-51007 and HDR-0013).
- Wetrix+ on `8f3c7caca525`.
- The disc images. The startup bundles hold the boot files and the file
  list only, so no sector header could be checked.
- The table of the SDK's event numbers behind "event `0xA40`".
- The worker's free room for a page change.
- The same reference checks for Wetrix+ (stream and seek routines).
- The pd 1.07 nesting programs. No sweep was run.

## Checks run

| Check | Result |
| --- | --- |
| Local build's module SHA-256 equals the delivered module's (`8af84653…c49d`), before its link map was used | PASS |
| Super Speed Racing's dump rows equal the low resident's bytes at `8C005A54` | PASS, 128 of 128 |
| CART's dump rows read as the boot record's track table tail | PASS: first 3, last 24, lead-out 549300 |
| Page 2's FROM equals the dump's word at +`1C` minus 32, both pages | PASS |
| Low resident of `8f3c7caca525` against `2e92c839c1aa` | 12 of 15,868 bytes differ, `8C007C96`-`8C007CA1`, the build label |
| References to the stream request, stream transfer and seek routines, CART and Super Speed Racing | none |
| References to the REQUEST wrapper, both | two literal words, all loads in the driver layer |
| Files outside their track, three disc records | 0, 0, 0 |
| Read builder's cache routines, three programs | `ocbi` for aligned buffers, `ocbp` for others, in all three |

No console run, no delivery build and no source change were made.
