# Test 90: CD music in the Background reader, part 7: the chip's timers measured

Status: packaged 28 November 2026 12:00 CST, delivered to the owner and run
on the console the same day in four games (Console result). Build
`43d9c8be4c02` (Test 90 with Main's automatic VGA fix merged). A test module in the place of the installed New reader,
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
ChuChu Rocket, Tetsuman Menkyokaiden; on a VGA cable, a game that shows no
picture is skipped, Sega GT standing in for MANATEE 2 and POD SpeedZone for
MANATEE 1.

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

## Console result

The owner's runs of 28 November 2026, with the file from the card,
`KUI/SURVEY/STREAM.TXT` (ID ACEB41265C5BAF27614DA72358E831C5, 5 of its
hundred slots used, SHA-256 `d5e370b1...3683`). The file, the tool's
listing and the reports spelled out (`tools/toy_cdda_report.py`) are in
`docs/evidence/cdda-background-test-90/console-2026-11-28/`, with
`reading.md`: the readings below, each by its own reviewer, and the
sceptics' verdicts. The owner's words: "I realized I couldn't actually
play Tetsuman without a VMU before, so those tests were only from the main
menu music. I have put in a VMU and now I can play." And: "when I put in
the VMU in the game startup screen, it immediately caused KUI to crash.
Worked fine when I had the VMU inserted before the game started." Nothing
on how the music sounded. The cable, answered on 29 November: "test 90
was on regular yellow-white-red cables ... VGA died this morning when
the TV died".

All five launch records name this build, `43d9c8be4c02`; all four reports
say TEST 90.

| Slot | Game | The driver the report names | In the report |
|---|---|---|---|
| 0 | Mr. Driller (T1402N) | MANATEE 2.02.02 (`8AF6`), channels 62 and 63 | 3 PLAY, 3 key-ons, **no ring begun again**; 74.3 s. Least lead 108 ms, 110 ms a second in. Timers' first words **0000, 0000, 0000**; A 221.7, B 776.8, C 1225.9 steps a second by TMU0. TMU0 -2,463 ppm (±108). Card: **11.8% of blocks rebuilt from their CRC**, 89 read again |
| 1 | KOF Dream Match 1999 (T3101N) | MANATEE 1.01.3b (`1C1F`), channels 61 and 62 | 3 PLAY, 7 PAUSE, 3 key-ons, none begun again; 84.7 s. Least lead 60 ms, 198 ms a second in. First words 0000; A 152.5, B 169.2, C 400.1. -2,473 ppm (±82). **8.8% rebuilt**, 833 read again (about ten a second, as under Test 89) |
| 2 | ChuChu Rocket (MK-51049) | MANATEE 2.00.09 (`C46D`), channels 62 and 63 | 11 PLAY, 17 PAUSE, 11 key-ons, **one ring run dry** (as under Test 89); 64.7 s. First words 0000; A 432.2, B 203.3, C 894.8. -2,519 ppm (±116). **12.1% rebuilt**, 83 read again |
| 3 | Tetsuman Menkyokaiden (T18701M) | | **Launch record only**: the VMU pushed in at the game's start-up screen ("it immediately caused KUI to crash") |
| 4 | Tetsuman Menkyokaiden (T18701M) | MANATEE 1.01.40 (`2CF9`), channels 61 and 62 | The VMU in from the launch; **in gameplay** for the first time. 5 PLAY, 5 key-ons, none begun again; 72.8 s. Least lead 89 ms. First words 0000; A 35.0, B 192.2, **C no step at all**. -2,489 ppm (±86). **12.0% rebuilt**, 106 read again |

What it shows:

1. **No timer of the chip reads back as a count from the processor's
   side** (high confidence). Timer A is certainly running: the driver
   reloads it to D4 (prescale 0) in every interrupt, and its count, made
   from A's interrupts, kept 250 a second against TMU0 to the known 0.25%
   in all four games. Read as it runs, A would be D4 to FF at nearly every
   read and its steps would hit the report's cap within the first 1.26 s;
   instead every first word was 0000 (four of four: by chance some 2 in
   ten million) and its steps were 44 to 544. B and C give rates that
   differ from game to game within one family and match no 44,100 / 2^n,
   and C in Tetsuman never stepped. The registers read 0000 almost always,
   with a few non-zero reads that the steps are made of (Tetsuman's A sum
   of 44 is 0x100 - 0xD4, A's reload). A sceptic told to refute this found
   the study's address, width, mask, pairing, sums and report packing
   right, in the source and in the delivered module's linked worker, and
   did not refute it. Not tested: other access widths, bits 16 to 31, the
   timers' interrupt flags, and any driver but MANATEE.
2. **So Test 89's "timer C moves as a count" is withdrawn**: its
   changed-bit patterns were the OR of a few non-zero reads.
3. **Step 4's clock is TMU0 corrected by the ratio** (the outcome table's
   second row). The ratio, on this one console: -2,463 to -2,519 ppm here
   (±82 to 116), -2,483 ±5 over 1,595 s in Test 87. A second console's
   ratio is still unmeasured. The channel monitor is the driver's (it
   rewrites the select in its own interrupt), so it is not read-only from
   this side.
