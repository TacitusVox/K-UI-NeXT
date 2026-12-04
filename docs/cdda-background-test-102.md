# Test 102: a data read ends the play that stands

Status: built and packaged 4 December 2026 09:54 CST, delivered, and run on
the owner's console the same day (Console result, below): POD SpeedZone's
breaks are gone and no ring ran dry in any game. A module-only round: the CD
music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `b2d83178c68f`, for the
installed K-UI `8e1161da2808`. Test 101's file (`25e890cc3fde`), the measured
baseline, is in CONTROL/. A test module, manual copy only, not an accepted
component.

The owner, 4 December 2026: "Fix POD speedzone's cut-outs please." The spec
is [the study](cdda-read-during-play-study.md) (The proposal).

## The change

One behaviour change against Test 101, behind the new switch
`TOY_CDDA_PICKUP` (change `98438742`; reader inputs recorded in `b2d83178`,
which is the build).

Test 101's regression set left one audible fault: POD SpeedZone's music
breaks 6 to 9 times a session. The study found the cause outside the music's
supply. POD reads its disc 596 times while a play still stands, the reader
played on through those reads, and the game's reads have the card first.

- **The rule.** A data read (PIOREAD or DMAREAD) seen while the drive plays
  ends the play, as STOP does. From that call on the answers are the
  reader's own: status 1 and the data position. The music returns with the
  game's next PLAY.
- **Where.** `command()` in `src/loader/toy_cdda_player.c`, the worker's
  drive model: in the visit that sees the read's token. That is inside the
  read's own request call where the engine starts it, and the next call of
  the game's otherwise.
- **The sound output is untouched.** It finds no play at its next heartbeat,
  keys both channels off and gives the card back: the path every PAUSE and
  STOP takes.
- **A read while the drive is paused, ended, lost or idle** moves nothing,
  as before.
- **KEEP is compiled out with it.** Test 84's KEEP held the status at 3
  through a play's reads. With the rule no read is pending while a play
  stands, so nothing is left to keep.
- **Every title** on the CD music reader.
- **Everything of Test 101 stays:** the wait behind a lost byte, the two
  reserved slots, the marks, the takes, the lend, the return.

**Report:** TEST 102. In the drive's row, RD now counts the plays a read of
the game's ended, and KEEP reads 0. `tools/toy_cdda_report.py` words the
line so for Test 102 and later.

**Room:** the worker is 224 bytes smaller and has 224 bytes free under its
limit (Test 101: 0). The auxiliary is Test 101's to the byte: 15 bytes under
its limit.

**Against the spec:** nothing in the rule.

**Found on the way.** A PLAY that arrives while a read-ahead window stands
drops the window, as every command that is no read does (the existing rule,
`src/loader/toy_movie_ahead.inc`). With the new rule a window and a play
therefore never stand together: the read that would open a window in a play
ends the play. No window is given up for the audio (YIELD) any more, and
the audio asks nothing of the card between the read and the next PLAY.

## Verification

All on the computer (`docs/evidence/cdda-background-test-102/`,
`host-tests.txt`).

- **The switch off is Test 101.** This source built with Test 101's recipe
  and build label is byte for byte Test 101's delivered module.
- **Parts.** With one build label and Test 101's recipe beside Test 102's,
  the low residents, `worker.bin`, the VMU profile, the auxiliary and the
  auxiliary's relocations are equal in every byte. `native-worker.bin` is
  the changed part: 49,152 bytes against 49,376.
- **The rule as linked:** for commands 16 and 17 with the drive playing,
  the count goes up and the same `stop()` is called that STOP, SEEK and
  INIT call.
- **Drive model by itself** (`toy-cdda-drive-host-test`, new
  `read_ends_play`): a read ends a play inside its request's call, and from
  there every answer and service word is the twin service's without a
  player; positions; paused, ended and lost plays stay; a play the output
  holds while it primes its ring ends the same way. 14 scenarios, 12,781
  checks. Eight new mutations of the rule each fail it; all 64 of the list
  are caught. With the switch off: 12 scenarios, 13,285 checks (KEEP's
  world).
