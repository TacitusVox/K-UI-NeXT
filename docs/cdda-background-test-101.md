# Test 101: the audio's card stream waits 2.62 ms behind every lost byte

Status: built and packaged 4 December 2026 06:31 CST and delivered to the
owner. Not run on a console. A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `25e890cc3fde`, for the
installed K-UI `8e1161da2808`. Test 100's file (`07c486869f56`), the measured
baseline, is in CONTROL/. A test module, manual copy only, not an accepted
component.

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
