# C–L kits, batch 2: soundness review (C, E, J, K, L)

19 December 2026. This review checks the second batch of the outside
C–L kits before any port. It reads each kit's claim against the original
program, classifies its evidence, and compares its mechanism with our
accepted machinery. Batch 1 (D, F, G, H, I) is reviewed and ported
separately.

Tags: [code] read in source, [count] counted by a script here,
[record] from a kit's or our own record, [inference] reasoned, not shown.

## Verdicts

| Kit | Pressing | Verdict | Port |
|---|---|---|---|
| C | Lake Masters Pro (J) 663 | Sound with caveats | Yes, trial reader |
| J | Airforce Delta (J 032, US 033), Deadly Skies (EU 220) | Sound with caveats | Yes, trial reader |
| L | Redline Racer (J) 987 | Sound with caveats | Yes, trial reader |
| E | Hydro Thunder (EU) 571 | Doubtful | No |
| K | Hydro Thunder (US) 573 | Doubtful | No |

None of these five has run on a console. [record]

## How it was checked

- Each kit patch equals `git diff e47ba8ed <kit commit>` for its files:
  C `03257f9f`, E `247d7006`, J `462a757c` (GUI) and `f9f17ea8`
  (reader), K `f87129fa`, L `273f0f60`. [count]
- `e47ba8ed` is not an ancestor of our tree. The patches do not apply
  as they stand; a three-way merge is needed. [count]
- `docs/evidence/cdda-cl-batch2/check_claims.py` reads the original
  programs with `python3 -I` and prints only addresses, values and
  hashes. Its output is `claims.txt` beside it. [count]

## C: Lake Masters Pro, 13 inputs

Claim: the controller layout call passes 13 inputs, not 12. The TX bank
stride is 13 × 1024 (0x3400), not 0x3000.

What the original shows [count]:
- 8C010808 is `jsr @r2` with `mov #0,r4` in the delay slot. 13 is pushed
  as the count.
- The index array 8C064A20 holds 0,1,2,5,7,8,13,14,19,20,6,12,18.
- The 13 inputs are 8C148844 + i × 0x820 and end exactly at TX 8C14F1E4.
- The next object (8C155A04) begins at TX + 0x6820, which is two banks of
  0x3400 plus 32. This supports the 0x3400 stride.
- The start row loads slot 8C0108C8 (8C0A1F3C) into r2 at 8C0107DC and
  calls it at 8C0107E8. No word names the slot.
- The slot has a second D-form decode at 8C010594. That address is a
  literal word (8C0BD7CC) loaded by 8C0104E6, after a `bra`. It is data,
  not a second load, as the kit says.

Mechanism [code]:
- New: 13 inputs are a new layout kind. Our Group E study lists this as
  "no accepted precedent". [record]
- The stride goes through `KUI_NATIVE_TX_STRIDE(inputs)`, which returns
  the old constant for every other count. Shared reader code changes
  shape but should compile to the same bytes without `TOY_LAKE13`; the
  rebuild of our standard, Expendable and CART readers checks that.
- Every new branch is pinned to the one program's size and SHA-256, the
  call address, both arrays and TX.
- Cache record kind 8 (`KIND_LAKE13`). Ours uses 1–7; batch 1's F uses 9.
- Capability bit 14 (`LAKE13`) in KUIXRL01.

Evidence [record]:
- Original-backed host: route census over the 426 originals; the Q6/F-1
  interpreter run on the original program.
- Model: Flycast integer handlers running the linked gate.
- Synthetic: negative and sanitizer fixtures.

Caveats:
1. A new layout kind with no console run. The 13-input controller read is
   the open question. [inference]
2. The heap row's line-7 exception (`i==0x594`) must move into our
   `row_slot_exclusive()`; the kit patched an inline scan that our tree
   no longer has. [code]
3. Its start-row index `LAKE13_ROW=0` clashes with our `MH2_ROW=0`. [code]

## J: Airforce Delta and Deadly Skies, computed layout

Claim: the pd 1.09 layout is computed at run time from a cell in BSS:
RX = arena + 0x112B0, TX = arena + 0x1D2D0.

What the originals show, all three [count]:
- Sizes and SHA-256 match the kit.
- The 17 root words at call − 124 match.
- Literals: r6 = 0x292F0, r12 = the cell, r2 = 0x112B0, r3 = 0x1D2D0.
  The API literal is 8C0B299C (032), 8C0B210C (033), 8C0B5AF0 (220).
- The cell's file value equals the arena. The arena is in BSS and
  32-aligned. RX and TX are 0xC020 apart.
- Start rows are D-form r3 loads of a slot used by no other load, then
  `jsr @r3`. The pools end at 8D000000.
- Our early-SDK study lists the same three pools and calls their layout
  "computed in 3", "a short read". [record]

Mechanism [code]:
- New layout record version 3 (`COMPUTED`). Ours uses 1 and 2. No batch 1
  kit adds a version.
- Bound to the three SHA-256s, with pinned record digests. Live checks
  reread the cell and the offsets and fail closed.
- Publishes KUIXRL02 bit 0 at payload 0x0F0 (a new extension word).
- The repeat path recomputes; no card record is stored.

Evidence [record]: original-backed Q6 interpreter runs on all three
programs; synthetic fixtures for refusals.

