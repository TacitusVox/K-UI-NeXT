<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Call-finishes-tail trial on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-ReadTail-DOA2-21DEC2026-1407CST-f8f5f7ff62ad.zip`, 92,265 bytes, sha256
`4ea2a3194ef3bd3b3880f73919173fb042632350c671fcf36594ffef80348e77`. One console launch of Dead or Alive 2
on the read-boundary build with one behaviour change. Console: run once on 21 December 2026, REFUTED,
result in [bgtail-result.md](bgtail-result.md).

## Why

The read-boundary timeline ([bgbound-result.md](bgbound-result.md)) found one target: END, 38.2% of the
non-data wait (2.20 s, 2,985 µs a read). In this reader the interrupt delivers blocks but never reports a
read done; only a GD call does (`report()` runs in `kui_retail_async_call` and `_after`). So a read whose
last block arrives in the interrupt stays pending until the game's next GD call. The owner chose to build
this trial ("Build the call-finishes-tail trial").

The owner's aim: any fix must apply to every Background game, not just DOA2. The change is in shared code
(`retail_async.c`). DOA2 is the test game. Confirming it on one or two other Background games needs extra
launches, and will be asked first.

## The change [code; host]

`KUI_BG_TAIL` (source `a86a8b0e`), on only in `Makefile.native-standalone-bgtail-test`:

- In `kui_retail_async_call`, an EXEC or CHECK that finds the read with at most four sectors left
  (`cursor.count − cursor.done ≤ 4`) waits for the call's whole target (20 blocks, 25 for the eager
  launch). The delivery loop ends when the read completes, and `report()` then marks it done before the
  call returns.
- Four 2352-byte sectors span at most 20 card blocks, so the tail fits within the target. No call waits
  longer than a call already could (20 blocks, about 6.6 ms).
- Otherwise a call waits as before (`target − since`).
- To fit the resident, the tail branch does not keep the `waits` counter. No row of this reader's page
  shows it (`RDR IRQ CALL WAIT` is the run reader's row).
- With `KUI_BG_TAIL` off, the source compiles to the same bytes (below).

The page is the read-boundary build's page: the same six rows, read the same way.

- Source: `a86a8b0e` (the change and its recipe) and `f8f5f7ff` (its host test, in the recipe's gates).
  Built from a clean checkout of `f8f5f7ff`:
  `make -f Makefile.native-standalone-bgtail-test BUILD_ID=f8f5f7ff62ad bgtail-gates`.
- Package evidence: [evidence/bgtail-test/](evidence/bgtail-test/).

| Folder | Build | Payload | CRC32 | What |
|---|---|---|---|---|
| `1-TAIL` | `f8f5f7ff62ad` | 74,364 | `88f39247` | the read-boundary build (`a5d7b9047a5d`) with `KUI_BG_TAIL=1` |
| `RELEASE-COPY` | `5032d31d211d` | 72,784 | `c3e5a00e` | the release's file, for putting back |

No new control. The baseline is the read-boundary run of the same day, the same build without the
change, on the same K-UI and settings.

## How it fits [host]

- `__retail_resident_bss_end` `0x8c007e84` against `0x8c007ea0`. Stack: worst 236 of 304.
- The first version kept the `waits` counter and was 4 bytes over. It was not delivered.
- Off builds [host]: from the same clean checkout, all of these rebuild byte for byte:
  - the run reader pair (`553b2b0b…`, `943d3b5d…`);
  - the timer pair (`0698b83e…`, `ecfc49a2…`);
  - the read-pattern diagnostic (`c76fff80…`);
  - the phase breakdown (`7db2078c…`);
  - the read-boundary timeline (`51773d82…`).

## Checks [host]

- `tests/test_retail_async_native_tail.c` (ASan and UBSan) runs the real native hybrid reader on the
  SCI/card/DMA model from `test_retail_async.c`. It has 60 cases: image kind, target 20 or 25, 2048- or
  2352-byte sectors, 1 to 5 sectors left, EXEC or CHECK.
  - In each case the interrupts alone carry the read to that point, having delivered at least the target
    since the last call, so the old rule would not wait.
  - With at most four sectors left, the call completes and reports the read, taking at most the target
    in blocks.
  - With five left, the call takes at most the one block already arrived and the read stays pending, as
    before.
  - Every read's bytes match the reference image. PASS (42,282 checks).
  - Built without `KUI_BG_TAIL`, the same test fails at the first tail case.
- The native hybrid suite (`build/test-retail-async-native-hybrid`, switch off) PASS. The reader suite
  (`build/test-retail-async`) PASS.
- The timeline's gates (`bgbound-gates`: stack, `runtime_package.py verify`, the linked report check with
  24 cases, both host tests) PASS.
- ZIP unpacked fresh: `sha256sum -c` OK; `runtime_package.py verify` OK.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.
- `config/distribution.json`'s `reader_inputs_sha256` already differed from the tree before this thread's
  test work (checked at `57bbef34^`). This test recipe does not touch the distribution.

## Rules, written before the run

One launch: three Arcade fights. The page counts only if the read-boundary page's checks hold:
- `TCR` is 2;
- `SECT` ≥ 5,000;
- `SD CRC` + `SD TOK` ≤ 2;
- the seven states sum to `TOTAL` exactly;
- `TOTAL` is within 10% of `WAIT`;
- `RD N` ≥ 100.

Baseline (`a5d7b9047a5d`, [bgbound-result.md](bgbound-result.md)):
- `END` / `RD N` = 1,716,306 / 736 = 2,332 ticks (2,985 µs);
- `WAIT` / `SECT` = 30,286,611 / 21,964 = 1,378.9 ticks (1,765.0 µs);
- `CALL` / `SECT` = 837.2 ticks.

Wait per sector on this reader so far: 1,765.0, 1,765.9 and 1,781.5 µs over three runs, a spread of
0.9%.

| Result | Rule |
|---|---|
| **CONFIRMED** | `END` / `RD N` ≤ 1,748 ticks (25% less) **and** `WAIT` / `SECT` ≤ 1,357 ticks (1,737 µs, 1.5% less, beyond the spread) |
| **REFUTED** | `END` / `RD N` > 1,748 ticks: the change did not shorten END, so its cause is not the one inferred |
| **NO GAIN** | `END` / `RD N` ≤ 1,748 ticks but `WAIT` / `SECT` > 1,357 ticks: the time went elsewhere. The record names the part that grew. |

Also reported, not pass or fail: `CALL` / `SECT` against 837.2 ticks (what longer calls cost the game), the
other five parts against the baseline, and any stutter the owner notices.

A CONFIRMED result on DOA2 is not yet general. Confirming it on one or two other Background games is the
next step, asked first.

## Not checked

- One launch: the spread between launches is three runs' worth (0.9%).
- Gameplay cost: a call can hold the game for up to 20 blocks, as before, but now does so more often at
  the end of a read. DOA2 reads during loading. A game that streams while playing could drop a frame. That
  is not measured here.
