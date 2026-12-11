<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Hydro Thunder (PAL): the disc read into 00830040 is a sound bank read into sound memory

Study of 11 December 2026. Read-only: no reader, K-UI or source change, no
build, no console run. Evidence and the rerunnable script:
[evidence/cdda-hydro-thunder-dma-2026-12-11](evidence/cdda-hydro-thunder-dma-2026-12-11/README.md).
The console result it answers:
[cdda-f1-f2-round-1-delivery.md](cdda-f1-f2-round-1-delivery.md),
"Follow-up the same day".

Tags: [program] read from the game's own program; [code] K-UI's source;
[record] the repository's documents and logs; [console] the owner's pages;
[inference] a conclusion not shown directly.

## The finding

- **Reading 1 holds.** `00830040` is the physical address of the
  Dreamcast's sound (AICA wave) memory, offset `0x30040`. The game reads
  its front-end sound bank, `WRAP.KAT`, by disc DMA straight into a buffer
  its sound library allocated in sound memory.
- **Reading 2 is ruled out.** The game's disc read routine keeps the area
  bits of a main-RAM buffer. A buffer at `8C830040` would reach the reader
  as `0C830040`, which every reader accepts. Only a buffer whose low 29
  bits are `00830040` (`00830040` or an alias of it such as `80830040`
  or `A0830040`) gives the value the reader showed [program].