4. **The music, otherwise, as under Test 89**: no ring begun again in
   Mr. Driller, KOF or Tetsuman, ChuChu Rocket's one dry ring as before,
   Tetsuman now in play with a VMU.
5. **The card's errors are about twice Test 89's**: blocks rebuilt from
   their CRC 8.8 to 12.1% (Test 89: 6.0 to 6.7% in all seven games that
   played), blocks read again four to seven times as often in the three
   games other than KOF (Mr. Driller 20 in 112 s, now 89 in 74 s). The
   game's own reads report no CRC failure, and the music never ran short
   for it. The heartbeat grew 0.05 to 0.09 ms on average, nearly all of it
   in the card's visits (0.29 to 0.31 ms a visit: the repairs and re-reads
   themselves); the output's own part of a heartbeat grew 2 to 12 µs, the
   study's twelve reads. What changed since Test 89: the study, Main's
   VGA stage (which acts only in KOF, the one of these games in its
   catalogue, and only on a VGA cable), and whatever changed at the
   console (the cable, the display). Not yet isolated: the next round
   compares Test 89's file and this one in the same session, on the same
   cable.
   **Attributed to the study, 29 November; confirmed by elimination the
   same day.** Test 91's round ran Test 89's file as the control in the same
   session: Mr. Driller read 6.4% rebuilt and 0.17 re-reads a second on it
   and on Test 91's (Test 89's reader on this stage), so the stage is
   excluded and the study is the cause (`cdda-background-test-91.md`,
   Console result). The comparison above is not needed.
   - The owner: "test 90 was on regular yellow-white-red cables ... VGA
     died this morning when the TV died".
   - On the host, two agents rebuilt both modules byte for byte. Their
     auxiliaries are identical, and their low residents differ only in
     the build string. For Mr. Driller, ChuChu Rocket and Tetsuman, the
     study is the only difference at run time.
   - The study's late reads (`timers(b,true)`) come after the fill and
     before `bus_end`. That is inside a card run begun in the fill,
     which lasts 5.24 ms.
   - Above the 6.25% floor those three games lost +19.0, +19.9 and +19.6
     blocks a second: about one byte for each run begun in a fill.
   - The game's own reads, their overrun rate (2.06 to 2.11%), CRC and
     programmed-read time are unchanged.

   KOF's half-size rise is not explained (model only). The next build
   takes the study out, and its round has one control launch of Test
   89's file to confirm it (`cdda-normal-use-plan.md`, The card errors
   of Test 90; `evidence/cdda-normal-use-study-2026-11-29/card.md`).
6. **The VMU pushed in during play.** Slot 3's launch record with no
   report fits any stop but the report gesture. From the code, the likely
   one is the reader's own check of a controller-only poll: if port A's
   controller gives no reply or a malformed one, it stops for good
   (`vmu_native_passive.c`, controller_complete, fault 47, result
   0004xx09 for no reply, 0004xx06 for a malformed one). KOS's maple
   driver records that "a vmu being plugged in ... cause[s] the controller
   [it is] in to be unresponsive for a little bit"; with the VMU in from
   the launch there is no such moment. The check is the installed New
   reader's (Virtual VMU Off), compiled the same, not the test's; so the
   installed reader very likely stops the same way. Two reviewers found
   the path; of their sceptics, one could not refute it, the other did not
   accept it without a console witness (a photo of the stop screen). Not
   a CD-music question: parked with the VMU work at the owner's word ("I
   guess we can figure out the VMU work after this CDDA stuff is all
   done"). Until then: put the VMU in before the launch.