- **Audio from the card** (`toy-cdda-card-host-test`): the first read ends
  the play and the audio's stream at once; every read is the image's to the
  byte, by the low reader and through a window; nothing of the audio's is
  asked of the card until the next PLAY; that PLAY has the audio from its
  first byte. 93,678,260 checks. With the switch off: 93,607,720, Test
  101's count.
- **Reader integration:** a play ended by the first of five reads through
  the real reader: status 3 before it, 1 through all of them, 3 again
  behind the next PLAY and 1 behind the next read. 468,373,197 checks. With
  the switch off: 468,302,234, Test 101's count.
- **Quiet check:** pass (fold `6c237de7`), run with `TOY_CDDA_RESERVE=0`
  said on the command line. With the switch off it passes with Test 101's
  fold, `0d798cc7`.
- **Card fault-injection list** (its own recipe, without the rule): all 203
  caught. The audio's scenarios as edited for this test still catch every
  fault of the unchanged auxiliary and consumer in Test 101's world.
- **Linked, module `b2d83178c68f`:** `toy-wire-linked-check` (12 passes,
  the stack audit among them), `check_native_test_vga.py`, `make
  test-game-vga`, `check_gui_lines --installed-has 72ffad13`, the installed
  K-UI's admission of the module and the control: pass. Test 100's slot
  rule as linked into this worker, over the owner's PAL and US programs:
  pass (`slots-linked-originals.txt`; not a Dreamcast, the game was not
  run).
- **Main:** still `31279870`, and this branch holds it.

Not this change's, met again and left as they are (the Makefile and the
tests beside it are reader inputs):
- `toy-wire-host-tests` stops in the report's test, which expects TEST 95.
- The quiet check's sub-builds do not say RESERVE off.
- `toy-cdda-report-tool-test` stops at its slot rows. It stops the same way
  at Test 101's source: a third older gap. The tool itself prints Test
  101's stored reports byte for byte.

Not run:
- The sound output's nine host ways. The test, the output's source and the
  headers they include are unchanged since Test 100's record, where all
  nine passed. Its model cannot tell a play a read ended from a STOP: both
  leave the drive idle with a new generation.
- The stream's big mutation check (the stream is unchanged).
- An independent review.
- Anything on a console.

**Package:** `KUI-CD-Music-Reader-Test-102-04DEC2026-0954-CST-b2d8317.zip`,
420,273 bytes, SHA-256
`bb3370b6ff3ba17fb48449dbfe4b01e0886ab6954b945d1613f077f7e03efc5c`. The
module is 349,196 bytes, SHA-256
`84a2733b555a09658430dd6dffb4d1261220a3918ff503b4bc65ec402b8de1fb`, payload
CRC32 `77B2FC3A`. CONTROL is Test 101's file (payload CRC32 `73C9B1A8`).
Also inside: README.txt, INVENTORY.json, SHA256SUMS.txt and a blank
`KUI/SURVEY/STREAM.TXT` (100 slots, ID `743E11E954ACB4BD1D88BBF3CEA86914`).

## Console test

The decision it answers: with the rule, are POD's breaks gone, and does the
music come back where each game asks for it?

- POD SpeedZone, about five minutes: menus, a race, a second race if
  possible; the report saved during a race. Then POD again, two or three
  minutes.
- ChuChu Rocket, three or four minutes.
- PAL Toy Commander, about five minutes, with a real VMU in A.
- Virtual VMU Off, Background loading New (X), CD music On. The timing file
  kept after each launch.

What the owner should hear [inf]: POD's menu music stops when the load
begins, nothing while it loads, the race's music as before and without
breaks. In Test 101's POD session 17 to 19 s of the play had heartbeats and
no music taken (9,044 heartbeats for 134.3 s of music, where the other
games have 59.1 to 59.9 a second). That is roughly the silence to expect in
a session with one load, a little less for the starts of its rings.