- How sure: the destination's meaning is settled from the program. The
  last link, that the buffer was handed out by the sound heap, is shown
  for the function that calls the read, not watched at run time (see "Not
  established").
- How the console's own disc service treats this address is not in the
  repository. A retail release reads its bank this way, so on a console it
  very probably works [inference].

## The read the readers refuse

| What | Value | Source |
|---|---|---|
| Command | 17 (`0x11`), DMA read | [console], `include/kui/gd_service.h` |
| Start | LBA `85C77` = sector 547,959 (FAD − 150) | [console] |
| Count | `0x75` = 117 sectors | [console] |
| Destination | `00830040` | [console] |
| Caller | PR `8C1C97B2` | [console] |
| Refusal | reason 7, `KUI_RETAIL_GD_REJECT_DESTINATION` | [console], `include/kui/retail_gd.h` |

### The file is WRAP.KAT, the front-end sound bank

- `WRAP.KAT` starts at sector 547,959 (`85C77`) and is 241,448 bytes:
  117 whole sectors and 1,832 bytes [record: the bundle's disc
  inventory]. No other file holds that sector.
- The request is exactly its 117 whole sectors. The game reads the last
  part sector separately (below) [program].
- The bundle's layout is the one that ran: the console's launch record
  gives the program's start as `BOOTLBA 00085CED` and its CRC as
  `55E9B520`, the same as the bundle's `1ST_READ.BIN` [record].
- `.KAT` files are the game's sound banks: the program holds 42 `.KAT`
  names and a bank-name table (`8C0D84F4`) that includes `WRAP.KAT`, beside the messages "Loading bank %s
  %d" and "STATEMGR: COULD NOT LOAD THE WRAPPER BANK" [program]. That
  `WRAP.KAT` is "the wrapper bank" is [inference] from those names. Its
  bytes were not read (they are not in the bundle).

## How the game forms the address

From the bottom up. Addresses are in the PAL program, loaded at
`8C010000`.

1. **The disc read routine, `8C1C976E`** [program]. This is slot 1 of
   the SDK disc driver's table at `8C1D4564`; the file system library
   calls that slot with the caller's buffer unchanged (`8C1BDC2A`). The
   routine takes the start, the count, the buffer and a mode. It masks the
   buffer with `1FFFFFFF`. In DMA mode it issues command 17 with that
   physical address. In PIO mode it issues command 16 with the address
   made uncached (`A0000000` or'ed in). It calls `8C09EE44`, which jumps
   through `8C0000BC` with function 0: the console's disc service. PR
   `8C1C97B2` is the instruction after that call. After the read it skips
   all cache work when the buffer was an `A0`/`B0` address.
   - So a main-RAM buffer always arrives as `0Cxxxxxx`. `00830040` can
     only come from a buffer in area 0 of the physical map, which at
     `00800000` is sound memory.
2. **`MyFileRead`, `8C0990D0`** [program]. The game's own file layer,
   under the sound library. It requires a 32-byte-aligned buffer. It reads
   the whole sectors straight into the buffer with `gdFsRead`
   (`8C1BDA3E`). When the size is not a whole number of sectors, it reads
   the last sector into a buffer on the stack and copies the remainder to
   `buffer + whole sectors × 2048` with the CPU copy routine `8C09A970`.
   For `WRAP.KAT` that is 1,832 bytes at offset `0x3A800` [program,
   arithmetic].
3. **The file handler `8C098EDE`, operation 4 (load)** [program]. It
   finds the size, opens, calls `MyFileRead` and closes. The sound start-up
   (`8C0762A4`) installs it as the sound library's file handler.
   `amFileLoad` (`8C09DB2C`) calls it with operation 4.
4. **The game's bank loader, `8C075D86`** [program]. Given a bank name it
   gets the size, calls `amHeapAlloc(&buffer, size, 32, 2)` (`8C09CA44`;
   2 is the purgeable memory type by its message strings), then
   `amFileLoad(name, buffer)`, then logs "Loading bank %s %d". This is the
   function that builds the destination: the address is whatever the
   sound heap hands out. No constant `00830040`, `A0830040` or
   `8C830040` is in the program [program].
5. **The sound heap is sound memory** [program]. The sound library's
   test "is this in sound memory" (`8C09C268`) is
   `A0800000 ≤ p ≤ A0800000 + 001F4000`. `amHeapGetInfo` reports free
   memory as `001F4000 − (base − A0800000)`. So the heap's addresses are
   `A08xxxxx`, and `A0830040 & 1FFFFFFF = 00830040` [inference from the
   arithmetic; the run-time value was not observed].
6. **The SDK forbids what the game does** [program]. The SDK's own
   `amBankLoad` refuses a sound-memory buffer with "amBankLoad - can't read
   an asset into aica memory using gdfs". The game's loader does not call
   `amBankLoad`. It calls `amHeapAlloc` and `amFileLoad` itself, which do
   not check.

The sound library also writes AICA registers in its start-up
(`A0702C00`, `A07028BC`, with the sound memory base `A0800000`,
`8C09C6A0`) [program]. That is the ordinary driver installation, not part
of this read.

When on the console: the owner wrote of a blue screen "shortly after it
booted" [console]. A front-end bank read at start fits that [inference].

## The US disc (T-9702N), one line

The US program has the same disc read routine (same instructions, masks
to `1FFFFFFF`, command 17) at `8C1E2E2A`; whether it loads `WRAP.KAT`
into sound memory the same way was not checked [program]. It lacks the
`amBankLoad` message, so its sound library build differs.

## What the repository knows about the console's own service

- Nothing records how the console's disc service, or the console's disc
  DMA, handles a destination in sound memory [record: searched `docs/`,
  `src/`, `include/` and `tests/` for sound memory, AICA, audio RAM and
  DMA destination records].
- [docs/vc2-vram-dma.md](vc2-vram-dma.md) records the console's disc DMA
  into video memory under the Windows CE driver of Virtua Cop 2, as "a
  supported address class", from the original driver's code. It lists
  "audio RAM" among the classes K-UI still refuses [record].
- So whether the console delivers into sound memory, and how fast, is
  unknown. The game is a retail release that reads its bank this way, so
  a console very probably accepts it [inference].

## What each reading would require (no design)

Every installed reader embeds the shared request check and delivery in
its stage, so either change is shared loader code in every installed
reader, with the package and route audit of `AGENTS.md` ("Startup
performance is a shared loader requirement") and
[global-launch-policy.md](global-launch-policy.md) [record].

**Reading 1 (the one that holds).** The readers would have to accept a
DMA destination in sound memory and deliver the bytes there.
- `src/core/retail_gd.c`: the request check. In the Standard build the
  DMA destination goes through `guest()` (the `#else` branch at the DMA
  read check); `dma_guest()` exists only with
  `KUI_NATIVE_GD_MMU_BUFFERS` or Windows CE. `guest()` today turns any
  admitted address into `8C` + offset: admitting area `00` there would
  write the bank into main RAM at `8C830040` and miss sound memory [code].
- `src/loader/retail_resident.c` `map_guest()`: mapping and cache work
  (main-RAM purge must not apply) [code].
- `src/loader/retail_async.c`: the payload write and DMA progress
  (`memcpy` into the mapped pointer, or `native_payload_write` in the
  video-memory build) [code]. Writes to sound memory go over the G2 bus,
  which the CD music reader already handles with its own rules for its
  ring (`tests/test_toy_cdda_output.c` models the G2 FIFO) [record].
- The CD music reader keeps a ring in sound memory. A game read into
  sound memory and that ring must not overlap [inference; not checked].
- Readers affected: Standard `f8807cb16561`, standalone New
  `e5af01888606`, CD music `2169b7ca8619`, and every other installed
  reader that embeds the same check [code: all build
  `src/core/retail_gd.c`; console: the first three refused it].

**The precedent, `KUI_NATIVE_GD_VRAM_DMA`.** A DMA-only path into video
memory: `kui_retail_vram_dma_map()` (`include/kui/retail_vram_dma.h`)
admits two exact video-memory windows for DMA only, the mapper has
separate DMA access modes, and `native_payload_write()` writes with
aligned 16-bit stores. CPU and PIO address rules are unchanged. It is on
only in the experimental native OCRAM reader (default 0), and its record
names audio RAM as still refused [code, record]. A sound-memory path
would be the same kind of change for a different window, with the
console's sound-memory access rules in place of video memory's.

**Reading 2 (ruled out).** It would have needed `guest()` to treat area
`00` as main RAM. The program shows that is wrong for this game, and it
would overwrite main RAM at `8C830040`.

## Not established

- The run-time value of the buffer. That `amHeapAlloc` returned
  `A0830040` (and not `80830040`) is inferred from the heap's arithmetic
  and the read routine's mask; no model or console run observed it.
- Why the heap's block is at offset `0x30040`.
- The chain above the bank loader (which state calls it, and when).
- Whether the console's disc service and DMA write to sound memory, and
  at what speed. Nothing in the repository records it.
- What the game does if this read fails. `MyFileRead` and the bank loader
  both have failure returns, and the "COULD NOT LOAD THE WRAPPER BANK"
  message exists; whether that is fatal was not traced.
- Whether the US disc reads into sound memory the same way; only its read
  routine was compared.
- Whether the other `.KAT` banks are also read into
  sound memory. The loader is shared, so it is likely [inference], but
  later reads were not traced.
- How the CD music reader's ring and the game's sound heap share sound
  memory for this game.
- Left unmeasured by the step's scope: no emulation, no model run, no
  console test.
