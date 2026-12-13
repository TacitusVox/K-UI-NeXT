<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The pd 1.07 nesting check, 13 December 2026 (evidence)

For [`docs/cdda-early-sdk-pd107-spec.md`](../../cdda-early-sdk-pd107-spec.md),
section 1, condition 1 ("Condition 1, checked 12 December"). A static read
on the host. No source change, no build, nothing run on a console. No
emulator: the model in `nest107.py` follows a few straight lines of SH-4
code with constant registers, nothing more.

The question: does any of the ten pd 1.07 programs select syInt's nesting
mode before its heap call, as CART and Super Speed Racing do
([CART spec 2.2](../../cdda-early-sdk-cart-spec.md))? If one does, both stub
templates name the nesting handler when the stage checks them, and the
stage refuses it unless the matching install routine is admitted
(`native_sdk_sci_family.inc:160-176`, `:235-238`).

Tags: [program] read in the owner's programs; [code] this repository's
source; [count] a host count; [inference].

## Inputs

- The owner's 426 programs, the CD-audio bundle of 20 November, read in
  place from a scratch folder, through `../cdda-early-sdk-2026-12-12/shlib.py`
  (`corpus()`), with `python3 -I`. Sizes and SHA-256 values in
  `docs/evidence/cd-audio-corpus-2026-11-20/games.json`. Original-backed.
- The pd 1.07 study's stored outputs: `sci107.json` (stub, unrolled
  initializer) and `heap101.json` (heap call sites, start order).
- Fingerprints read from `src/core/native_sdk_sci_family.inc` at this
  commit's parent (`early_install`, `early_nesting`), and syInt 1.05's
  install window SHA-256 from the CART spec (3.1).
- Nothing of the programs is stored here: ids, addresses, literal values,
  opcodes of single words (two pad words), counts and hashes.

## Files

| File | What it does |
|---|---|
| `nest107.py` | For each of the ten: (a) the install routine (a `MOV.L #0x80000000` then `CMP/EQ Rm,R4`), its shape, its 0x84-byte window, its role loads, its two arms on the register model; (b) its caller and where R4 and R5 come from, the mode cell's file value, every store to it that a PC-relative literal reaches (the cell or a base up to 60 bytes below it), the start-up's clear and copy loops; the mode routine's shape anywhere; (c) the calls of the mode routine and of the routine holding the heap call, and their order where one routine holds both |
| `rerun.sh` | Reruns it and compares with `outputs/`: `sh rerun.sh BUNDLE OUT` (about 1.5 minutes) |
| `outputs/nest107.json`, `outputs/nest107.txt` | The answers |

A second run reproduced both outputs byte for byte.

| File | SHA-256 |
|---|---|
| `nest107.json` | `278cfc462ec7200fa053e2072a3ad030f2258da7d36be30c0dbed2217e88b348` |
| `nest107.txt` | `566827df92a08d2ad8bc834d598943231eb983968a38f51542c1a441f8e8697d` |

## Results

### syInt 1.02/1.03's install routine: one shape, a third permutation

[count, program]
- **One routine in all ten**, 870 (syInt 1.02) included. Over its bytes
  from its start to the unrolled initializer, literal pools zeroed, one
  SHA-256 (`0571f98d…`); Monaco GP RS2 (753) differs only in two pad
  halfwords (`0000` for `FFFF`, at +0xFA and +0x14E).
- **It is 0x182 bytes before the unrolled initializer** (the reviewed and
  1.05 routines are 0x15A before theirs). The initializer is inline in it,
  after the three stub copies (each followed by a call and a cache
  write-back loop).
- **Its first 0x84 bytes have one SHA-256 in all ten**, at different
  places, so they hold no address:
  `8cfeaac60a0036998636d905bfb0abd98c71dd1050de493bdc1cb2b746af4b61`.
  Neither the reviewed window (`early_install`, `84c30a9f…`) nor syInt
  1.05's (`98e0abcc…`) occurs anywhere in the ten.
- **Its role loads** (offset from its start, register, what the literal
  names), the same in all ten:

  | Offset | Register | Role |
  |---|---|---|
  | +0x1A | R3 | `FF00001C` (CCR) |
  | +0x20 | R7 | INTEVT template + 0x30 |
  | +0x26 | R3 | `0x80000000` (the mode compared with R4) |
  | +0x2E | R4 | the nesting handler (common + 0x14C) |
  | +0x30, +0x42 | R0 | EXPEVT template + 0x30 |
  | +0x36, +0x44 | R2 | event + 4 |
  | +0x38, +0x4C | R3 | event − 4 (the saved-SP word) |
  | +0x40 | R4 | the plain handler (common) |

  The reviewed routine's four roles are at +0x1E (R7), +0x2E (R0), +0x30
  (R4 nesting) and +0x42 (R4 plain); syInt 1.05's nine are in the CART
  spec (2.4). 1.02/1.03 has the reviewed routine's register choices, but
  one more instruction in its head (`STS.L PR,@-R15`, it makes calls) and
  another order in its arms, so every offset moves.
- **Its two arms store what the reviewed arms store**: nesting (R4 =
  `0x80000000`): both template words ← the nesting handler, event + 4 ← 0,
  event − 4 ← R5; plain: both ← the plain handler, event + 4 ← 0,
  event − 4 ← 0.
- **The nesting handler passes the reviewed fingerprint** with its event
  word in all ten (`early_nesting`, hole +0x17C).

### Who selects the mode, and when