On the host, beside this round (`reading.md`, 4; one reviewer, not yet
checked by a second): the 18 standalone AUDIO64 builds leave 0xD000 to
0xFFFF untouched on the ARM7 model, which bears out step 4's ring place
(the roadmap's "read in three builds" had no recorded reading behind it);
and the seven builds up to 1.80e.1 do keep a count, at 0x18C, one per
timer-A interrupt, where the eleven later ones keep none unless the game
enables the interrupt. "AUDIO64 keeps no count" (Why) holds only for
those eleven.

## Known limits

1. Run on one console, in four games of two MANATEE families, with
   32-bit reads only (Console result). Before that: host and linked
   checks, the model of the chip and its bus, and the original drivers'
   start-up on an ARM7 model.
2. The study measures each timer against TMU0, a millisecond or so of
   pairs at a time: a timer's rate is said to a hundredth at 44.1 kHz and
   to some 5% at its slowest prescale. A timer that something writes as it
   runs gives a sum that matches no rate; what writes it is not said.
3. The drivers' timer writes are a reading of their start-up and timer
   interrupt on a model: a game's commands, and a game's own code, may
   write timers the model does not see.
4. The way with samples in a place of the table's reads no timer (no
   room).
5. The VGA fix is Main's, merged unchanged: its catalog, its selection and
   its console results are Main's record (`automatic-vga.md`), not this
   test's. Main's own asm audit fails at `31279870` on two lines of
   K-UI's games menu (`src/apps/games_retail.c`), which this module does
   not build; it fails the same here.
6. Everything in Test 89's Known limits stands.

## Verification

At commit `43d9c8be` (Test 90 with Main merged) on a clean checkout,
`BUILD_ID=43d9c8be4c02` (`docs/evidence/cdda-background-test-90/summary.txt`
and the logs beside it), with the compiler of Tests 88 and 89.

