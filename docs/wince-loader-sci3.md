<!-- SPDX-License-Identifier: GPL-3.0-only -->
# SCI3 in the regular Windows CE loader (`ce-boot.kui`)

24 December 2026 (CST). **Checked on a PC. Not run on the console yet.** `KUI_CE_SCI3=1`
([Makefile.dc](../Makefile.dc), 0 by default) links [`sci3.c`](../src/experimental/sci3/sci3.c) in place of
`sci_stream.c` and `sci_sd_bus.c` in the background reader of the regular Windows CE loader. That is the module every
Windows CE game uses with CD music Off.

**Why.** Sega Rally 2 (US) with CD music Off showed 82 CRC errors in 51,570 blocks, 116 overruns and 190 repairs.
After an overrun the old driver goes on in the middle of the damaged block. SCI3 ends the reception and fetches the
block again ([the driver's record](wince-sci3.md)). The CD music test build `a94f0d0e26c7` had the same change and the
same reader settings, and Armada and Worms World Party passed with it.

## The module

```
make -f Makefile.dc build/retail-ce/entry.elf BUILD_ID=... KUI_RETAIL_CE_ASYNC_SLOTS=96 KUI_RETAIL_CE_MAP_RECORD=1 \
    KUI_CE_VRAM_DMA=1 KUI_CE_VRAM_READ=1 KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2 KUI_CE_POOL_KIB=0 \
    KUI_CE_READAHEAD=0 KUI_CE_SCI3=1
```

`ce-boot.kui` `166d782cb06c`: 84,336 bytes, payload CRC `9B7153A4`, SHA-256
`902eedf446bf89e9e7320773610124b0cf4c141bcac8f7289dd250a2a522d116`.

- **Kept:** the 96-slot map, reads and stream pieces into video memory, all 21 counters and the report page.
- **Kept: the slow window (16, adaptive 2).** It means the same as before: after an overrun the next 16 receptions run
  at 6.25 MHz, and the window doubles up to 64 while overruns come back within 8 receptions of its end. SCI3 loses
  bytes for the same reason as the old driver (the channel's DMA waits too long), so the window has the same use. The
  values come from the console's tests (steps D4 and D5 of [the roadmap](wince-roadmap.md)), and the CD music build
  above used them with SCI3.
- **Left off:** the RAM pool and read-ahead. SCI3 has no read-ahead, and the makefile refuses the two together.
- **On the report:** REPAIRED and DEFERRED stay 0. OVERRUNS counts receptions that lost a byte.

| Background reader | Old driver | SCI3 |
|---|---|---|
| Bytes | 16,124 | 15,092 |
| End, limit `0x8c00d800` | `0x8c00d720` | `0x8c00d320` |
| Room below the limit | 224 bytes | 1,248 bytes |
| Worst stack, of 2,000 | 368 | 336 |

**Corrected in `aa40ef99`:** after a CRC error on a card that then answers late, the read never ended
([the record](wince-sci3.md#what-the-windows-ce-form-is)). The old driver has the same fault and stays as it is.

## Work with interrupts off

[`tests/test_ce_loader_drivers.c`](../tests/test_ce_loader_drivers.c) runs 300 seeded readers' lives (937 requests:
pump and interrupt service, cancels, disconnects, reads into video memory) on both drivers. The results, the delivered
bytes and the state are the same. It counts the bytes moved by program, the slow part, in one interrupt and in one GD
call:

| Fault on the wire | Old: interrupt / call | SCI3: interrupt / call |
|---|---|---|
| None, or one bad CRC | 54 / 54 | 54 / 54 |
| The same block bad twice | 570 / 570 | 570 / 570 |
| Always bad | 1,136 / 3,976 | 1,136 / 3,976 |
| One byte lost | 54 / 54 | 568 / 54 |
| Bytes lost twice | 568 / 54 | 568 / 54 |
| Bytes lost in every reception | 570 / 622 | 568 / 622 |
| Card taken out | 343 / 691 | 343 / 691 |

A bad or late token, a busy channel, a cancel and a port fault give the same figures on both. The row "always bad"
needed 2,500 lives: in 300 the old driver's longest call was 2,840 bytes.

The longest interrupt over all faults is the same, 1,136 bytes. One lost byte can now cost one programmed block (568
bytes) inside the interrupt, when it falls into an earlier fault's slow window; the old driver does the same after a
second loss. With a loss in every reception SCI3 takes 9,913 interrupts where the old driver takes 26,843. Neither
driver starts more than one reception or delivers more than one block in one interrupt. These are counts from a model,
not times from the console.

## Host checks

- [`tests/run_sci3_ce.sh`](../tests/run_sci3_ce.sh) runs the whole suite of the generic reader on SCI3: 170,156
  checks, and 215,606 with reads into video memory. They include CRC failures, overruns, cancels and a missing card.
  The CD music suites and the lives above are in the same script.
- The module passes the linked checks: layout, stack from the call graph, relaxed calls, instructions, video memory
  width.
- [The boot audit](wince-boot-audit.md): 84 of 84 discs, every GDI image of the library, with the same results as the
  delivered module.
- With the switch off nothing changes. The delivered module rebuilds byte for byte (85,368 bytes,
  `a49a317717eefc99...`), and so does the accepted recipe (payload `7e55f6b36ce49ab0...`). The other 66 accepted and
  delivered recipes run the same commands as before.

A finding that is older than this change: in every build of this loader, eight branches of the *foreground* card
reader enter their target four bytes too late (`tools/check_retail_calls.py`). K-UI never picks that reader for a
Windows CE game, so nothing runs it. The CD music makefile has the repair, `-Wa,--renesas`.

## On the console

Replace `KUI/apps/games/ce-boot.kui`, keep the old file, and leave CD music Off.

1. Sega Rally 2 (US), as in the run that led to this: a race or two, then the report page. REPAIRED must be 0. Compare
   CRC, OVERRUNS and the reads' times with the old page.
2. A game with long films: Super Producers or Resident Evil 2.
3. A game that reads into video memory: Virtua Cop 2 or KISS Psycho Circus.

**Pass:** no new stop, pause or damaged picture or sound against the delivered module. If a game stops, the page names
the reason; put the old file back.
