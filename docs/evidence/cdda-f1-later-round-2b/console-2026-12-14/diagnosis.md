<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Round 2b: why Roadsters (1018, 1019) stopped, diagnosis

15 December 2026 (CST, America/Chicago). Host reading only. No build, no
source change, no console request. The pages and logs are in
[README.md](README.md). Scripts and outputs are in [diag/](diag/).

Tags: [console] the owner's run or answer; [code] K-UI's source or the
delivered reader's linked bytes; [program] read in the owner's Roadsters
programs; [count] arithmetic; [inference] reasoning that was not checked
directly; [record] an earlier document.

## In short

- **It is not a game exit.** Both pages are the reader's own GD service
  stopping the game: the jsr at `8C006EA6` in
  `kui_retail_resident_dispatch` (`8C006D10`), the same stop as the CART
  round of 13 December. SP `8C007F7C` fits that caller and no other.
  [code] [console]
- **The US row is live.** It is the dispatch's own frame at the stop.
  It shows a GD REQUEST (function 0) that returned 0. [code] [console]
- **The best-supported cause: the game asked for a disc read into sound
  RAM, and the reader refused it.** At that REQUEST the game's r13 was
  `A0830040`: sound RAM (physical `00830040`) through the uncached alias.
  The game's read builder keeps the read's buffer in r13 at exactly that
  call. The reader's disc service takes buffers only in main RAM, so it
  refuses this read, the REQUEST returns 0, and the dispatch stops the
  game. [code] [program] [console] [inference for "this was a read"]
- **Not round 2b's new code.** The lease, the heap hook, the DIRECT32
  restart, the release check and the stage's patches play no part. The
  refusal is in the common disc service (`src/core/retail_gd.c`,
  `guest()`), which every native reader shares. [code]
- **CD music Off would not avoid it** (by code): no reader's disc service
  takes a sound-RAM buffer. With CD music Off and Background New, K-UI
  refuses Roadsters before launch anyway. [code] [record]
- **The owner's answer fits.** The page came directly after the
  bootstrap, so at start-up, before any menu. Roadsters' restart only
  comes in play, so HEAP RESTARTS 0 is what start-up should show.
  [console] [record]
- **Fix direction:** let the disc service deliver a read into sound RAM,
  clear of the reader's own music ring. Spec at high effort; one build;
  one console round. Details below.

## The page, word by word

The page code is `toy_exit_stack_rows` (`src/loader/vmu_native_passive.c`,
line 1751). It always reads SP+8 to SP+36 of the hook stack, through the
uncached alias, and labels them as a caught exit's GAME PR and r14 to r8.
FROM is the R12 column plus `0x410`, a rule written for Kanon; here it
points at nothing useful. [code]

Which caller enters the worker's terminal with SP `8C007F7C` was settled
on 13 December for the same reader family
([cdda-early-sdk-cart-exit-diagnosis.md](../../../cdda-early-sdk-cart-exit-diagnosis.md)).
`diag/check.txt` checks it again in this reader's own low resident
(the local build's resident is held whole in the delivered module, at
offset `0x48EB4`): [code]

- The GD hook sets r15 to `8C007FD0` and calls the dispatch.
- The dispatch pushes 32 bytes and takes 12 more; the low failure routine
  pushes 40. `8C007FD0 - 32 - 12 - 40 = 8C007F7C`.
- The stop is the jsr at `8C006EA6`, return address `8C006EAA`. All three
  stop checks reach it: A (image read failed) falls into it, B (REQUEST
  refused) and C (unsupported function) branch back to it from
  `8C007064`.

### US (1019): the row is the stop's own frame

| Word | Value | What it is at the stop |
| --- | --- | --- |
| GAME PR | `8C006EAA` | The return address of the stop's jsr. |
| R14 | `8C0052B0` | The dispatch's r14: `native_loan_blocked`. |
| R13 | `A0830040` | The game's r13. Neither the GD hook nor the dispatch writes r13, and the routines it calls keep it. |
| R12 | `8CBDA1E0` | R9 + `0x320`: the dispatch's pointer to the GD service. |
| R11 | `00000000` | The GD call's result. |
| R10 | `8C007E14` | The dispatch's pointer to the region cell. |
| R9 | `8CBD9EC0` | The region base: the lease payload `8CBC8640` + `0x11880`. |
| R8 | `00000000` | The GD function: 0, REQUEST. This word is in the next 32-byte line; it may be older. |

So the line holding PR to R9 reached RAM after the stop. The register
set cannot be an older frame: nothing else calls the low failure from the
dispatch, and that call never returns. [code] [console]

