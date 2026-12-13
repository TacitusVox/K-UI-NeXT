<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CART GD stop page: diagnostic build spec

13 December 2026 (CST, America/Chicago). Written for a build at high
effort with no further design. Study:
[cdda-early-sdk-cart-disc-stop-study.md](cdda-early-sdk-cart-disc-stop-study.md).
Evidence: [evidence/cdda-early-sdk-cart-disc-stop-2026-12-13](evidence/cdda-early-sdk-cart-disc-stop-2026-12-13/README.md).

Not started. Building it needs the owner's go-ahead.

## 1. What it answers, and the one change

- **Question.** Which of the dispatch's three stop checks stopped CART on
  reader `8f3c7caca525`, and with which call, words and reader state.
- **Baseline.** Reader `8f3c7caca525` (source `8f3c7cac`, module SHA-256
  `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d`),
  K-UI `daa1ec0316e1`. Recipe:
  `docs/evidence/cdda-early-sdk-cart-round/build.sh new`.
- **The one behaviour change.** When the low resident's GD dispatch stops
  the game, the worker's fault page prints the GD service's words in
  place of the stale register rows. Nothing else changes: no game path,
  no check, no timing, no low resident byte.
- **Not a fix.** Any fix is a later, separate build (section 8).

## 2. The switch and the recipe

`Makefile.vmu-native-toy-suite`, next to `TOY_EXIT_STACK` (line 114):

    TOY_GD_STOP_PAGE ?= 0

and after the `TOY_EXIT_STACK` block (lines 841-847):

    ifeq ($(TOY_GD_STOP_PAGE),1)
    # Diagnostic of 13 December (docs/cdda-early-sdk-cart-stop-page-spec.md):
    # a GD service stop prints the service's words, not the stale stack row.
    ifneq ($(TOY_EXIT_STACK),1)
    $(error TOY_GD_STOP_PAGE needs TOY_EXIT_STACK=1)
    endif
    NATIVE_FLAGS += -DKUI_TOY_GD_STOP_PAGE=1
    else ifneq ($(TOY_GD_STOP_PAGE),0)
    $(error TOY_GD_STOP_PAGE must be 0 or 1)
    endif

Only `NATIVE_FLAGS` takes it. The low resident and the stage are built
with `FLAGS` and must not see it.

