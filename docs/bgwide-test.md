<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Wide tail trial on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-ReadWide-DOA2-21DEC2026-1602CST-bebd015399bc.zip`, 92,296 bytes, sha256
`0ffbb1f1e7b9edcef64c47acb6a4c170efe0a933fd41265c18f2b65621ab4f9f`. One console launch of Dead or Alive 2
on the END split build with one behaviour change. Console: run once on 21 December 2026, the page
CONFIRMED by its rule but the owner saw it "substantially worse"; result in [bgwide-result.md](bgwide-result.md).

## Why

The END split ([bgends-result.md](bgends-result.md)) put 99% of END in reads the interrupt finished:
- 497 of 868 reads;
- the last 6.8 blocks on average taken after the game's last GD call;
- each read then pending 5.67 ms until the game's next call (2.82 s of the 43.91 s wait).

The first tail trial ([bgtail-result.md](bgtail-result.md)) acted only when a call started with at most
four sectors left, about 18 blocks. The last call before such a read's end starts with about 27. The
owner chose to build the wider rule ("Build the wider tail trial").

The change is in shared code (`retail_async.c`), so it would apply to every Background game. Confirming it
on one or two other Background games needs extra launches, and will be asked first.

## The change [code; host]

`KUI_BG_TAIL_WIDE` (source `a7962594`), on only in `Makefile.native-standalone-bgwide-test`:

- In `kui_retail_async_call`, after the usual wait is set (`target − since`, or 0), an EXEC or CHECK
  checks the cursor's run: the card blocks still needed in the current extent, which is the whole rest
  of a read that does not span extents. If the run is more than the call's wait and at most 10 more
  (`TAIL_EXTRA`), the call waits for the whole run.
- In `deliver`, a call's block cap becomes the larger of that wait and the target. So a call waits at
  most 30 blocks (35 for the eager launch), about 10 ms, where it waited at most 20.
- A read that spans extents can leave the call short of the read's end, never past the cap.
- To fit the resident, the trial does not keep the `waits` counter. No row of its page shows it.
- `#error` unless the reader is the native hybrid one without CE, the run reader, the first tail rule or
  the DMA stream.
- With `KUI_BG_TAIL_WIDE` off, the source compiles to the same bytes (below).

The page is the END split's (`EN IRQN IRQT LEFT CALLS` in the second place), read the same way.

- Source: `a7962594` (the change and its recipe) and `bebd0153` (its host test, in the recipe's gates).
  Built from a clean checkout of `bebd0153`:
  `make -f Makefile.native-standalone-bgwide-test BUILD_ID=bebd015399bc bgwide-gates`.
- Package evidence: [evidence/bgwide-test/](evidence/bgwide-test/).

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-WIDE` | `bebd015399bc` | 74,364 | `5791b286` | the END split build (`fee62d97fd11`) with `KUI_BG_TAIL_WIDE=1` |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

No new control. The baseline is the END split run of the same day, the same build without the change, on
the same K-UI and settings.

## How it fits [host]

- `__retail_resident_bss_end` `0x8c007e84` against `0x8c007ea0`. Stack: worst 240 of the 240 allowed.
- The first version kept the `waits` counter and was 4 bytes over. It was not delivered.
- Off builds [host]: from the same clean checkout, all of these rebuild byte for byte:
  - the run reader pair (`553b2b0b…`, `943d3b5d…`);
  - the timer pair (`0698b83e…`, `ecfc49a2…`);
  - the read-pattern diagnostic (`c76fff80…`);
  - the phase breakdown (`7db2078c…`);
  - the read-boundary timeline (`51773d82…`);
  - the tail trial (`96757f0e…`);
  - the END split (`a64ece55…`).

## Checks [host]

- `tests/test_retail_async_native_wide.c` (ASan and UBSan) runs the real native hybrid reader on the
  SCI/card/DMA model from `test_retail_async.c`. It has 280 cases: image kind, target 20 or 25, 2048- or
  2352-byte sectors, EXEC or CHECK.
  - It covers calls whose own wait is 0 (the interrupts already delivered the target) and calls right
    after another (wait = the target), with 0 to 11 blocks needed past that wait.
  - At 1 to 10, the call takes exactly the rest and reports the read done.
  - At 0 or 11, the call is as before.
  - On scattered 48-block extents, no call takes more than the target plus 10.
  - Every read's bytes match the reference image. PASS (184,546 checks).
  - Built without `KUI_BG_TAIL_WIDE`, the same test fails at its first case.
- The native hybrid suite and the reader suite (`build/test-retail-async`), switch off: PASS.
- The END split's gates (`bgends-gates`: stack, `runtime_package.py verify`, the linked report check with
  `--ends`, 24 cases, and the three host tests): PASS.
- ZIP unpacked fresh: `sha256sum -c` OK; `runtime_package.py verify` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.

## Rules, written before the run

One launch: three Arcade fights. The page counts only if the END split's checks hold:
- `TCR` is 2;
- `SECT` ≥ 5,000;
- `SD CRC` + `SD TOK` ≤ 2;
- the six states sum to `TOTAL` exactly;
- `TOTAL` is within 10% of `WAIT`;
- `RD N` ≥ 100;
- `IRQN` ≤ `RD N`;
- `IRQT` ≤ `END`.

Baseline (`fee62d97fd11`, [bgends-result.md](bgends-result.md)):
- `END` / `RD N` = 2,224,019 / 868 = 2,562 ticks;
- `IRQN` / `RD N` = 57.3%;
- `WAIT` / `SECT` = 34,307,977 / 24,514 = 1,399.5 ticks (1,791.4 µs);
- `CALL` / `SECT` = 854.1 ticks.

Wait per sector over five runs on this reader: 1,765.0 to 1,791.4 µs, a spread of 1.5%.

| Result | Rule |
|---|---|
| **CONFIRMED** | `END` / `RD N` ≤ 1,281 ticks (half) **and** `WAIT` / `SECT` ≤ 1,357 ticks (1,737 µs, below every earlier run) |
| **REFUTED** | `END` / `RD N` > 1,281 ticks |
| **NO GAIN** | `END` / `RD N` ≤ 1,281 ticks but `WAIT` / `SECT` > 1,357 ticks: the time went elsewhere. The record names the part that grew. |

Also reported, not pass or fail:
- `IRQN` / `RD N`;
- `IRQT` / `IRQN` and `LEFT` / `IRQN`, for the reads still finished by the interrupt;
- `CALL` / `SECT` against 854.1 ticks;
- any stutter the owner notices.

A CONFIRMED result on DOA2 is not yet general. Confirming it on one or two other Background games is the
next step, asked first.

## Not checked

- One launch.
- Gameplay cost: a call can now hold the game for up to about 10 ms (was 6.6 ms), near a read's end. DOA2
  reads during loading. A game that streams while playing could drop a frame. That is not measured here.
