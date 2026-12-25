# WinCE stream transfers into video memory (generic `ce-boot.kui`, 20 Nov 2026)

**Status: passed the owner's console test on 20 Nov 2026** ("the video memory
fix worked for both of the games": KISS Psycho Circus and Virtua Cop 2, CD music
Off; no launch report, so the GUI and payload CRC as launched are the owner's
word, not a record). One behaviour change to the generic Windows CE module,
`KUI/apps/games/ce-boot.kui`, against the installed `7b216f2e1136` (payload CRC
`04D83892`). The CD-music and Armada modules are unchanged.

A second kind of request, an ordinary read straight into video memory, is
admitted since 25 Dec 2026: [below](#ordinary-reads-into-video-memory-25-dec-2026)
(host checked only).

Test build: `a660354d804c` (commits `deb8319d` and its correction
`a660354d`), 85,236 bytes, payload CRC `9CF2A176`, SHA-256
`72dc006d86650b24daaec15e6a8ecb1575aa1cf7de8be409cc027658511dc8d5`.

## What failed

In the first data session (19 Nov 2026, probe build `88ff969d505c`, the same
reader as `7b216f2e1136`, CD music Off, Virtual VMU Off), two games stopped on
the reader fault `GD FUNCTION UNSUPPORTED` in `DMA_TRANSFER`
([session 1](wince-data-session-1.md)):

| Game | GD calls before | Refused transfer | Request |
|---|---|---|---|
| KISS Psycho Circus: The Nightmare Child (US) | 416 (2.6 s of CE time) | `0x044C0360`, `0x4800` bytes | `DMAREAD_STREAM_EX`, 10 sectors (`0x5000` bytes) |
| Virtua Cop 2 (JPN) | 4,241 (after the memory-card check) | `0x04575600`, `0x80000` bytes | `DMAREAD_STREAM_EX`, 257 sectors (`0x80800` bytes) |

Both RAM dumps hold the GD driver's scatter list for the request: 32 bytes of
RAM, then the body in PowerVR video memory (the 64-bit window at
`0x04000000`), then 2,016 bytes of RAM. The first piece had been delivered;
the reader refused the second. Virtua Cop 2's destination, piece and request
sizes are the ones photographed on the native route
([vc2-vram-dma.md](vc2-vram-dma.md)).

The CE reader admitted only main RAM as a DMA destination (`dma_guest`,
`src/core/retail_gd.c`). The native fix (`KUI_NATIVE_GD_VRAM_DMA`) was never
part of the CE readers. The other 15 games sent no such transfer in the part
that was played; any refused one stops the game.

## The change

`KUI_RETAIL_CE_VRAM_DMA` (Makefile.dc `KUI_CE_VRAM_DMA`, default 1 for the
generic module, 0 for the data and timing probes):

- `transfer()` and the synchronous `stream_step()` admit a stream piece in
  either PVR window (`0x04000000` or `0x05000000`, physical, P1 or P2), whole
  inside one 8 MiB window and 32-byte aligned (`stream_guest`, through
  `kui_retail_vram_dma_map`). Every other destination keeps `dma_guest`.
- The resident's mapper returns the uncached P2 address for a P1/P2 PVR
  address (`map_guest`). No cache maintenance: the G1 DMA does none either.
- Only a stream piece reaches that branch: `guest()` refuses any CPU pointer
  in P1/P2 outside RAM (a TOC buffer, a status block, a PIO destination), as
  the installed module does (correction `a660354d`; the first commit let such
  a pointer through to the mapper).
- The background reader's interrupt fills the piece through its P1 alias, as
  for RAM, and `kui_retail_ce_payload_copy` writes non-RAM destinations with
  aligned halfword stores (no byte stores to video memory).

Unchanged in this build: an ordinary `DMAREAD` into video memory is still
refused (none had been seen; [admitted since](#ordinary-reads-into-video-memory-25-dec-2026)),
and a CPU pointer in `0x04...` or `0x05...` (U0) stays CE's virtual address.

## Build and gates

```
make -f Makefile.dc build/retail-ce/entry.elf BUILD_ID=<12 hex> \
    KUI_RETAIL_CE_ASYNC_SLOTS=96 KUI_RETAIL_CE_MAP_RECORD=1
```

- `KUI_CE_VRAM_DMA=0` rebuilds `7b216f2e1136` byte for byte. The four CD-music
  modules and `ce-armada-all-on.kui` rebuild their installed `7b216f2e1136`
  bytes from the same tree, and the data probe (`KUI_WCE_PROBE=1`) rebuilds
  `88ff969d505c` byte for byte.
- Linked: the background resident ends at `0x8c00d700` (limit `0x8c00d800`),
  the standard CE resident at `0x8c00c4e8` (limit `0x8c00c800`); call-graph
  stack worst case 348 of 2,000 bytes; relaxed-call, instruction and layout
  gates pass; `tools/check_ce_virtual_vram_width.py` passes on both residents.
- `tests/test_wce_probe_admission.py` admits the exact module bytes in the
  GUI's seven production cases on FAT32 and exFAT.

## Host tests

`build/test-retail-gd-ce-vram`, `build/test-retail-async-ce-vram` (`make
test`) and `tests/test_retail_ce_map_guest.py`:

- the exact KISS and Virtua Cop 2 piece shapes, through the synchronous
  service and through the background reader with its interrupt: every byte in
  the modelled video memory and RAM, the neighbours untouched, the DMA-end
  and drive interrupts, completion;
- both windows through physical, P1 and P2 addresses, to the window's end,
  and through the background reader KISS's shape in each view: the body lands
  in that view only (`0b0cdf94`; dropping the view bit from the piece's P1
  alias fails it);
- refusals: crossing a window's end, the holes above each window, the TA and
  other areas, P3, an unaligned piece;
- an ordinary `DMAREAD` to video memory stays refused; a PIO pointer in
  `0x04...` reaches the mapper as CE's virtual address; a `GETTOC2` buffer or
  `PIOREAD` destination in P1/P2 video memory is refused before the mapper
  (CE's virtual window still passes), and that check fails without the guard;
- the resident's own `map_guest` and `ram_alias`, built for the host with and
  without the switch: PVR spans map to P2 with no cache maintenance, the rest
  of P1/P2 outside RAM never maps, CE's U0/P3 addresses keep their meaning,
  RAM maps through P2 after a purge.

The video memory is a host array. The G1 bus, PVR timing and what the games
draw are not modelled. The synchronous resident's own copy path (`read_part`
to `kui_retail_ce_payload_copy`) is not run on the host with a video-memory
destination: its halfword sink is executed in both linked residents by
`tools/check_ce_virtual_vram_width.py`, and its choice of that sink for P2
video-memory addresses was confirmed by disassembly in review.

## Console test

`KUI-WinCE-VRAM-Stream-Test-20NOV2026-0035-CST-a660354.zip` (SHA-256
`744e817bae8eb2f6f471de731a9f7511d3d076321aeb9880f976397eb12cd13b`): the
module as `KUI/apps/games/ce-boot.kui` and the installed `7b216f2e1136` in
`IF-NEEDED/`. KISS Psycho Circus (US) and Virtua Cop 2 (JPN), CD music Off,
Virtual VMU Off, cold boot from the K-UI CD:

- Do they get past the point where they stopped (KISS at boot, Virtua Cop 2
  after the memory-card check)?
- Do the screens look right (textures, movies)?
- Record the GUI build and `last-launch-a.txt` (module path, build, payload CRC).

## Not answered

- CD music On: those launches use the `ce-cdda-*` modules, which kept the
  refusal (since 25 Dec 2026 any of them can be built without it, on the new
  reader: [below](#ordinary-reads-into-video-memory-25-dec-2026)).
  Virtua Cop 2's takes such pieces since `949be408`, with the Armada all-on
  reader's 1 KiB stack for room (test build `949be40865cf`,
  [record](wince-cdda-bam4-group-test.md#test-build-949be40865cf-virtua-cop-2-stream-pieces-into-video-memory)),
  passed 22 Nov 2026: Virtua Cop 2 runs perfectly with CD music On (owner).
- Later scenes of the other titles, and any unrelated later stop in KISS or
  Virtua Cop 2.

## Ordinary reads into video memory (25 Dec 2026)

**Status: built and checked on the host. Console: not run.** Sources
`9b139ce` (the reader and the generic module) and `9a06539` (the CD music
modules).

### What failed

Midway's Greatest Arcade Hits Volume 2 (US, T-9714N) stopped at a picture on
24 Dec 2026, on the same request with CD music On (`ce-cdda-1e092410c41e.kui`
`42158ee6183e`) and Off (`ce-boot.kui` `91b0540103f0`). From the owner's
photographs of the stop:

| Field | Value |
|---|---|
| Stop | `GD REQUEST REJECTED`, function 0 |
| Command | `0x11`, an ordinary `DMAREAD` |
| Request | `0x400` sectors (2 MiB) from sector `0x85041` |
| Destination | `0x0433A600`, PowerVR memory (the 64-bit window) |
| Card | last block `0x039F2BB2`, `0x3A7` DMA blocks, no errors |

The reader admitted video memory only for a stream's piece, and checked an
ordinary read's destination against main RAM.

### Which requests the CE driver sends

From the disassembly of `wsegacd.dll` in this game's kernel and in Worms
Armageddon's: the driver locks the game's buffers and lists their physical
runs. Each run's address and length must be a multiple of 32. When the first
run holds the whole request (sectors times 2,048 bytes) it sends an ordinary
`DMAREAD` to that address, otherwise a `DMAREAD_STREAM_EX` with one transfer
for each run.

A picture in video memory is one physical run. So whole sectors read into an
aligned one are an ordinary `DMAREAD`, and a read that needs RAM buffers
for an unaligned start or end is a stream (KISS and Virtua Cop 2 above). The
same instruction pattern, a comparison and then command 17 or 38, is in the
driver of all 75 kernels examined. Any Windows CE game can therefore send
either request; it depends on how the game loads its pictures. None of the 17
games of the first data session sent the ordinary one in the part played.

### The change

- `KUI_RETAIL_CE_VRAM_READ` (Makefile.dc `KUI_CE_VRAM_READ`, 1 by default in
  the generic module, 0 for the probes) admits a `DMAREAD` destination by the
  rule of a stream's piece: the whole read inside one 8 MiB window, address
  and length multiples of 32. A read of 2,352-byte sectors must therefore have
  an even number of them.
- The transfer is the pieces' own: halfword stores through P2, from the
  background reader's interrupt or from the standard reader's calls. CPU
  pointers (`PIOREAD`, a status block, a TOC buffer) keep their meaning.
- CD music modules: `KUI_CE_CDDA_VRAM_DMA=1` (stream pieces) and
  `KUI_CE_CDDA_VRAM_READ=1` (ordinary reads) can be built for any kernel of
  the four profiles on the reader with SCI3 and the music by runs
  (`KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1`). The first is on by default only in
  Virtua Cop 2's module and, since later the same day, in
  [KISS Psycho Circus's](wince-cdda-four-us-games-test.md), and the second in
  none, so the 24 accepted modules keep their bytes.

### Builds

Build `9a065391e75b`, the generic module with the flags of the installed
`91b0540103f0` and the new default:

| Module | Bytes | Payload CRC | SHA-256 |
|---|---:|---|---|
| `ce-boot.kui` | 85,368 | `80375931` | `545034d4e482726628265ac6ccafc5cabe628c0e4474f8b32ca2d9721781c8d5` |
| `ce-cdda-1e092410c41e.kui` | 137,716 | `46EECDFA` | `a7b82630466cd4048740e94456db779c6f0baf7d517484dcd43e13b764a0172c` |

- `KUI_CE_VRAM_READ=0` rebuilds the generic module of `c9d6483` byte for byte.
  All 24 accepted Windows CE recipes, built from `9a06539` with the label
  `cecompare000`, match the payload digests recorded for main in
  [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt).
- Linked: the generic background reader ends at `0x8c00d720`, 224 bytes below
  its limit, and the standard one at `0x8c00c548` (limit `0x8c00c800`); stack
  worst case 368 of 2,000 bytes. The CD music readers end at `0x8c00d620`, 480
  bytes below the limit, without the small stack; worst case 568 of 2,000.
- `tools/check_armada_ce_excerpt.py` admits the pool guard with the
  video-memory branch in all four profiles. The guard and its span helper are
  the ones pinned for Virtua Cop 2, which passed on the console; only a moved
  pool's two literals and, in World Party's profile, one branch distance
  differ, and each is checked before the body is hashed.
- `tools/check_ce_virtual_vram_width.py` passes on every reader, and the
  launch preparation admits both modules (`tests/test_wce_probe_admission.py`
  for the generic one, `test-wince-packaged-prepare` with the owner's kernel
  for the other).

### Host tests

`build/test-retail-gd-ce-vram-read`, `build/test-retail-async-ce-vram-read`,
`build/test-retail-async-ce-cdda-vram-read` and the `reader-pvr-read` suite of
`tests/run_sci3_ce.sh`:

- the photographed request, 1,024 sectors to `0x0433A600`, through both
  readers: every byte in video memory, nothing written around it, the
  interrupts and the completion;
- both windows through physical, P1 and P2 addresses, to a window's last
  byte, and raw 2,352-byte sectors;
- refusals: a read that crosses a window's end, the holes above each window,
  unaligned addresses and lengths. A `PIOREAD` to `0x04...` still goes to CE's
  virtual address;
- an abort, an initialization and a reset in the middle, and a card error;
- 257 sectors with a music read pending on the card, on the older reader and
  on SCI3, with overruns, CRC errors and a slow card among the passes.

Not tested on the host: a read into video memory together with the music by
runs (`tests/test_wince_music_runs.c` models the game's reads without a
destination). Not modelled: the PowerVR's timing, what the game draws, and how
long 2 MiB of halfword stores keeps the CPU from the game.

### Not answered

- Whether the picture and the rest of the game appear: this needs a console
  run, with CD music On and Off.
- Whether a game sends a read that ends outside the window or is not a
  multiple of 32 bytes. It would be refused as before.