| In the report | Test 101 | Test 102 expected [inf] |
|---|---|---|
| POD: PLAY | 3 | 3 |
| POD: RD | 596 reads in a play | 1 or 2 plays ended by a read |
| POD: KEEP | 1,552 | 0 (compiled out) |
| POD: rings run dry | 8 (6 to 9 in earlier rounds) | 0 |
| POD: key-ons | 11 | one for each PLAY |
| POD: audio streams ended for a read of the game's | 67 | one for each play a read ended |
| POD: windows given up | 41 | 0 |
| POD: the drive at the save | playing | playing |
| ChuChu Rocket: RD, rings run dry | 2 reads in a play, 1 | 1 or 2 plays ended, 0 |
| Toy Commander: RD, rings run dry | 0, 0 | 0, 0 |

How the result is read:

| The owner hears, the report shows | It means | Then |
|---|---|---|
| POD silent through the load, the race's music clean; 0 rings run dry, the drive playing at the save | The model holds | Test 102 is the baseline |
| POD's race has no music; the drive idle at the save | POD sends PLAY before its load, or reads on into the race | The owner's memory of the game on a console decides: silent there too, or the drive is not as modelled. CONTROL restores Test 101 |
| Music starts and stops over and over while POD loads; PLAY many times | The game starts its music again whenever the drive does not play | Recorded, then decided |
| ChuChu Rocket: music missing where it played before | Its two reads end plays the game does not start again | The same question for that game |
| Toy Commander differs from Test 101 with RD 0 | Not the rule: only the worker's layout moved for it | Back to CONTROL, and find that first |
| POD's rings still run dry | The game's reads in a play do not account for them | Read the card's rows before anything else |

## Known limits

- Host and linked results, not a console result. Every expected value above
  is an inference.
- Where POD's 596 reads lie between its three PLAYs is inferred from the
  owner's routine. No report records the order of commands.
- What a real drive answers after a read ended its music is not known. This
  reader answers 1, as it always has outside a play. One emulator's model
  says 2.
- A read while the drive is paused changes nothing: the play stays paused
  and a RELEASE resumes it. In the two emulators' models that read ends the
  paused music too. Left as it is: one behaviour a round.
- The music stops at the output's next heartbeat after the read. A game
  that stops asking for its controllers while it loads would go on hearing
  the ring's last 0.28 s until it asks again. Test 101 behaved the same
  there. [inf] POD is not such a game: its Test 101 report counts 1,000 to
  1,100 heartbeats more than its music accounts for.
- After a loan of the card the bus is not opened again until the game's
  next read, and with the rule that read ends a play that stands: the music
  would come back only with the next PLAY. On this reader, with Virtual
  VMU Off, the only loan known is the report's save, and the console
  restarts after it. It becomes a real limit the day the virtual VMU joins
  the CD music reader.
- `docs/cd-audio-corpus.md` asked for status 3 "through the game's data
  reads", and Test 84's KEEP gave it: by the static reading MDK2 and
  Bangai-O ask for the drive's status between the pieces of a load, and
  MDK2 sends PLAY again whenever it is not 3. For this reader the play's
  end supersedes that rule, pending the console. Neither game meets it
  today: MDK2 has its own adapter and Bangai-O is silent by design. A game
  of MDK2's kind on this reader would be the table's third row.