With function 0 and result 0 the dispatch stops on check B (no command
owned, result 0) or on check A (the service's error is I/O and the toy
suite is not active; checked first). The page holds neither the service's
error nor its command. [code]

### PAL (1018): the same stop, older row

GAME PR `8C006D8A` is the return of the dispatch's call to
`kui_retail_gd_dispatch` (`8C006D86`). R10 `8C006E8A` is the return of
its call to `kui_retail_async_trace` (`8C006E86`). R9 `8CBE18C0` is the
PAL region base (lease payload `8CBD0040` + `0x11880`). These are older
frames of the same dispatch in the same stack slots, as Super Speed
Racing showed on 13 December. SP is live and the same. So PAL stopped at
the same site; its row does not show the failing call. [code] [console]

The dump rows follow the Kanon rule (R12 + `0x410`). In the US row R12
is the GD service's pointer, so FROM `8CBDA5F0` is region + `0x730`,
inside the reader's own region in the lease. In the PAL row R12 is stale
and FROM `8CB7FD90` holds zeros. Neither says anything about the stop.
[code] [count]

## The path in the game

[program] Both programs are the same code at other addresses
(`diag/check.txt`, `diag/listing.txt`):

1. The disc library's driver table has twenty slots (US `8C0CE074`).
   Slot 1 is the read request builder (US `8C0B5B06`, PAL `8C0BBE86`).
2. The builder's first instructions keep the buffer argument in r13
   (`mov r6,r13`). It then builds command 17 (DMA) with
   `buffer & 1FFFFFFF`, or command 16 (PIO) with `buffer | A0000000`, and
   calls the REQUEST wrapper (US `8C078DC4`, r7 = 0, through
   `8C0000BC`). Nothing between writes r13.
3. So when the GD REQUEST comes from the read builder, the game's r13 is
   the read's buffer. On the US page r13 is `A0830040`.
4. The library's read (US `8C0A8E5E`) takes the DMA path for a 32-byte
   aligned buffer, with the handle's transfer mode, and the PIO path
   otherwise. `A0830040` is aligned. Which command was sent is not on
   the page.
5. The reader's disc service (`request()`, `src/core/retail_gd.c` 265ff)
   checks a read's destination with `guest()`: only areas `0C`, `8C` and
   `AC` inside main RAM. `A0830040` (PIO form) and `00830040` (DMA form)
   are both refused: REJECT_DESTINATION, return 0. Then check B stops
   the game. [code]

Roadsters' sound layer (the AUDIO64 library) addresses sound RAM through
the base `A0800000` (its system block at `8CB742F8`, word +4), and the
game registers its own file routines with that library (`8C064AA0`
registers `8C0635C0` and `8C063680`). A sound-RAM read buffer
`A0830040` = base + `0x30040` fits that layout. [program] Which routine
asks for this read was not traced. [inference]

What is proved and what is not:

- Proved [code] [console]: the stop is the reader's GD dispatch; in the
  US run it followed a REQUEST that returned 0; the game's r13 then was a
  sound-RAM address; the read builder holds its buffer in r13 at that
  call; the disc service refuses any sound-RAM buffer.
- Inference: that the refused REQUEST was the read builder's. Other
  REQUEST slots leave r13 as their caller had it. None of them has a
  reason to hold a sound-RAM address, and a refusal needs a bad
  parameter. A read into sound RAM is the one call that explains both
  words.
- Inference: that PAL stopped on the same read. Same code, same moment;
  its row is stale.

### The candidates, ranked

1. **A read into sound RAM refused for its destination (check B).**
   Fits every live word. Not proved only because the page does not print
   the command and destination.
2. **A latched image-read failure (check A).** Possible only if an I/O
   error was set earlier while the toy suite was active (that hides
   check A) and this REQUEST came after it ended. Nothing on the page
   points to it, and it does not explain r13. Weak.
3. **The lease starving the pool, as CART did.** Ruled out as the
   direct cause: a buffer from a failed allocation would be a small
   number, not a sound-RAM address. The spec also gives Roadsters 4.10
   and 4.13 MB free beside the lease [record].

### What round 2b's parts did

| Part | Bearing |
| --- | --- |
| Lease | None on this call: the buffer is a fixed sound-RAM address. Only the region's place (R9) comes from it. |
| Heap hook, release check | AT/VALUE/EXPECT are the last free the check saw. It passed. Not a fault word. [code] |
| DIRECT32 restart | Never ran (HEAP RESTARTS 0). The restart only comes from the game's mode function in play [record]; the stop was at start-up [console]. |
| Stage's patches, CD music output, controller | Not on this path. The stop is the disc service's own check. [code] |
| The disc service | The cause: its destination rule has no sound RAM. |