Caveats:
1. New record version and a new extension word: an old reader must
   refuse (the kit makes it READER_TOO_OLD). [code]
2. The GUI commit and the reader commit differ only in
   `games_native_cache.inc`, which returns an explicit UNSUPPORTED. The
   reader is built from `f9f17ea8`. [count]
3. No console run. [record]

## L: Redline Racer, late route

Claim: a late-route start row through a small function at 8C097F20.

What the original shows [count]:
- 8C097F20 is `sts.l pr`; `mov.l` slot 8C098000 (8C0D2E14) into r3;
  `jsr @r3`; `lds.l`; `rts`; `mov #1,r0`.
- The slot has one D-load and no naming word.
- The pool (8C221FA0 + DDE060) comes from the caller. Our early-SDK
  study and F-1 pool table list the same pool and the late order. [record]

Mechanism [code]: extends the accepted late-route table (bit 25) and the
accepted pd 1.09 driver (bit 29) to one title. Capability bit 11
(`REDLINE`). No layout selector, record kind or version is added.

Evidence [record]: original-backed model (with a modelled video
interrupt to reach the first drive call), Flycast handlers for the front
page, synthetic fixtures.

Caveats:
1. Bit 11 is family 23's exit-rule position. Our admission masks bits
   above `KUI_NATIVE_EXIT_RULE_KUI_BITS` (0x7FF), so bit 11 is not read
   as family 23. A later widening of that mask must keep this. [code]
2. Late route plus pd 1.09 together has not run on a console. [record]

## E: Hydro Thunder EU, sound memory read

Claim: the PAL disc's request 17 (117 sectors of `WRAP.KAT` into
00830040, sound memory) can be served by DMA within a bounded span.

What the originals show [count]:
- AUDIO64.DRV (PAL and US) loads 0x30040 and stores it at 0xB408.
- The program sizes the sound heap as 0x1F4000 − (base + 0x5F800000), so
  the span [00830040, 009F4000) is grounded in the original.

Mechanism [code]:
- E is our own sound-memory read (reader `75d195c74fd5`) with its write
  path unchanged, narrowed: one program (SHA, size, family, lock, calls,
  pool), the span above, DMA only (no PIO).
- It also restores two counters in `retail_gd.c` and compacts the RAM
  window check in `vmu_native_background_resident.c`.

Comparison with our fix `75d195c74fd5` [record]:
- E is narrower: one program, one bounded span, DMA only.
- Ours is broader: any listed program, PIO allowed.
- Neither has a console pass. Ours has one console failure: both
  Roadsters passed the bootstrap, then hard rebooted near the main menu
  with no stop page (15 December 2026, shelved, not diagnosed).
- Leads for that failure (the copy runs with interrupts masked; the
  sound-bus wait) apply equally to E's path. E does not address them.
  [inference]
  *Corrected 25 December 2026:* Roadsters' failure belongs to a reader that
  writes sound memory itself. The new fix does not do that, so the failure
  does not carry over to Hydro Thunder
  ([study](cdda-sound-memory-games-study.md)).

Evidence [record]: the static facts are original-backed. The sound
transfer is synthetic: modelled bytes through a bound model. No run
plays sound or covers the G2 bus timing.

Verdict: doubtful. The only console run of this write path failed
without a diagnosis. Porting it now spends a console round on a known
open failure. Diagnose Roadsters first (STREAM.TXT from one launch of
each, per `docs/shelved.md`); then E is the natural narrow form.

*Corrected 25 December 2026:* Roadsters need not be diagnosed first. Hydro
Thunder (Europe) goes first, with the new fix
([study](cdda-sound-memory-games-study.md)).

## K: Hydro Thunder US

Two halves.

Admission half, what the original shows [count]:
- Start row: slot 8C0A89E0 (8C1D9E04) loaded into r3 at 8C0A8970, called
  at 8C0A897C. One D-load, no naming word.
- The R5 root: `jsr @r3` with `mov #0,r5` at 8C0A8A78, then the layout
  call at 8C0A8A82 with r2 = 8C0AB914, r5 = 8C2A19D0, r6 = 8C2AD9F0,
  `mov #0,r4`. This matches our accepted after-R5 rule.
- The kit's interpreter run reaches the game's first allocation. [record]

Sound half: the same write path as E, for the US program. [code]

Verdict: doubtful. The admission half is sound, but the US disc also
reads `WRAP.KAT` into 00830040 (the kit's own model), so the game cannot
play without the sound path, which carries E's open failure. [inference]

## What to port and where it meets batch 1

Ported: C, J, L as trial readers, each routed by exact program and reader
pins, with no fallback. E and K are not ported.

Values each kit adds, against R14 = 7, D9 = 5, D11 = 6 and batch 1's
D10 = 8 [code]:
- C: cache record kind 8; start-row index; capability bit 14. No layout
  rule selector.
- J: layout record version 3; KUIXRL02 bit 0. No layout rule selector.
- L: capability bit 11 only.
- None reuses 7 or 8, and none is a layout rule selector.

## Not done

- No console runs. All five verdicts stand on host evidence only.
- The kits' own Flycast and Q6 runs were not rerun here; their logs are
  attributed to the kit, not to this review.
