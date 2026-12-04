# Test 101: the audio's card stream waits 2.62 ms behind every lost byte

Status: built and packaged 4 December 2026 06:31 CST, delivered, and run on
the owner's console the same day (Console result, below): no ring ran dry.
A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `25e890cc3fde`, for the
installed K-UI `8e1161da2808`. Test 100's file (`07c486869f56`), the baseline
it was measured against, is in CONTROL/. A test module, manual copy only, not
an accepted component.

The owner, 4 December 2026: "Proceed with building test 101", the spec being
[the study](cdda-dry-rings-study.md) (The proposal).

## The change

One behaviour change against Test 100, behind the new switch
`TOY_CDDA_WAIT` (change `b45f94d8`; reader inputs recorded in `25e890cc`,
which is the build).

Test 100 left one audible fault: the music's ring runs dry 5 to 10 times a
minute. The study found the cause in rows of card-stream restarts. A restart
is a block that lost two bytes, and after the first lost byte the stream was
received on at once, into the same burst of the game's sound commands.

- **The rule.** The audio's card stream answers every byte lost inside a run
  with one fixed wait of 2,048 timer ticks (2.62 ms), then receives on. No
  run resets the wait and it does not grow. A run that reached its count is
  received on at once, as before.
- **Where.** `toy_cdda_take_over` (`src/loader/toy_cdda_aux_card.inc`) sets
  the stream's wait to `KUI_WIRE_FIXED_WAIT` once the stream is begun and has
  a timer. `wire_stopped` (`src/loader/toy_wire_stream.c`) takes a wait above
  the ladder's top as the fixed one.
- **Only the audio's stream, only with a timer.** The movie window's stream
  and an audio stream that found no free timer keep Test 100's rule to the
  byte.
- **Every title** on the CD music reader, not Toy Commander alone.
- **Everything of Test 100 stays:** the two reserved slots, the marks, the
  takes, the lend, the return.

**Report:** unchanged but for TEST 101.

**Room:** the auxiliary's code ends 15 bytes under its limit (the study's
size probe gave the same). The worker is untouched but for the test's
number: 0 bytes free, as Test 100.

**Against the spec:** nothing in the rule. Two of the spec's checks did not
run as written (Verification).

## Verification

All on the computer (`docs/evidence/cdda-background-test-101/`,
`host-tests.txt`).

- **The switch off is Test 100.** This source built with `TOY_CDDA_WAIT=0`
  and Test 100's build label is byte for byte Test 100's delivered module.
- **Parts.** Against Test 100's build the low residents, `worker.bin` and
  the VMU profile differ in the build label only, `native-worker.bin` in one
  byte more (the test number). The auxiliary is the changed part.
- **Card stream by itself** (`tests/test_toy_wire_stream.c`, new
  `fixed_wait`): with the fixed wait, a cut behind a long run and cuts
  behind short ones each wait 2,048 ticks by the timer; a passing call does
  not end the wait; the timer's end receives on; a run's end receives on at
  once; the wait stays 2,048. The ladder's stream beside it gives its old
  results. Passes with the switch on and off.
- **Audio from the card** (`toy-cdda-card-host-test`, new `cd_burst`): two
  holds 30 bytes apart far into a run. Test 101's stream with its timer
  waits and the block is rebuilt; a stream without a timer keeps the ladder
  and the block is read again. 93,607,720 checks. Six new mutations of the
  rule each fail it.
- **Reader integration** with the switch on: pass, 468,302,234 checks.
- **Quiet check:** pass (fold `0d798cc7`), run with `TOY_CDDA_RESERVE=0`
  said on the command line.
- **Linked, module `25e890cc3fde`:** `toy-wire-linked-check` (the stack
  audit included), `check_native_test_vga.py`, `make test-game-vga`,
  `check_gui_lines --installed-has 72ffad13`, the installed K-UI's admission
  of the module and the control: pass. Test 100's slot rule as linked into
  this worker, over the owner's PAL and US programs: pass
  (`slots-linked-originals.txt`; not a Dreamcast, the game was not run).

Not run, or not whole:
- `toy-wire-host-tests` stops in the report's test
  (`tests/test_toy_wire_report.c:423`, which expects TEST 95). It stops the
  same way at Test 100's source, so it is not this change's. The stream test
  runs ahead of it and passes; the two small tests behind it did not run.
- The quiet check's sub-builds do not say RESERVE off and stop without the
  command-line word. Also older than Test 101. Neither gap is mended here:
  the Makefile is a reader input.