- The US copy of Toy Commander is not routed to the CD music reader yet.
- Music through a loading screen (the study's way B) is not built. It
  stays possible if the owner wants it more than the drive's behaviour.

## Console result, 4 December 2026

POD SpeedZone twice, ChuChu Rocket and PAL Toy Commander, in the blank survey
file delivered with the test. K-UI `8e1161da2808`, the CD music reader New
(X), Virtual VMU Off, module `b2d83178c68f` with payload CRC32 `77B2FC3A` in
all four `launch-timing` files, each with its own checksum holding; the four
reports say TEST 102 and the same build
(`docs/evidence/cdda-background-test-102/console-2026-12-04/`, `rates.txt`).

The owner: "Didn't hear any cuts or anything. Everything seemed to run well."

| | Test 101 | Expected [inf] | Test 102 |
|---|---|---|---|
| POD: music | 134 s | | 173 s and 132 s |
| POD: PLAY | 3 | 3 | 6 and 3 |
| POD: plays ended by a read (RD) | 596 reads in a play | 1 or 2 | 5 and 2 |
| POD: KEEP | 1,552 | 0 | 0 and 0 |
| POD: rings run dry | 8 | 0 | **0 and 0** |
| POD: key-ons | 11 | one for each PLAY | 6 and 3 |
| POD: audio streams ended for a read of the game's | 67 | one for each play a read ended | 5 and 2 |
| POD: windows given up | 41 | 0 | 0 and 0 |
| POD: the drive at the save | playing | playing | playing, both |
| POD: heartbeats a second of music | 67.3 | | 59.6 and 59.7 |
| ChuChu Rocket: PLAY, PAUSE | 14, 20 | | 14, 20 |
| ChuChu Rocket: RD, rings run dry | 2 reads in a play, 1 | 1 or 2 plays ended, 0 | 2 plays ended, **0** |
| Toy Commander: RD, rings run dry | 0, 0 | 0, 0 | 0, 0 |

- **The decision is answered: POD's breaks are gone.** No ring ran dry in
  306 s of POD's music over two sessions. Test 101's session had 8, and
  the earlier rounds that ran POD had 6 to 9.
- **POD sends PLAY after its load.** The second session is the routine of
  Test 101's: 3 PLAY, two of them ended by a read, the third playing at the
  save, in a race. So the reads lie behind the first and the second PLAY,
  as the study inferred. The counts leave no other order; the order itself
  is still not recorded.
- **No play was started twice.** In POD and ChuChu Rocket the key-ons equal
  the PLAYs (6, 3 and 14). POD sent 3 PLAYs in the routine that had 3 under
  Test 101: it does not send PLAY again while it loads. The table's third
  row did not happen.
- **The audio no longer shares the card with a load.** Streams ended for a
  read of the game's equal the plays ended (5, 2 and 2; 67 before). No
  window was given up (41 before). Heartbeats come to 59.6 and 59.7 a
  second of POD's music where Test 101 had 67.3: no play stands through a
  load without supply any more.
- **ChuChu Rocket's one dry ring is gone.** 14 PLAY and 20 PAUSE, the same
  counts as Test 101's session; 2 plays ended by a read; no ring begun
  again. The owner named no music missing. How long the music was off
  behind each of those two reads is not in the report.
- **Toy Commander: as Test 101.** RD 0, no ring begun again in 205 s,
  nothing dropped or taken, both slots reserved.
- **One count to watch: Toy Commander read blocks again 4.42 times a
  second, against 3.56 and 3.69 under Test 101.** Overruns inside a run
  rose alike (27.7 a second; 23.2 and 23.8). The re-reads for each overrun
  did not (0.159; 0.154 and 0.155), and the worker's own times are the same
  (0.32 ms a visit, 3.23 visits a heartbeat, the longest heartbeat
  2.93 ms). [inf] So the stream answered an overrun as before, and this
  play brought more of them: another mission, or the file. One play of
  3.4 minutes cannot say which. Not heard: a block read again is not
  heard, and no ring ran dry. A longer play on this file settles it.
- Launch, K-UI's part only: POD 7.6 s first and 5.3 s repeat, ChuChu Rocket
  7.5 s, Toy Commander 6.4 s (Test 101: 6.3 s first). From the bootstrap to
  the game was not measured.

**Against the table above:** its first row. Test 102 is the measured
baseline for the CD music reader, and Test 101's file its control.

**Limits.** Two sessions of POD, one each of the other two games. The
owner's words cover the round as a whole. The README's questions were not
answered one by one: the silence while POD loads, its loading time, music
missing in ChuChu Rocket, and music on a real console's loading screen. KOF,
Mr. Driller, Tetsuman and Sega GT have not run on this file. No dry ring in
Toy Commander's 3.4 minutes puts its rate on this file under about 0.9 a
minute at 95%; the 18.6 minutes without one were Test 101's.

**What the result changes in this record.** Known limits, second bullet: the
order of POD's reads and PLAYs now follows from the counts. The plan's
acceptance line "launch, and music through loading"
(`cdda-normal-use-plan.md`, 95) is superseded for a game that reads its disc
while its music plays: there the music stops, as on the drive.

## Regression set, 4 December 2026 (second upload)

The owner's words: "I tested all of those games and they all seemed to run
fine." Files in `docs/evidence/cdda-background-test-102/console-2026-12-04-regression/`:
the report file (9 slots: the four above and five new, each BUILD
`b2d83178c68f`, TEST 102), `reports.txt`, `rates.txt`, and the K-UI's
Diagnostics log of a Toy Racer launch. No timing files this time.

| Slot | Game | Music | PLAY/PAUSE | Run dry | Re-reads /s | Note |
|---|---|---|---|---|---|---|
| 4 | King of Fighters DM 1999 | 93.9 s | 3/7 | 0 | 0.30 | MANATEE 1, playing at the save |
| 5 | Mr. Driller | 146.8 s | 5/4 | 0 | 0.18 | playing at the save |
| 6 | Tetsuman | 55.2 s | 4/3 | 0 | 0.34 | playing at the save |
| 7 | Sega GT | 103.3 s | 4/4 | 0 | 0.24 | MANATEE 2; paused at the save; 1 key dropped by the driver, its ring begun again once |
| 8 | Toy Commander (PAL) | 555.2 s | 6/16 | 0 | 3.07 | slots 62/63 reserved; overruns 23.54 /s, seek 5.15% |

- No ring ran dry in any session; no play was ended by a read (RD 0) in
  the five new ones; no play refused or lost; no window given up.
- Toy Commander's 9.3-minute play gives 3.07 re-reads and 23.5 overruns a
  second, below Test 101's 3.56 to 3.69 and 23.2 to 23.8. The 4.42 of the
  first, 3.4-minute play was that session's, not the file's. Closed.
- Sega GT's one dropped key and ring begun again was not heard by the owner
  (no note either way); one event in one session, not followed up.
- Not measured: launch timing for these five, bootstrap-to-game, what was
  heard second by second.

**Toy Racer (PAL, MK-5114950, `1TOYRACE.BIN` 972,324 bytes)** was refused
before launch as in Test 93: "Native reader: SDK not recognized; the stage
would stop", then "Only standalone New can take this game, but it has no CD
music. Set CD music Off". The log names K-UI `8e1161da2808` and this file
(`77B2FC3A`, 349,132 bytes); the refusal took 5.2 s and nothing was
launched. The refusal is the K-UI's check of the game program
(`src/apps/games_native_cache.inc`, the SDK family scan), not Test 102's
change. The library table gives the gate that fails for this program:
"terminal exits not resolved" (`docs/library-compat-world.md`, 170 titles
share it). The Diagnostics log does not name the gate; that reading is the
table's, made on the same program size. Shelved at the owner's word. A fix
would be work on the shared New reader's admission, outside the CD music
changes, and Toy Racer carries both sound drivers besides.

Open, in the order proposed to the owner (item 1 is done by the above):

1. The rest of the regression set on this same file, no new build: KOF,
   Mr. Driller, Tetsuman (its VMU in before the launch), Sega GT, and one
   Toy Commander play of 15 to 20 minutes for the count above.
2. A plan for what is left before this reader is the everyday one (written
   4 December as `cdda-coverage-plan.md`, toward every CDDA game). The plan
   of 29 November predates Tests 93 to 102. Left from it: the two owed rules
   (windows after repeated EDC failures; whose the timer is, by its
   registers) and the module for normal use (the test report and its
   gesture out, a stop page of its own). The auxiliary has 15 bytes free
   and the worker 224, so their order is a design question.
3. The US copy of Toy Commander onto the CD music reader (a K-UI change).
4. Bangai-O and Jet Coaster Dream 2, silent by design today.
5. Small: the three host checks that were stale before this test, the
   independent review of Test 99 that was stopped, and none yet of Tests
   100 to 102.