In each program one routine (syHwInit's place) calls the install routine
with R4 = @mode cell and R5 = @stack-top cell. Each mode cell holds 0 in the
file, no start-up clear or copy loop covers it, and the install's caller is
called once, from the routine that makes the heap call, before that call
(as the study's static start order also has it) [count].

| Program | Install | Mode cell | Mode routine (store) | Its call, before the heap routine | Heap call | Nesting before the heap call |
|---|---|---|---|---|---|---|
| 1107 Seventh Cross | `8C13D198` | `8C0DCBB8` | `8C107630` (`8C107636`) | thunk `8C0B7E40` called at `8C01040E`; start routine `8C0101E0` at `8C010468` on every path [program] | `8C010228` | **yes** |
| 1315 Tetris 4D | `8C092920` | `8C032784` | `8C03A630` (`8C03A636`) | `8C0104A4`, then `8C010A40` at `8C0104AE`, no branch between | `8C010A7E` | **yes** |
| 502 Godzilla Generations | `8C0E9A38` | `8C0C9980` | `8C0E7FF4` (`8C0E7FFA`) | dispatcher `8C035F70` called with R4 = 0 at `8C010390`, which jumps to the mode routine (`8C035F80`); start routine `8C0101E0` at `8C0103CA` on every path [program] | `8C01021E` (through the wrapper `8C0355A0`) | **yes** |
| 583 Incoming | `8C0B466C` | `8C0A71BC` | none: no store reaches the cell; the one literal naming it is the install caller's (`8C061F70`); no mode-routine shape in the program | | `8C060408` | **no** (plain) |
| 753 Monaco GP RS2 | `8C182594` | `8C155AD4` | `8C16C7AC` (`8C16C7B2`) | in `8C0F2FB0` at `8C0F2FE2`, when the word `8C159358` is not 0 (file: 1); then `8C0F47AC` (JSR @R10 at `8C0F3054` or `8C0F308C`), which calls syHwInit at `8C0F47F6` and makes the heap call only when the same word is not 0; its one store (`8C0F30B6`) clears it afterwards [program] | `8C0F481C` | **yes**, whenever the heap call runs |
| 868 PenPen TriIcelon | `8C0CF124` | `8C0947AC` | `8C096700` (`8C096706`) | `8C0174FC`; then `8C09A1A4`; the start routine at `8C017522` only when that returns 0 or 3 | `8C01021E` | **yes** |
| 869 PenPen trial | `8C0CE258` | `8C093924` | `8C095860` (`8C095866`) | `8C0174FC`; start routine at `8C017522`, as 868 | `8C01021E` | **yes** |
| 870 PenPen TriIcelon (1.02) | `8C0C319C` | `8C089CF4` | `8C08ADB4` (`8C08ADBA`) | `8C017586`; start routine at `8C0175AC`, as 868 | `8C01021A` | **yes** |
| 940 Puyo Puyo 4 | `8C1233E0` | `8C0B0400` | `8C111470` (`8C111476`) | `8C01032C`, then `8C0101E0` at `8C010338`, no branch between | `8C01021E` | **yes** |
| 941 Puyo Puyo 4 | `8C195E2C` | `8C109038` | `8C182230` (`8C182236`) | `8C01034E`, then `8C0101E0` at `8C01035A`, no branch between | `8C01021E` | **yes** |

The mode routine has CART's (`8C08F498`) seven instructions in another
order: it stores `0x80000000` into the mode cell and a stack top into the
stack-top cell, and returns. The stack tops it stores: 1107 `8C772CD0`,
1315 `8C18EA10`, 502 `8C36BBCC`, 753 `8C464D20`, 868 `8C1A7158`, 869
`8C1A62B8`, 870 `8C19BA70`, 940 `8C2AFAF0`, 941 `8C343750` [count].

So **9 of the 10 select the nesting mode before their heap call**,
including all three PenPen discs; Incoming keeps the plain mode
[count, program].

### What it means for round 2

[code, inference]
- At the heap call the stage would find both live templates naming the
  nesting handler in nine programs. `early_nesting_common()` looks for the
  reviewed routine 0x15A before the initializer; with the CART fix, for
  syInt 1.05's routine before the loop initializer. Neither matches
  1.02/1.03's routine, so `early_family()` gives −1: page 10, detail 7,
  as CART did.
- So round 2 as specified would open none of its three PenPen discs. It
  needs the CART fix's routine rule extended to the unrolled initializer:
  the window 0x182 before it, the fingerprint above (0x84 bytes, no
  hole), and the role table above. Each initializer shape accepts only
  its own routine, as the CART fix has it for the other two.
- The arms store the same words as the reviewed ones and the nesting
  handler is the reviewed one, so the change is the routine's place,
  fingerprint and roles. Nothing else about the nesting handler is new.
- Incoming (round 3) takes the plain handler and does not need the rule.

## Not established

- Static only. Nothing was executed; the register model covers straight
  lines of constant loads, moves and stores.
- Stores through computed addresses (other than a PC-relative literal of
  the cell or of a base up to 60 bytes below it) are not searched. One
  could change a mode cell unseen.
- Godzilla's dispatcher argument, Monaco's flag path and Seventh Cross's
  thunk were read by hand; the other six by the script.
- Whether each start-up reaches its heap call on a console, and with
  which of its branches (868 to 870 call the start routine only when
  `8C09A1A4`'s result is 0 or 3).
- That the rest of the live table at the heap call equals the file (the
  copies, the handlers, the entries): the F-1 start-order model reached
  none of the ten.
- How deep the reader's callback goes on each game's nesting stack, and
  whether nested interrupts above the SCI level reach it during the
  callback (as for CART).
- Nothing here was built or run on a console.