- The whole card mutation list (only the six new ones), the stream's big
  mutation check, the output's nine host ways (its code is unchanged), an
  independent review.
- One of five hand mutations of the stream's rule stopped the stream test
  without an assertion line; why was not followed up.

**Package:** `KUI-CD-Music-Reader-Test-101-04DEC2026-0631-CST-25e890c.zip`,
420,025 bytes, SHA-256
`56f2a8eedec050c8eaeeb580ca7cf85a4594db16d0f1875d9a92e8506009d6a2`. The
module is 349,484 bytes, SHA-256
`3f74656a069b02cc297cdfe7c72b898304d59b13104567d0263272915de6bc55`, payload
CRC32 `73C9B1A8`. CONTROL is Test 100's file (payload CRC32 `39EA3398`).
Also inside: README.txt, INVENTORY.json, SHA256SUMS.txt and a blank
`KUI/SURVEY/STREAM.TXT`.

## Console test

The decision it answers: with the wait, do the re-reads and the dry rings go?

- PAL Toy Commander, about 20 minutes with the same missions as Test 100, a
  pause or two and a VMU save; a 2 to 3 minute repeat launch. Virtual VMU
  Off, Background loading New (X), CD music On, a real VMU in A.
- Optional, 2 to 3 minutes: KOF Dream Match 1999, the same options. It read
  blocks again more often than any other game (9.9 a second).

| In the report | Test 100 | Test 101 expected [model] |
|---|---|---|
| Blocks read again a second | 7.4 to 7.8 | about 0.5; under 1.5 |
| Overruns inside a run a second | 53 | 13 to 17 |
| Runs not started again for room, a second | 22.5 | 27 to 28 |
| Blocks rebuilt | 6.8 to 7.0% | 8.6 to 8.9% |
| Heartbeats whose visit left the card seeking | 12.4 to 12.9% | about 1% |
| Rings run dry a minute | 5.4 to 9.7 | none, or one or two in the long run |

How the result is read:

| The report shows | It means | Then |
|---|---|---|
| Re-reads under 1.5 a second, dry rings gone or nearly | The rule works | Test 101 is the baseline |
| Re-reads and overruns as Test 100 | The rule did not act: the audio's stream had no timer | Report the timer; no new rule |
| Re-reads down, but still 3 a second and more, 6 to 11 overruns each | The game's bursts outlast the wait | Mending two lost bytes (the owner's decision) |
| Re-reads not down, or up, while the other counts moved | The game's load is not the model's | Back to Test 100's rule; mending |
| Re-reads down, dry rings not | Another stall stands beside this one | Read the seek and visit rows first |

## Known limits

- Host and linked results, not a console result. The expected values are
  the model's.
- The model's game load was fitted to Test 100's re-reads alone. Commands
  spread over milliseconds instead of bursts would make the wait cost supply
  without ending restarts; the report would show it.
- Whether the audio's stream has its timer is taken from the movie window's
  reports (TMU1 in Tests 81 to 84). The audio's report does not say.
- The US copy is not routed to the CD music reader yet.

## Console result, 4 December 2026

PAL Toy Commander, a long run and a repeat, and KOF Dream Match 1999. K-UI
`8e1161da2808`, module `25e890cc3fde` with payload CRC32 `73C9B1A8` in all
three `launch-timing` files; the reports say TEST 101 and the same build
(`docs/evidence/cdda-background-test-101/console-2026-12-04/`, `rates.txt`).

The owner: "I didn't notice any cut-outs but you tell me. I think we may have
done it!"

| | Test 100, long / repeat | Expected [model] | Test 101, long / repeat | KOF, Test 101 |
|---|---|---|---|---|
| Music | 1,188 s / 144 s | | 870 s / 245 s | 113 s |
| Rings run dry | 192 / 13 (9.7 / 5.4 a minute) | none, or one or two | **0 / 0** | 0 |
| Rings begun again, any reason | 194 / 13 | | 0 / 0 | 0 |
| Blocks read again a second | 7.76 / 7.42 | about 0.5; under 1.5 | **3.56 / 3.69** | 0.32 |
| Overruns inside a run a second | over the count's top / 53.2 | 13 to 17 | 23.2 / 23.8 | 1.5 |
| Runs not started again for room, a second | 22.5 / 22.5 | 27 to 28 | 22.2 / 22.0 | 21.7 |
| Blocks rebuilt | 7.0% / 6.8% | 8.6 to 8.9% | 8.5% / 8.3% | 6.5% |
| Heartbeats whose visit left the card seeking | 12.9% / 12.4% | about 1% | 6.0% / 6.2% | 0.7% |
| Keys dropped, channels taken | 2, 0 / 0, 0 | | 0, 0 / 0, 0 | 0, 0 |

