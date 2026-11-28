# Test 90: CD music in the Background reader, part 7: the chip's timers measured

Status: in preparation; not packaged, not delivered, not console-run. Build `f13c0f253116`. A test module in the place of the installed New reader,
like Tests 79 to 89, not an accepted component.

At the owner's word of 28 November 2026, after Test 89's console round:
"Go for it. Make that build for me" (a read-only look at the sound chip's
timers, to say whether one can keep time for AUDIO64, step 4 of
`universal-loader-roadmap.md`).

## Baseline

Test 89 (`cdda-background-test-89.md`, build `d4d5871818df`, SHA-256
`8c699161...696e`), run on the console on 28 November 2026 in eight
games. The recipe is Test 89's, switch for switch. One behaviour change
of this line's, read only, and a label; and, at the owner's word, Main's
automatic VGA fix merged in (The merge).

## Why

Test 89's report read the chip's timers B and C once in each look at a
ring that runs (Console result, 5). In every game both changed; timer C's
byte in every bit (all but the top one in ChuChu Rocket's); timer B's in
every bit under MANATEE 2 and in POD SpeedZone, but under KOF's and
Tetsuman's MANATEE 1 only in some bits (1F, D4, 2B), in patterns a count
read at random does not make. Every first read of both was 00.

No MANATEE build writes B or C. Run on `tools/manatee_read.py`'s model,
each of the 27 builds writes timer A alone, its reload of D4 (44 frames),
in its start-up and in every timer interrupt, and enables its interrupt;
it writes neither B nor C, nor their prescale
(`docs/evidence/cdda-background-test-90/timer-writes.log`). So B and C
count at their power-on prescale, if they run, unless a game's commands,
which the model does not run, or the game's own code write them. What
moved B in some bits only under KOF and Tetsuman is one of those two.

AUDIO64 keeps no count of the chip's time: a ring under it needs a clock
of its own, and TMU0 runs 2,500 parts in a million slow against the chip.
A timer of the chip's that counts by itself, at a known rate, read from
the processor's side, would be the chip's own time. Whether one does, and
at what rate, is what a look at the timers' successive values says.

## The change

| Commit | What it does |
|---|---|
| `4344b157` | **The chip's timers A, B and C measured, read only.** A look at a ring that runs reads the three timers' words (0xa0702890, +4, +8: the prescale in bits 8 to 10, the count in bits 0 to 7) behind the clock's own reads, where Test 89 read B and C, and again behind its fill; TMU0 is read at once behind each. A pair of reads no more than 4,000 ticks apart (a count of 44.1 kHz turns over in 4,535) is the count's steps in a known time. Each timer's steps (the late count less the early, modulo 256) and ticks are summed until the ticks reach 983,040 (1.26 s of TMU0). The first look that read all six keeps its early words and two of its late bytes. Nothing is written to the chip, and nothing reads what is read but the report |
| `f13c0f25` | The sounding build is `retail-toy-test-90.kui`, and its report says TEST 90 |
| `dec1a529` | Tests and the report tool only, from review (Verification) |
| `43d9c8be` | **Main merged** (31279870, the automatic VGA fix): the module is built here, `43d9c8be4c02` |

The study is compiled only where the ring is ADPCM (the delivered build
and Test 86's ways): the way with samples in a place of the table's had
96 bytes of the worker left and the study takes 192. That way reads no
timer.

The worker has 64 bytes left (Test 89: 256).

### The merge

The owner, 28 November 2026, while Test 90 was being verified: "please
merge the current main with this new test build. Chat and I added some
VGA compatibility, since some of the games we tested weren't working on
VGA (I got a new old TV)". Main had moved from `3f757bc2` to `31279870`:
the automatic VGA fix (`automatic-vga.md`) in the boot stage of the
production and native test readers, and a check in this suite's makefile
that a Toy/CD music build carries the VGA handoff before it is
delivered (`tools/check_native_test_vga.py`). The merge's one conflict
was the reader inputs' fingerprint, recomputed.

With a VGA cable connected, the stage applies a fix in RAM to the 64
boot programs of its catalog, KOF Dream Match 1999 (US, `T3101N`) among
them; it reads the cable's pins itself, so no K-UI change is needed for
it. Built with Test 90's label, the merged module differs from the
module of `f13c0f25` in its stage alone: the worker, the auxiliary, both
low residents and the VMU profile are the same bytes (Verification). The
module grows by 23,624 bytes, the stage's catalog.

This is a second change beside the study, in the stage, not in the music
or the study: a console result is read against Test 89 for the study,
and for the VGA fix against Main's own record of it.

## What the study can and cannot say

- A timer that counts by itself at 44,100 / 2^n steps is told by its
  rate, and its word's prescale bits say whether the rate is the one the
  word names. The rate is by TMU0; by the chip's clock it is 0.25% less
  (Tests 87 to 89).
- Timer A is the driver's own: MANATEE reloads it every 44 frames. Its
  steps modulo 256 count 212 more at each reload, so its sum runs over
  what any count could make (the report caps it at FFFF): that A is read
  as it runs. Its rate is not measured.
- A timer that something writes as it runs (B under MANATEE 1, if Test
  89's patterns say so) gives a sum that matches no 44,100 / 2^n, or
  steps of 0.
- The pairs lie within one look, a millisecond or so apart, so a timer
  at its slowest prescale (344.5 Hz, a step in 2.9 ms) steps in one pair
  in two or three: its sum is a count of a few hundred, good to some 5%.

## The report

STREAM.TXT is Test 83's format. The saved report says TEST 90. The rows
are Test 89's, but:

| Row | What changed |
|---|---|
| `CD T F0 F1 RA RB RC` | New, in the place of Test 89's `CD W BL AH CU TB`: its question is answered (KOF's stream ends at blocks with bytes lost inside a run). F0: the first look's early words of timer A and B (<<16). F1: C's early word, and the low bytes of C's and B's late words <<16 and <<24. RA, RB, RC: each timer's steps over its pairs, and <<16 their TMU0 ticks over 16; 16 bits each, FFFF for more |

A report holds 587 bytes of text with nothing counted and 1,007 of 1,012
at its widest. `python3 -I tools/toy_cdda_report.py STREAM.TXT` spells the
row out: each timer's first word with its prescale and count, its steps a
second by TMU0 and by the chip's clock, beside the nearest 44,100 / 2^n.

## Console test

One launch a game, about two minutes where the game plays CD music
without a break, the report saved while music plays. The study needs some
20 to 30 s of a ring that runs. Background loading On - New (X), CD music
Off, Virtual VMU Off, a new blank STREAM.TXT, K-UI `aaaba0ea3640` or
`53a33ec708ab`. Mr. Driller (MANATEE 2), KOF Dream Match 1999 (MANATEE 1),
ChuChu Rocket, Tetsuman Menkyokaiden.

Questions:

1. Does timer C count by itself, and at the rate its prescale bits name?
2. Timer B: the same, under MANATEE 2; under MANATEE 1, is it written as
   it runs?
3. Why every first read was 00: do the first look's early and late words
   say?
4. Is everything else as under Test 89?

| Outcome | What it says |
|---|---|
| RC at 44,100 / 2^n with n its prescale bits, in both families | Timer C is the chip's own time, read from this side: AUDIO64's clock without a driver's count (step 4), once AUDIO64's own builds are seen to leave it alone |
| RC at a rate that is no 44,100 / 2^n, or 0 | C is not a free count as read from here: AUDIO64's clock is TMU0 corrected by the ratio |
| RB as RC under MANATEE 2, unlike it under MANATEE 1 | MANATEE 1 uses B: not a clock for a driver of that lineage |
| A game's own sound wrong, a hang or a crash | The if-needed module says whether the reading or the output is the cause |

## Known limits

To be written with the package.

## Verification

In progress at `f13c0f25`: the full host and linked checks on a clean
checkout, the mutation run of the delivered build, and one independent
review. Nothing is claimed here until they are in.

## Package

Not made yet.
