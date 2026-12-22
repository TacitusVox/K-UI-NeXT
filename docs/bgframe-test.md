<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Frame-cost row on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-FrameCost-DOA2-21DEC2026-1651CST-8d26082d18b4.zip`, 137,967 bytes, sha256
`6db65c9396a82bb214b1c3fb4d06bfc4c3c257314010577b8168958dd24ec786`. Two console launches of Dead or Alive 2, each with a phone clip.
Console: not yet run.

## Why

The wide tail trial ([bgwide-result.md](bgwide-result.md)) passed its read-time rule: `END` per read 2,562 to
176 ticks, wait per sector 1,791.4 to 1,620.6 µs. The owner saw it "substantially worse": "WAY more lag at
the starts and ends of fights" and "lag at the title screen where there wasn't before". The pages measured
only read time, not what each GD call costs the game's frames. A call holds the game: the wide rule lets a
call wait up to 30 blocks (about 10 ms) where it waited 20 (6.6 ms).

The owner chose "Add the frame row, two launches": one page row on both builds (calls that crossed a
vertical blank, longest call, calls over 8 ms), each run once with a K.O.-to-GET READY clip. Agreed rule from
here on: any change that alters how long a call holds the game is judged by this row, and by a clip on the
change and on its baseline.

## The row [code; host]

`KUI_BG_FRAME` (source `3140e3a8`) in `src/experimental/bgtime/bg_bound.c` and `bg_time.c`, on only in
`Makefile.native-standalone-bgframe-test`. Measuring only: no reader behaviour changes.

- The read-boundary timeline's `RS` row gives way to `FR VBX OVER4 OVER8 MAXC`, counted over every GD
  call (`kui_retail_async_call` to `kui_retail_async_after`), followed read or not:
  - `VBX`: calls during which a vertical blank passed: the scanline counter (`SPG_STATUS` bits 0–9,
    `0xa05f810c`) read at the call's end is below the one read at its start, or the call outlasted 13,000
    ticks (16.64 ms; a 60 Hz frame is 16.68 ms). The counter wraps at the frame's start, not at the
    vertical-blank interrupt's line; for a call of a given length the chance of crossing either is the same,
    so the comparison holds. 60 Hz only (DOA2 runs NTSC).
  - `OVER4`, `OVER8`: calls longer than 3,125 and 6,250 ticks (4 ms and 8 ms).
  - `MAXC`: the longest call, in ticks.
- The start scanline lives in the timer's spare word (`vector400` word 7, unused until now).
- As with the END split, a restart is `FETCH` time and lost blocks are not counted; the six states still
  sum to `TOTAL`. `#error` with `KUI_BG_ENDS` (they share the row's words).
- `retail_resident.c` labels the row; `tools/check_bgtime_report.py --frame` checks the linked report.

The recipe builds the baseline (`KUI_BG_TAIL_WIDE=0`, folder `control`) or the wide trial
(`KUI_BG_TAIL_WIDE=1`, folder `wide`), whose one behaviour change is `a7962594`'s, unchanged.

- Source: `3140e3a8` (the row, its recipe and the checker) and `8d26082d` (its host test, in the recipe's
  gates). Built from a clean checkout of `8d26082d`:
  `make -f Makefile.native-standalone-bgframe-test KUI_BG_TAIL_WIDE=0 BUILD_ID=3140e3a8583f bgframe-gates` and
  `KUI_BG_TAIL_WIDE=1 BUILD_ID=8d26082d18b4`. The two IDs only tell the pages apart.
- Package evidence: [evidence/bgframe-test/](evidence/bgframe-test/).

| Folder | Build | Bytes | Payload | CRC32 | What |
|---|---|---|---|---|---|
| `1-BASELINE` | `3140e3a8583f` | 74,416 | 74,352 | `13ee63de` | the timeline with the frame row; the reader of the END split run |
| `2-WIDE` | `8d26082d18b4` | 74,440 | 74,376 | `33a2bfec` | the same with `KUI_BG_TAIL_WIDE=1` |
| `RELEASE-COPY` | `5032d31d211d` | | 72,784 | `c3e5a00e` | the release's file, for putting back |