- **The decision is answered: the dry rings are gone.** None in 1,114 s
  (18.6 minutes) of Toy Commander's music, where Test 100's rates would have
  counted 100 to 180, and none in KOF. No ring was begun again for any
  reason. Heartbeats come to 59.9 a second of music (61.5 in Test 100's
  long run, the difference being silence): every heartbeat of a play had
  music.
- **The rule acted.** Every count of the stream moved, in Toy Commander and
  in KOF. [inf] So the audio's stream has its timer; the report does not say.
- **KOF fell to the quiet floor:** 0.32 blocks read again a second against
  9.9 in Tests 91 and 92, and 1.5 overruns a second against 73. The model's
  floor with no game load is 0.18.
- **Toy Commander's re-reads halved; the model said a fifteenth.** 3.6 a
  second, the same in the long play and the short one. The runs not started
  for room did not rise as the model had them. So the model's load, short
  trains of commands at random times, is not all of Toy Commander's: about
  three re-reads a second come from something the wait does not end.
- **What that is, is not identified.** These counts do not separate a burst
  that outlasts the wait from a hold that follows the stream's own start.
  [inf] It does not follow the game's sound load: the rate is the same in
  both plays, as it was in Test 100 (7.76 and 7.42).
- **Against the table above:** the outcome is its first row, the counts its
  third. The third row's step, mending two lost bytes, was meant for dry
  rings that stayed. None stayed, and a block read again is not heard, so
  no further change to the rule is proposed.
- Launch, K-UI's part only: 6.3 s first and 5.0 s repeat, as Test 100. KOF
  12.5 s, a first launch.

**Limits.** One session of each. No dry ring in 18.6 minutes puts Toy
Commander's rate under about one in six minutes at 95%, not at none. The
report has not kept the ring's least lead since Test 96, so how near the
ring came to dry is not measured. The owner named no fault of the game's
own sounds, the movies or the saves; they were not asked about again.

Test 101 is the measured baseline for the CD music reader. Open, in the
order proposed to the owner:

1. The regression set with this same file, before it is called the everyday
   CD music reader: Mr. Driller, ChuChu Rocket, Tetsuman, POD SpeedZone,
   Sega GT. KOF is done above.
2. The US copy of Toy Commander onto the CD music reader (a K-UI change).
3. Bangai-O and Jet Coaster Dream 2, silent by design today.
4. Small: the report's host test that expects TEST 95, the quiet check's
   RESERVE word, the independent review of Test 99 that was stopped.

## Regression set, 4 December 2026 (same file)

The owner ran POD SpeedZone, Mr. Driller and ChuChu Rocket on module
`25e890cc3fde` (slots 3 to 5 of the same survey file,
`docs/evidence/cdda-background-test-101/console-2026-12-04-regression/`).
Tetsuman and Sega GT were not run. No timing files and no listening notes
came with it.

| | Music | Rings run dry | Read again a second | Rebuilt | The game's own reads in a play | Earlier |
|---|---|---|---|---|---|---|
| Mr. Driller | 89 s | 0 | 0.18 | 6.4% | 0 | 0.17 to 0.20, none dry (Tests 91, 92) |
| ChuChu Rocket | 101 s | 1 | 0.47 | 6.8% | 2 | one a session in Tests 86 to 92; 0.32, 6.74% |
| POD SpeedZone | 134 s | 8 (3.6 a minute) | 0.63 | 6.5% | 596 | 6 in 102 s (Test 87), 9 in 63 s (Test 85) |

- **Nothing is worse than before Test 101.** Mr. Driller is at the quiet
  floor. ChuChu Rocket's one dry ring and POD's are the ones these games
  had in every earlier round.
- **POD's dry rings are another fault than Toy Commander's.** The game
  reads its disc during the music: 596 reads in a play, 67 of the audio's
  streams ended for a read of the game's, 41 windows given up. The wait
  behind a lost byte does nothing for that. [inf] It is the next audible
  fault of this reader.
  Studied afterwards ([the study](cdda-read-during-play-study.md)) and
  answered by [Test 102](cdda-background-test-102.md), delivered 4 December
  2026 with this file as its control.
- No key dropped and no channel taken in any of the three.