## What the owner's "when" answer changed

[console] "Directly after the bootstrap" puts the stop at start-up,
before any menu. That fits a sound set-up read, and it rules out the
restart path, which comes only in play. Had the page come in a race or
back at the menus, the DIRECT32 restart would have been a candidate,
even with HEAP RESTARTS 0 (a stop on the way in). [inference]

## CD music Off, or another reader

- Every native reader's disc service is built from
  `src/core/retail_gd.c`; no switch in `guest()` admits sound RAM (the
  exceptions are the CE and MMU paths and the cache-RAM bootstrap).
  So by code no reader would take this read. [code] Not checked reader
  by reader.
- With CD music Off and Background New, K-UI refuses Roadsters before
  launch ("SDK not recognized ... Set Background loading Off";
  `cdda-f1-later-round-1-spec/outputs/route426-base.jsonl`). Roadsters
  has no console record on any K-UI reader before this run. [record]

## The host model

The start-up model (`diag/model.txt`) cannot reach this read: its
firmware stub completes no disc command, so the library repeats the
drive's init (command 24) from step 91.0 million and never reads a file.
[program] So the read's caller and its exact command stay unmeasured.

## Fix direction

Let the disc service deliver a read into sound RAM. [inference]

- Accept read destinations in sound RAM (physical `00800000` to
  `009FFFFF`; the `A08xxxxx` PIO form and the `008xxxxx` DMA form the
  builder makes) and write the bytes by the CPU over the G2 bus, with
  its FIFO waits, as the reader already writes its music ring.
- Refuse a span that overlaps the reader's own ring in sound RAM (under
  AUDIO64 the driver's spare memory from `0xD040`,
  `src/loader/toy_cdda_output.c:272`), so a game load cannot overwrite
  the music. `00830040` is far above it, but the check must exist.
- A precedent exists: the opt-in video-RAM destination map
  (`kui_retail_vram_dma_map`, `KUI_NATIVE_GD_VRAM_DMA`).
- Where: `guest()` and the read's delivery, both in the low resident.
  In this build its image ends at `8C007DFC` and its data starts at
  `8C007E00`: 4 bytes free [count], as in the CART round [record]. Room
  must be traded or the work placed elsewhere; how was not studied.
- Effort: the spec at **high** (it extends an existing destination rule
  with a precedent); the build at high; one console round. Optional
  before it: the existing stop page (`KUI_TOY_GD_STOP_PAGE`, CART round)
  on this reader would print the command, destination and error and
  settle candidate 1 against 2 in one launch. It needs a build. Ask the
  owner which.

## Cool Boarders Burrrn 169 (one note)

[console] [inference] Roadsters' cause is a start-up disc read refused
before play; it ends the session before any restart could come. It does
not bear on 169: 169 passed start-up, played menus and a run with music,
and its report shows `CD HR N 0`. Why 169's restart did not come in that
session is a separate question, not studied here.

## Unmeasured

- The caller of the refused read, and whether it was command 16 or 17.
  The page does not print them; the model cannot reach them.
- PAL's failing call (its row is stale).
- Whether a real console's GD DMA can write sound RAM, or the game uses
  PIO there.
- Whether other titles read into sound RAM. A census would be a new
  sweep; ask first.
- Where the fix's code can live (the low resident has 4 bytes free).
- Why 169's restart did not come.

## Inputs

| Input | SHA-256 | In the repo? |
| --- | --- | --- |
| Roadsters US `1ST_READ.BIN` (815,104 bytes, CRC `F918AAE8`) | `6534c7c73abc65718017925d0c0af86c3b6d1c9e09407ee648f51a5fdc46da56` | no, the owner's game file |
| Roadsters PAL `1ST_READ.BIN` (840,576 bytes, CRC `702D56A6`) | `3ef48a632796a951b68ae3d5b3499b12caa3eae0c1a3a6c114bcfd465222595d` | no |
| Roadsters US / PAL `IP.BIN` (model only) | `4e3a8b31...e831ff` / `1feed925...b8004e` | no |
| Delivered reader `retail-native-cdda-9d30e9155a1e.kui` | `ed8915b1954d012e26e1003fe5c951d4ffa85807d25a37059283088e8e30d03c` | yes, `../` |
| Low resident of the local build (source `9d30e915`, clean) | `68c11f868f6b0396c3929b55578d8e6861518d02189352e5c75cdef316101a5d` | no, build output |

The game files were read in place with `python3 -I` and the cross
disassembler, from scripts outside the game folders. Run
`python3 -I diag/check_diag.py <module> <resident-sci.bin> <US> <PAL>`;
its output is `diag/check.txt` (all checks PASS).