Recipe (the round's, one switch added, a new label `L`):

    REQ=docs/evidence/cdda-stream-ports-round-1/build.sh
    REPO=<clean worktree> bash $REQ build/cart-stop L TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_GD_STOP_PAGE=1
    REPO=<clean worktree> bash $REQ build/cart-off 8f3c7caca525 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1

`L` is the source commit's first 12 hex digits, as in the round. Merge
current Main into the build branch first (AGENTS.md, VGA rule). Then
`build/cart-off` must reproduce `8af84653…c49d` byte for byte. If it
does not, Main changed this reader: stop and report which parts differ
(`module_parts.py`). Do not build the page on a changed baseline.

## 3. The code

Two source files and one test:

- `src/loader/vmu_native_passive.c`, inside its `#if KUI_TOY_EXIT_STACK`
  block (lines 1593-1669): the guards, the rows and one call.
- `src/loader/toy_gd_stop_which.h` (new): the check rule as a pure
  function, so a host test can run it.
- `tests/test_toy_gd_stop_which.c` (new) and its Makefile target
  (section 5).

### 3.1 Guards and the layout the worker must share with the resident

Before `toy_exit_stack_rows`:

    #if KUI_TOY_GD_STOP_PAGE
    #if !KUI_TOY_EXIT_STACK || !KUI_NATIVE_READER_DIAGNOSTIC || \
        !KUI_VMU_NATIVE_PERSISTENT_PROBE || !KUI_TOY_SUITE_MODE
    #error "KUI_TOY_GD_STOP_PAGE needs the exit stack page, the reader diagnostic and the toy suite"
    #endif
    #include "toy_gd_stop_which.h"

`reader_capture_region()` comes from `vmu_native_reader_capture.inc`
(included under `KUI_NATIVE_READER_DIAGNOSTIC`, line 393). It returns
the region through the cached alias, the one the resident writes.

The worker sees the region through its own flags. Assert every offset
the page reads against the resident's linked layout
(`evidence/cdda-early-sdk-cart-disc-stop-2026-12-13/region_offsets.txt`).
A mismatch must fail the build, not print wrong words:

| Field (`kui_retail_async_region_type`) | Offset |
| --- | --- |
| `engine.cursor.lba`, `.done`, `.offset`, `.track`, `.block` | `0x28C`, `0x298`, `0x29C`, `0x2A0`, `0x2A4` |
| `engine.active`, `engine.failed`, `engine.opened`, `engine.retries` | `0x2BC`, `0x2C0`, `0x2C4`, `0x2C8` |
| `engine.native_loan_state` | `0x2F4` |
| `shared.service.command`, `.error`, `.pending`, `.executing` | `0x350`, `0x36C`, `0x370`, `0x374` |
| `shared.service.outputs` (4 words), `.status` | `0x394`, `0x3A8` |
| `shared.service.diag.calls`, `.requests`, `.rejected` | `0x3B0`, `0x3B4`, `0x3C4` |
| `shared.service.diag.last_function`, `.last_command`, `.last_lba`, `.last_count`, `.last_destination`, `.last_result` | `0x3C8`, `0x3CC`, `0x3D0`, `0x3D4`, `0x3D8`, `0x3E0` |
| `shared.stream.state`, `.toy_suite_active` | `0x470`, `0x4AD` |
| `shared.stream.stats.blocks`, `.overruns`, `.crc_errors`, `.token_errors` | `0x4B0`, `0x4C0`, `0x4C4`, `0x4C8` |
| `shared.port.acquired`, `shared.port.fault` | `0x4EB`, `0x4EC` |

Write each as
`_Static_assert(__builtin_offsetof(kui_retail_async_region_type, <field>) == <offset>, "<field>");`.
For `outputs` assert the array's offset.

### 3.2 Which check held

`src/loader/toy_gd_stop_which.h`, with the SPDX line and an include
guard:

    #include <stdint.h>
    /* The dispatch's three stop checks (src/loader/retail_resident.c
     * 1797-1809), in its order. The first that holds is the one that
     * stopped: 0xA, 0xB, 0xC, or 0 when none holds. Error 1 is I/O,
     * function 0 is REQUEST, 10 is DATATYPE. */
    static inline uint32_t kui_toy_gd_stop_which(uint32_t error,uint32_t movie_active,
        uint32_t function,uint32_t command,int32_t result) {
        if(error==1u && !movie_active) return 0xau;
        if(function==0u && !command && !result) return 0xbu;
        if(result<0 && (function>10u || function==5u || function==6u || function==7u)) return 0xcu;
        return 0u;
    }

The worker calls it as
`kui_toy_gd_stop_which(s->error, r->shared.stream.toy_suite_active, s->diag.last_function, s->command, (int32_t)s->diag.last_result)`
with `s = &r->shared.service`.

`diag.last_function` and `diag.last_result` are the dispatch's r7 and
result for the call that stopped: `kui_retail_gd_dispatch` writes them on
entry and at its end, and `kui_retail_async_after()` makes no GD call.

### 3.3 The rows

    /* Words in memory order, five to a line, through the cached alias. */
    static void toy_gd_word_rows(uint32_t address,unsigned count) { ... }

Write it like the word loop at the end of `toy_exit_stack_rows` (eight
hex digits and a space per word, five words a line,
`retail_display_line`). Read through `(address&0x1fffffff)|0x80000000`.

    static bool toy_gd_stop_rows(unsigned page,uint32_t sp) {
        const kui_retail_async_region_type *r=reader_capture_region();
        if(!r || (sp&UINT32_C(0xe0000000))!=UINT32_C(0x80000000) || !toy_exit_saved())
            return false;
        ... page 0 or page 1 rows (tables below) ...
        return true;
    }
    #endif

In `toy_exit_stack_rows`, after its first `return false`:

    #if KUI_TOY_GD_STOP_PAGE
        if(toy_gd_stop_rows(page,sp)) return true;
    #endif

The guard picks only this stop. `toy_exit_saved()` needs code `0x100`
and SP physical `0C007F00`-`0C007FB8`. The cached-alias test then
separates the dispatch's stop (`8C007F7C`) from a hooked game exit
(`AC007FB8`, the return hook's uncached stack). A real caught exit keeps
today's rows unchanged.

**Page 1 of 2** (`page` 0). Six rows, each a legend line and a values
line (`retail_display_values`, five words):

| Legend | Words, in order | Source |
| --- | --- | --- |
| `WHICH FN CMD RESULT ERROR` | which; function; command; result; service error | `kui_toy_gd_stop_which()`; `diag.last_function`; `diag.last_command` (last REQUEST's); `diag.last_result`; `service.error` |
| `LBA COUNT DEST OWNED BUSY` | read LBA; count; destination; owned command; busy | `diag.last_lba` (FAD-150; GETSCD: its format); `diag.last_count`; `diag.last_destination`; `service.command`; `service.pending | service.executing<<8` |
| `OUT0 OUT1 OUT2 OUT3 STATUS` | the accepted request's four words; status | `service.outputs[0..3]` (the raw parameter words of the last accepted request); `service.status` |
| `FAILED TRIES OPEN ACTIVE LOAN` | the reader's failure word; retry count; bus open; engine active; loan state | `engine.failed`; `engine.retries`; `engine.opened`; `engine.active`; `engine.native_loan_state` |
| `CURSOR DONE OFFSET TRACK BLOCK` | the read's first LBA; sectors done; byte in the sector; map slot; card block | `engine.cursor.lba`, `.done`, `.offset`, `.track`, `.block` |
| `STATE PORT CRC TOKEN OVERRUN` | stream state; port word; counters | `shared.stream.state`; `port.acquired | port.fault<<8 | stream.toy_suite_active<<16`; `stream.stats.crc_errors`, `.token_errors`, `.overruns` |

**Page 2 of 2** (`page` 1):

| Lines | Words | Source |
| --- | --- | --- |
| `CALLS REQS REJECTED BLOCKS SP` and its values | GD calls; accepted requests; refusals; card blocks taken; SP | `diag.calls`, `diag.requests`, `diag.rejected`, `stream.stats.blocks`, `kui_toy_exit_witness[1]` |
| `HOOK STACK FROM SP`, then 5 lines | 25 words at SP+0 to SP+96 | the hook stack, cached alias |
| `GAME FRAME THEN GAME STACK`, then 3 lines | 15 words from the game frame F | F = the word at SP+80, if 4-aligned and physical `0C008000`-`0CFFFFC4`; else one line `FRAME NOT IN RAM` and the word |

**The line budget.** A page holds 16 lines below the banners (rows 108
to 438 at a pitch of 22, `src/loader/retail_display.c`; `room.txt`). The
loop already prints `FAULT CODE…` (2 lines), `HEAP RESTARTS` (1) and the
`PAGE n OF 2` line (1). The FRAME row is skipped because
`toy_exit_saved()` is not NULL. That leaves 12: page 1 uses 12, page 2
uses 2 + 6 + 4 = 12. Do not add a line.

### 3.4 Reading the hook stack (page 2)

[code] From the linked low resident (`quotes.txt`), with SP `8C007F7C`:

| Words | Expect | Meaning |
| --- | --- | --- |
| SP+8 | `8C006EAA` | the return into the dispatch after its `jsr` at `8C006EA6`: proves the stop came from the three checks |
| SP+12 | `8C0052B0` | the dispatch's r14 |
| SP+20 | region+`0x320` | the dispatch's r12 = the service (`8C377FE0` with the lease at `8C366440`) |
| SP+24 | = RESULT | the dispatch's r11 = the call's result |
| SP+28 | `8C007E14` | the dispatch's r10 |
| SP+32 | the region | the dispatch's r9 (`8C377CC0` with the lease at `8C366440`) |
| SP+36 | = FN | the dispatch's r8 = r7, the function |
| SP+40 | = FN | the function passed on the stack to `kui_retail_gd_dispatch` |
| SP+52 | `8C007230` | the return into the GD hook |
| SP+76 | 0 to 3 | the hook's source: which of the four GD entries (`kui_retail_resident_hook` is 0) |
| SP+80 | F | the game frame |

[program] The game frame F (the hook's pushes): F+0 r14, F+4 r13, F+8
r12, F+12 r11, F+16 r10, F+20 r9, F+24 r8, F+28 the game's PR, F+32 SR,
F+36 onward the game's stack at the call. CART's request builders keep
their parameter block at their own stack top and pass it in r5 and r14
(seen in slot 14 `8C0BCCA4` and slot 19 `8C0BCD16`, `quotes.txt`; the
other builders were not all read): for such a REQUEST, F+0 and F+36 both
name the block, and F+36 to F+48 are its words. F+28 names the builder
that called (the driver table is in `cart_driver_table.txt` of the first
diagnosis).

## 4. Room

[count] Measured on the round's build of `8f3c7caca525` (`room.txt`):

| Part | Room | This change |
| --- | --- | --- |
| Worker | 3,940 bytes free to its stack from the last object (3,936 from the 32-byte aligned end); stack 1,984 bytes, span `0x11000` | grows; estimated 0.6-1.1 KB (two small functions, eight legends of about 30 bytes, about seven `retail_display_values` calls with five-word arrays). Not measured. |
| Low resident | 4 bytes (image ends `8C007DFC`, BSS at `8C007E00`) | none: no byte may change |
| Read-ahead aux | not measured | none: no byte may change |
| Stage | binary end `8CE576E4` (limit `8CF00000`); live end `8CED5AE8` (limit `8CFE0000`; no live limit defined in this recipe) | grows by the worker blob and its reloc table only |

**Stop rule:** if the worker grows by more than 1,536 bytes, stop and
report before packaging. The linker's own assert (worker state below its
stack) must pass in any case.

## 5. Host and linked checks

All on the build tree; none needs a game file.

1. `build/cart-off` (switch off, label `8f3c7caca525`) reproduces
   `8af84653…c49d`. PASS or stop (section 2).
2. The `_Static_assert`s of 3.1 compile in `build/cart-stop`.
3. The study's `module_parts.py`:
   `python3 -I module_parts.py build/cart-off build/cart-off/retail-toy-test-105.kui build/cart-stop/retail-toy-test-105.kui 8f3c7caca525 L`.
   With the label swapped, `resident-sci.bin` must be found whole in the
   new module four times, and `native-ra-aux.bin` and
   `vmu-sd-profile.bin` once each. The worker and the stage are expected
   not to match.
4. `stage.elf` of both builds: `.text` and `.bss` sizes equal; `.rodata`
   grows by the worker blob's growth plus its reloc table's growth
   (`_native_worker_blob_begin` to `_native_worker_reloc_end` in each
   `stage.map`), up to alignment.
5. `sh-elf-nm --size-sort` of both `native-worker.elf`: only `report`,
   `toy_exit_stack_rows` (if not inlined) and the new functions and
   strings change size.
6. Room: `room.sh build/cart-stop .` and the stop rule of section 4.
7. Host test `tests/test_toy_gd_stop_which.c`, including only
   `toy_gd_stop_which.h`. Main `Makefile`, after the
   `build/test-retail-cursor` rule, a standalone target (not added to
   `test`):

       build/test-toy-gd-stop-which: tests/test_toy_gd_stop_which.c src/loader/toy_gd_stop_which.h
       	@mkdir -p $(@D)
       	$(CC) $(HOST_FLAGS) $(SANITIZERS) $(INCLUDES) -Isrc/loader tests/test_toy_gd_stop_which.c -o $@
       test-toy-gd-stop-which: build/test-toy-gd-stop-which
       	./build/test-toy-gd-stop-which

   Cases (error, movie, function, command, result → expected): I/O after
   a status poll (1, 0, 1, 17, -1 → A); I/O after a request (1, 0, 0, 17,
   5 → A); I/O masked by a movie (1, 1, 1, 17, -1 → 0); refused request
   (0, 0, 0, 0, 0 → B); refusal while a command is owned (0, 0, 0, 17,
   0 → 0); function 6 refused (0, 0, 6, 0, -1 → C); function 11 refused
   (0, 0, 11, 0, -1 → C); a failed status poll (0, 0, 1, 0, -1 → 0); I/O
   and a refusal together (1, 0, 0, 0, 0 → A, the dispatch's order).
   The line budget (12 and 12, section 3.3) is checked by reading the
   two row lists, one `retail_display_values` = 2 lines.
8. `make test-game-vga` (AGENTS.md: a changed native reader embeds its
   stage).
9. Packaging as in the round (`docs/evidence/cdda-early-sdk-cart-round/package.py`
   and its README template): a reader-only ZIP replacing
   `KUI/apps/games/retail-native-cdda.kui`, plus the CONTROL module
   (`2e92c839c1aa`, the accepted pair with K-UI `daa1ec0316e1`). Run
   `python3 tools/check_gui_lines.py --installed-has` for the K-UI change
   the reader needs, as the round did. The README names K-UI
   `daa1ec0316e1` as the build the Diagnostics page's first line should
   show, and asks the owner to check it as usual (no photo of it).

Original-executable tests do not apply: no SDK admission or game path
changes. No console test of other games is needed.

## 6. The console run

One run, owner's choice to make it.

- K-UI `daa1ec0316e1`, the new reader copied over
  `KUI/apps/games/retail-native-cdda.kui`, cold CD boot.
- Games options as in the failing round: Background loading **New**, CD
  music **On**, Virtual VMU **Off**.
- CART Flag to Flag (U, MK-51007), one launch. Super Speed Racing is the
  same program; a second launch is optional.
- When the page comes: photograph page 1 and page 2 (they alternate every
  six seconds). Note what the screen showed just before (black, logo,
  movie, menu, race).
- Then power off. Put the CONTROL reader back afterwards.

## 7. How each page reads

First check page 2: SP `8C007F7C`, SP+8 `8C006EAA`, SP+36 equal to FN.
If they hold, the rows below apply. If SP+8 is not `8C006EAA`, the stop
came another way and the GD rows are only the state at the stop.

| WHICH | Also on the page | Meaning |
| --- | --- | --- |
| `0000000A` | FAILED 1, TRIES 0, OPEN 1, port fault 0, OFFSET below 16 (24 on a Mode 2 track) | **A1**: the sector at CURSOR+DONE has a bad raw header. Place that LBA in the disc record (track, file). Reading that sector's 16 header bytes from the owner's image would confirm it; that is a separate step the owner allows or not. |
| `0000000A` | TRIES 9 (or more), port healthy | **A2, fetches**: nine failed fetches of one block in a row. CRC and TOKEN say which kind. Timing under the nesting handler becomes the lead. |
| `0000000A` | TRIES 1 or more and port fault 1, or not acquired, or STATE 3 (LOST) | **A2, RESET**: the card port went unhealthy. With fault 1 the setters are the flag wait, the restore at release, and the CD music halt's wire stop (read-ahead aux). |
| `0000000A` | OPEN 0, ACTIVE 0, TRIES 0 | **A3**: the bus would not open for a read. LOAN not 0 means a card loan held it. |
| `0000000A` | LOAN 3 | **A4**: a card loan faulted (`native_loan_fault`). |
| `0000000B` | FN 0, RESULT 0, OWNED 0 | **B**: CMD names the refused request. For 16 or 17, LBA, COUNT and DEST name it: check the LBA against the disc record (gap, audio, past the end) and DEST against RAM and 32-byte alignment. For others, the block is at F+36 on page 2 (19: area, buffer; 40: buffer; 36: four pointers). BUSY's high byte 1 means a request came while a command executed. |
| `0000000C` | FN 5, 6, 7 or above 10, RESULT negative | **C**, against the program reading. F+28 names the caller. |
| `00000000` | | No check holds on the stored words. Read page 2's stack: the call's r7 and result are at SP+36 and SP+24. |
| no GD rows (today's rows) | | The guard did not pass: not a dispatch stop. The old reading applies. |

FN is the call that saw the error. For A it is often 1 (the status poll),
because a read fails in the background and the next call stops. CMD,
LBA, COUNT and OUT0-OUT3 then still name the read.

## 8. Fixes: separate later builds

Not part of this build. Each needs its own spec once the page names the
cause (study, "Fix directions"):

- A1: what the game gets for that sector (data or a drive error), in the
  cursor or the delivery. Low resident, 4 bytes free: room must be
  traded.
- A2 RESET via the CD music halt: keep a failed wire stop from poisoning
  the data stream (read-ahead aux).
- A2 fetches: find why under the nesting handler.
- A3/A4: find who holds the card at the read's start.
- B: answer that one request as the drive would, in `request()`. Low
  resident.

## 9. Model and effort

- Build and checks (sections 2-5): high effort.
- Packaging (5.9): medium.
- Reading the console pages (section 7): the table should suffice at high
  effort. If the page shows something the table does not cover, the
  diagnosis is a step for the strongest model at max effort. That would
  run on Fable and use the owner's Fable usage: ask first.
- Ultracode: off.