## How it fits [host]

- Baseline: `__retail_resident_bss_end` `0x8c007e80` against `0x8c007ea0`. Wide: `0x8c007ea0`, exactly at the
  limit. Stack: worst 240 of the 240 allowed on both.
- Off builds [host]: from the same clean checkout, all of these rebuild byte for byte: the run reader pair
  (`553b2b0b…`, `943d3b5d…`), the timer pair (`0698b83e…`, `ecfc49a2…`), the read-pattern diagnostic
  (`c76fff80…`), the phase breakdown (`7db2078c…`), the read-boundary timeline (`51773d82…`), the tail trial
  (`96757f0e…`), the END split (`a64ece55…`) and the wide trial (`47815fd6…`).

## Checks [host]

- `tests/test_bg_frame.c` (ASan and UBSan): a scripted timer and scanline. Short calls, a wrap, exactly
  4 ms and 8 ms (not counted) and one tick more (counted), a 13,000-tick call without a wrap (not counted)
  and 13,001 (counted), a wrap in a long call (counted once), a call while a read is followed (counted the
  same; the timeline still follows the read), and a timer wrap. PASS.
- `bgframe-gates` on both builds: stack, `runtime_package.py verify`, the linked report check with
  `--frame`, the timer and timeline host tests, and on the wide build the wide rule's host test (280 cases,
  184,546 checks). PASS.
- ZIP unpacked fresh: `sha256sum -c` OK; `runtime_package.py verify` OK on both modules.
- K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.

## Rules, written before the run

Two launches, same K-UI, same settings, three Arcade fights each, the same character. Each launch films
fight 1's K.O. to fight 2's GET READY with no button presses (1080p, 60 fps phone).

Each page counts only if:
- `TCR` is 2; `SECT` ≥ 5,000; `SD CRC` + `SD TOK` ≤ 2;
- the six states sum to `TOTAL` exactly; `TOTAL` is within 10% of `WAIT`; `RD N` ≥ 100;
- `OVER8` ≤ `OVER4`; `MAXC` > 3,125 exactly when `OVER4` > 0, and > 6,250 exactly when `OVER8` > 0;
- `OVER4` × 3,126 ≤ `CALL`.

Noted, not pass or fail: the baseline's `WAIT` / `SECT` against 1,399.5 ticks (the END split run), and the
wide page's `END` / `RD N` against 176 ticks (the wide run).

Per 1,000 sectors (count × 1,000 / `SECT`), wide against baseline:

| Result | Rule |
|---|---|
| **ROW SEES IT** | wide `OVER8` per 1,000 sectors ≥ 2 × the baseline's **and** wide `OVER8` − baseline `OVER8` ≥ 20; **or** wide `VBX` per 1,000 sectors ≥ 1.25 × the baseline's |
| **ROW MISSES IT** | neither |

Also reported: `OVER4` per 1,000 sectors, `MAXC` in ms, and `CALL` / `SECT`.

The clips [host, on the owner's video]: each frame against the one before it, in grey at 480×270, mean
absolute difference. A held frame is one below a threshold set from the baseline clip's histogram (the
valley between still and moving frames) and used unchanged on the wide clip. A hitch is a run of 1 to 30
held frames with moving frames on both sides; longer runs are counted apart as still scenes. Reported: both
clips' hitch counts and the frames held in them. The clips agree with the owner if the wide clip has at least
1.5 × the baseline's hitches and at least 5 more. The record says whether the row and the clips agree.

If the row misses it and the clips show it, the lag comes from something the row does not measure. The
first candidate is interrupt time, never measured on this reader; the next step is asked first.

## Not folded in

A separate review suggested also measuring time in calls per frame, sectors read while the game draws
against while it spins, and isolating the fight intros from loading-screen totals. The wide build sits
exactly at the resident limit, so the row has no room for more words. The clip covers a fight intro; the
page totals still cover the whole session.

## Not checked

- One launch each.
- Interrupt time (the reader's work in the GD interrupt), which also takes from the game's frames.
- The video threshold is set from the baseline clip, not fixed in advance.
