# CD music: a reader that clears K-UI's leftover memory (design)

5 December 2026. The owner: "Design the new reader but definitely make sure
the current reader isn't lost." The way back is the checkpoint,
[cdda-checkpoint-round-1.md](cdda-checkpoint-round-1.md). This page is the
design and the build's spec. Nothing is built.

## The question

Kanon (T20105M, V1.005) leaves at its start under every reader because a
text line's length word, which the game never sets, holds K-UI's leftover
data: part of a disc image path, `0x652C6564`
([cdda-kanon-monaco-diagnosis.md](cdda-kanon-monaco-diagnosis.md), the third
diagnostic's result). With that word 0 the line takes no character cells
and the failure cannot happen. The new reader zeroes the memory K-UI leaves
between the game's program and the reader's stage before the game starts.
One console round answers three things: does Kanon then start and play,
does any game that worked with round 1 change, and what the clear adds to
each launch.

## What memory holds when the clear runs

At the point chosen below: the IP and the program are loaded and checked,
nothing else of the launch has been written to game memory yet.

| Range | Holds | Cleared |
|---|---|---|
| `8C000000`-`8C00FFFF` | firmware area; the reader's low resident (round 1's link: SCI resident to `8C007FE0`, legacy to `8C007D00`); IP and bootstrap 2; the game's start-up stack (`KUI_VMU_NATIVE_OWNER_STACK_LOW`/`HIGH`, in the IP area) | no |
| `8C010000` to the program's end | the game's program (its first 128 bytes become the reader's entry trampoline later) | no |
| the program's end to `8CE00000` | nothing of the launch: K-UI's program and heap, and the tail of the module's own entry program (round 1's ends at `8C066478`), all dead | **yes** |
| `8CE00000`-`8CECE948` (round 1's link) | the running stage: code, the worker and read-ahead images (`__native_worker_blob_begin` at `8CE223C0`), the resident images, BSS with the boot region (`8CECC420`) and the image reader's one sector buffer | no |
| `8CECE948`-`8CFE0000`, `8CFF0000`-`8D000000` | not used by the stage; K-UI's leftovers | no (see below) |
| `8CFE0000`-`8CFF0000` | the stage's stack | no |

Why the clear must stop at `8CE00000` [code]: the worker reaches game
memory only at the game's own first heap call. The low resident's hook then
calls stage code (`kui_vmu_observe_stage_install`,
`src/loader/vmu_native_heap_probe_stage.c`), which takes the lease through
the game's allocator and relocates the worker into it (`native_passive_run`,
`src/loader/vmu_native_passive_stage.inc`). So the stage must still be
whole when the game runs, and the lease, which lies in the cleared range
(Kanon's at `8C255440`), is written after the clear. A program ends at
`8CC10000` at most (`KUI_RETAIL_EXEC_MAX_BYTES`).

For Kanon the cleared range is `8C0DCAE4`-`8CE00000`, 13,776,156 bytes
(program 838,372 bytes). Its line at `8C87AFC0` is inside it.

## The change: one behavior change, in the stage only

1. **Switch.** `TOY_LEFTOVER_CLEAR=1` in `Makefile.vmu-native-toy-suite`
   gives the stage `-DKUI_STAGE_LEFTOVER_CLEAR=1` and assembles the new
   leaf. The recipe refuses it without `TOY_WIRE_SAVE=1`; the source
   refuses it with `KUI_RETAIL_CE`, `KUI_NATIVE_PHYSICAL_DISC` or any Smash
   switch. Its configuration line is printed only when it is on. Off,
   every built byte stays as it is.
2. **Where.** In `kui_retail_stage_main` (`src/loader/retail_stage.c`),
   right after `boot_crc = kui_retail_crc32(0, boot, exec_bytes);`: after
   the program is loaded, descrambled if marked, and checked; before VGA
   identification, the survey's launch record, the trampoline and the
   resident's installation. Whatever the stage writes into game memory
   after this point is the reader's own and stays; the launch record can
   carry the clear's time.
3. **What.** Zero exactly `KUI_RETAIL_EXEC_ADDRESS + exec_bytes` up to
   `KUI_RETAIL_STAGE_ADDRESS`, through the uncached P2 alias: the 0 to 31
   bytes up to the first 32-byte boundary with byte stores in C, the rest
   with a new leaf, `kui_stage_leftover_clear(begin, end)`, in its own
   file. Its loop is the accepted Smash leaf's
   (`src/loader/smash_ce_return_ram_clear.S`: eight word stores per 32
   bytes, integer registers only, no FPU, no device register), with the
   bounds taken from r4 and r5 and a guard for an empty range. The Smash
   leaf is not touched.
4. **Checks before the first store**; any failure stops the launch with
   `LEFTOVER CLEAR BOUNDS FAILED` and a detail word, with nothing written:
   the program size nonzero and within `KUI_RETAIL_EXEC_MAX_BYTES`; begin
   below end; end equal to the stage's link start; the stage's BSS end at
   or below `KUI_RETAIL_STAGE_MEMORY_END`; the stack pointer inside the
   stage's stack.
5. **Its time.** The clear runs in chunks of 256 KiB. Between chunks the
   stage reads the video scan-line counter (`A05F810C`, bits 0 to 9, as
   `retail_display_pause` does; no timer channel is borrowed) and counts
   each wrap. VB is the number of vertical blanks during the clear: one per
   16.7 ms at 60 Hz, 20 ms at 50 Hz, give or take one. A chunk takes a few
   milliseconds [estimate], far less than a field, so no wrap is missed.
6. **The cache.** The stage runs with CCR `0x909` (set at `_start` and by
   `kui_retail_stage_sync`): the operand cache is on and the stage's P1
   addresses are write-through, so no dirty line exists that could later
   be written back over the zeros. Clean lines that may still hold old
   bytes are discarded by the full-memory purge in `kui_retail_stage_sync`
   (called from `install_resident`) and again before bootstrap 2, and the
   relay invalidates the operand cache before the game runs. No stage code
   reads the cleared range in between; the build confirms that on the call
   path (VGA identification, the survey, the trampoline).
7. **Shown and recorded.** The stage shows one line, `LEFTOVER CLEARED
   BEGIN END VB`, with the three values. The launch record gains
   `CLEAR <begin> <end> VB <n>` (8, 8 and 2 hex digits) after its SESSION
   line (`src/core/toy_survey.c`, three fields of the launch record in
   `include/kui/toy_survey.h`, both under the switch). The line is written
   only when it fits whole in the record's 511 characters; a record near
   the limit (long title and build) goes without it.
   `tools/toy_survey.py` reads CLEAR as optional; older records read as
   before.
8. **Base.** The third diagnostic's configuration (`TOY_EXIT_STACK=1`), so
   that if Kanon still leaves, its two pages show the line's block again.
   Before such an exit every game runs as with round 1. Report: still
   TEST 105. The label is the source commit's first 12 hex digits.

## What it does not do

- **The stage's area**, `8CE00000`-`8D000000`, becomes the game's memory
  after its first heap call and still holds the stage's bytes, and K-UI's
  leftovers above the stage's BSS. A game whose heap reaches there still
  meets them. Clearing the retired stage area at that heap call is a
  possible later step if a game needs it; not designed.
- **Other readers** (Standard, the New reader for CD music Off, Smash,
  Windows CE, physical disc) are unchanged. Kanon with CD music Off stays
  as it was. Every installed reader embeds its stage, so giving them the
  clear is a later decision with its own audit and console comparison.
- **Devices** that K-UI might have left writing into the cleared area are
  not checked. Kanon's failure was static data.

## The build's checks (nothing more without asking)

1. Switch off: at label `f178e0bc09d5` the source gives round 1's file
   byte for byte; with `TOY_EXIT_STACK=1` at label `c6cac9e5d0d9`, the
   third diagnostic's file byte for byte.
2. The leaf's host proof, in the style of
   `tests/test_smash_ce_return_ram_clear.py`, running the linked leaf from
   the built stage: an empty range (no store), one block, many blocks;
   the words just below begin and at end unchanged; r8 to r15, PR, GBR,
   MAC and the FPU untouched; the decoded body as expected.
3. The C side's arithmetic on the host: the head bytes, the chunk ends and
   the last chunk, for programs of 1, 31, 32 and 33 bytes and the maximum.
4. The linked stage: the call lies after the program's checksum and before
   VGA identification, the survey record and the trampoline; every stage
   section at or above `8CE00000`; the worker, the auxiliary and both low
   residents the same bytes as the comparison build (the change is
   stage-only); `make test-game-vga`.
5. The survey record: the host test writes and reads a record with CLEAR,
   one too long for it, and one without it.
6. `python3 tools/check_gui_lines.py --installed-has f7ebaa8e 37157824`:
   PASS (K-UI `f178e0bc09d5` installed).
7. One independent read of the diff.

## Delivery

Module-only manual-copy ZIP against K-UI `f178e0bc09d5`:
`KUI/apps/games/retail-native-cdda.kui` (the new reader), a new blank
`KUI/SURVEY/STREAM.TXT` (100 slots, a new ID), and
`CONTROL/KUI/apps/games/retail-native-cdda.kui`, round 1's bytes from the
checkpoint. The README's first lines say what to send back and that
Diagnostics' first line must name `f178e0bc09d5`.

## The console test

CD music On, Background loading "On - New (X)", as in round 1.

1. Kanon (T20105M, V1.005): a first and a repeat launch. Does it pass the
   start, reach its title with CD music, and play a few minutes? If the
   exit page comes instead, photos of both pages.
2. PAL Toy Commander (a real VMU in port A) and Giga Wing (the US disc),
   a first and a repeat launch each, to where the music plays. Anything
   different from round 1: the start's length, the music, play?
3. Send back `KUI/SURVEY/STREAM.TXT` and a photo of Diagnostics' first
   line.

Optional, one launch if the owner wants it answered: Monaco Grand Prix
Racing Simulation 2 (the PAL disc). Its launch record shows whether the
clear ran before it restarts.

## Reading the result

- **Kanon starts and plays:** the leftover length word was its stop.
  Then the owner decides whether the CD music reader keeps the clear, and
  separately whether the other readers get it.
- **Kanon leaves with the `0x100` page again:** page 2's length word says
  which way: zero means another cause; K-UI's bytes again mean something
  wrote there after the clear.
- **CLEAR lines:** VB per launch, the clear's own cost, part of the time
  from K-UI to bootstrap 2. Estimate for Kanon's 13.1 MiB with uncached
  word stores: 6 to 14 VB, about 0.1 to 0.25 s [estimate, not measured].
  If that is too slow, a store-queue fill is a separate change with its
  own test.
- **A round 1 game behaves differently:** the new reader is set aside;
  `CONTROL/` goes back to round 1.

## Not established

- What a disc boot leaves in memory. Kanon works as a release, so
  something harmless; zero is assumed, not measured.
- Whether Kanon plays on after its start.
- Monaco: no prediction. Its restart is after its launch record was
  written, which is after the clear's place.
- The clear's real speed on the console.