| Check | What ran | Result |
|---|---|---|
| The drivers read, and the output on them | `make toy-cdda-manatee-read`, `make toy-cdda-output-driver-check` over the owner's 28 MANATEE-lineage images | 27 read and run, as under Test 89 |
| Which timers the drivers write | `timer-writes.py` on `tools/manatee_read.py`'s model, start-up and 3,528 timer interrupts | Every build writes timer A alone (D4) and enables its interrupt; none writes B or C (`timer-writes.log`) |
| The survey on the original drivers | `make toy-cdda-survey-driver-check` | 60 images, as under Test 84 |
| The sound output | `make toy-cdda-output-host-test`, five ways. New: the three timers (A reloaded as MANATEE's, B at 44.1 kHz, C at prescale 7, or at rest), the study held to them a pair at a time and over a minute, a card slow enough that looks run past PAIR_TICKS | As delivered 1,722,393,405 checks; without VOLUME 1,709,741,701; without SPARE 2,411,788,756; without ADPCM 1,668,867,340; none of the three 1,659,474,416 |
| Tests notice defects | `tests/test_toy_cdda_output_mutations.py --way 111`: 240 listed, 227 for the delivered build, 12 of them the study's | 227 of 227 caught (`mutation-check.log`) |
| Independent review | One reviewer (`review.md`) | No defect; three test gaps and two of the tool's wordings, closed in `dec1a529` |
| As linked, the parts | `make toy-wire-linked-check`, `make toy-cdda-parts-check` | Passed: the output behind its gate 300 bytes deep with 768 below it, 704 clear of the guard words (2.35 x); the auxiliary 1,052 of 1,776 |
| The drive, the card, the window, the reader, the call sites | `toy-cdda-drive-host-test`, `toy-cdda-card-host-test`, `toy-cdda-window-host-test`, `toy-wire-integration-host-test`, `toy-survey-mixed-pad-host-test`, `toy-cdda-card-quiet-check` | 13,285 checks; 90,240,164; 278; 460,586,482; each completion called the consumer once |
| The report | `tests/test_toy_wire_report.c` | Says TEST 90. 587 bytes with nothing counted, 775 with the audio's fields set, 1,007 of 1,012 at the widest |
| The VGA fix | Main's delivery check `tools/check_native_test_vga.py` on the built module, and `make test-game-vga` | The stage carries the VGA handoff, its candidate and the 64-profile catalog, and the package's stage is the linked one; the catalog's tests pass (`vga-and-main.log`) |
| Only the stage moved | The merged recipe built with Test 90's earlier label, against the module of `f13c0f25` | The worker, its relocations, the auxiliary, both low residents, the observing worker and the VMU profile the same bytes; the stage differs |
| Outside the sound output, Main's bytes | The installed New reader's recipe, Test 83's, Test 84's, and the modules without the sound of Tests 89 and 90, built at `43d9c8be` and at Main `31279870` | Each the same bytes at both (the recipes before Test 85 no longer give their delivered bytes: Main's stage is in them) |
| Card Tools admission | `make toy-wire-package-test` on the packaged bytes of both modules, and the header-only capability readers (`games-admission.log`) | Admitted, map capacity 160, heap tail, SDK proof, the handoff staging limit kept, as Test 89's delivered modules |
| The owner's K-UI, Main | `python3 tools/check_gui_lines.py --installed-has 4d4dcff77494`; `git fetch` of Main and the Windows CE line | `aaaba0ea3640` contains it; Main `31279870` and the CE line `3f757bc2` contained |
| Reproducible | The delivered recipe built twice from nothing | `e33fec99...4760` both times |
| The module without the sound | Its linked, parts, package, report, survey and audio tests | `05e0a519...6b5c`, 343,020 bytes, 5,152 bytes of the worker left |
| Production text, asm audit | `make test-toy-test-switches`; `tests/test_asm_audit.py` | 30 shared sources keep their production text; the audit 9 of 10, its one failure Main's (Known limits) |
| The reader inputs | `python3 tools/stage_distribution.py --print-reader-inputs` | `6804ae6b...8d6b`, recorded in the merge |

Before the merge, at `f13c0f25` (not delivered): the same checks passed,
the module `80db4ec3...77a5`, 325,252 bytes, and the recipes before Test
85 gave their delivered bytes (`games-admission-premerge.log`).

Host and linked checks are not console tests.

## Package

One archive, prepared 2026-11-28 12:00 CST (America/Chicago), from the clean merged worktree's modules:

| Archive | Bytes | SHA-256 |
|---|---|---|
| `KUI-CD-Music-Test-90-28NOV2026-1200-CST-43d9c8b.zip` | 414,222 | `99eb685baa1cf6f2ce6b603379c1336c2ada1fb2cea9aa254d4796e8567e9366` |

| In the archive | What | Bytes | Payload CRC32 | SHA-256 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-dual.kui` | the delivered module: Test 89's recipe at this commit | 348,876 | `D4EB83AF` | `e33fec99016968579d84471d4009674ab538a5b63806d206492b9d7a7ead4760` |
| `KUI/SURVEY/STREAM.TXT` | a new blank report file, 100 slots, ID `ACEB41265C5BAF27614DA72358E831C5` | 154,112 | | `6bdf61b844114a92bb3f9566982b4af9ce842b3679be8a0aaebf52612de8f1fe` |
| `IF-NEEDED/no-sound/KUI/apps/games/retail-native-dual.kui` | the same without the output and with Test 84's survey | 343,020 | `A7190F80` | `05e0a5199bd7d10a3b552b2da6e17430f025edcb953573b6334bef17c0756b5c` |

The archive also holds `README.txt`, `INVENTORY.json` and
`SHA256SUMS.txt`; they are in the evidence folder as `package-README.txt`,
`package-INVENTORY.json` and `package-SHA256SUMS.txt`, beside the two
modules. No K-UI, updater package, activation record, bank, game data or
save data is in the archive. The README has the owner check the
Diagnostics page's first line (`aaaba0ea3640` or `53a33ec708ab`), keep a
newer VGA reader as the owner's own file, and skip a game that shows no
picture on VGA. Checked from a fresh extraction: every file against
`SHA256SUMS.txt`, both modules the clean worktree's bytes, the report
file read back empty with its ID.

Rebuild: Test 89's recipe (`cdda-background-test-89.md`, Package) with
`BUILD_ID=43d9c8be4c02 BUILD=build/t90-main build/t90-main/retail-toy-test-90.kui`,
then `python3 tools/toy_survey.py blank STREAM.TXT --slots 100 --id ACEB41265C5BAF27614DA72358E831C5`.
