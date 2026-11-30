# Test 94: the CD music reader takes AUDIO64's channels back after the game's sound

Status: packaged 30 November 2026 06:20 CST, delivered to the owner and run
on the console the same day (Console result). The music came back after
12 of the game's 14 takes in a 21-minute session. But the game's own
writes to the music's idle channels restarted the ring about 76 times,
and, by the counters and the owner's pause, those restarts most likely
used up the play's eight starts over and silenced the music until the
play changed. A module-only round: the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `b2748fb1cfe3`, for the
installed K-UI `8e1161da2808` (Test 91's). A test module, manual copy only,
not an accepted component.

The owner chose this round on 30 November 2026, after Test 93's result:
"proceed with channel 62 ... let's get this refined as possible."

## Baseline

- **K-UI:** `8e1161da2808` (`gui-lines.json`, installed).
  `tools/check_gui_lines.py --installed-has 72ffad13` passes on this source.
- **The CD music reader:** Test 93's (`cdda-background-test-93.md`,
  `77d257cadb52`, `e24ff6b4...28d5`), run on the console on 29 November
  2026. The PAL Toy Commander played its CD music under AUDIO64 1.80d.2 and
  its movies stayed smooth. But the game took channel 62 for its own sounds
  seven times in 17 minutes, and each time the music stayed off until the
  play changed. The ring also ran dry 15 times.
- **The source:** `b2748fb1` (the reader inputs). It sits on the change
  `e3e7c4df` and the test-only `43086450`, on Test 93's record `bef2517a`.
  Main is `31279870`, already merged.

## The change

One behaviour change, behind a new switch `TOY_CDDA_RETURN=1` (commit
`e3e7c4df`; it requires `TOY_CDDA_AUDIO64=1`). Test 94's recipe is Test
93's with it. Everything sits under `KUI_TOY_CDDA_RETURN` in
`src/loader/toy_cdda_output.c`, and MANATEE and NAMIHEI keep their paths.

- **Lent, not ended.** Under AUDIO64 a take (a port's playing byte not 0,
  or the channel keyed on with another address) still gives the channels up
  as before. It keys off what is still ours and never touches the game's
  channel. The play then stays SILENT with reason TAKE: it is lent.
- **The return.** At each look of a lent play (every sixtieth of a second),
  both ports' playing bytes are read. Once they have read 0 at every look for
  a second of TMU0 (781,250 ticks), the play goes back to OFF. The next
  heartbeat begins the ring again from where the drive stands, as after a
  drop. Takes and returns spend none of the play's eight starts over, and
  no return is limited in number.
- **The key-on, made as the driver makes its own.** AUDIO64's own play
  (0x93) keys a port off with one execute strobe, writes its registers, then
  keys it on. The driver's end of a one-shot clears the channel's key bit
  without a strobe, which leaves the channel keyed in the chip, and a key-on
  starts only a channel that is keyed off.
  - So every AUDIO64 key-on now begins with register 0 of channel 62 := 0
    and of 63 := 0x8000: a key-off strobe for both, with no loop bit and no
    address.
  - Then come the registers and the key-on strobe, as before.
  - With no loop bit, a game play of port 62 that lands behind this
    heartbeat's read and is cut short by a refused store can still be ended
    by the driver's poll (from 1.80d.2 it ends no port whose loop bit is
    set).
- **The timer's reason.** Under the switch a reason replaces a stale timer
  reason (CLOCK) too. The heartbeat records CLOCK before its bus work, and a
  heartbeat the bus refuses could leave it in a play that runs on; a take
  there must still be a take, or the play would not come back.
- **The report:** label TEST 94.
  - `CD O ST V ID RT N`: RT takes RING's place (the ring's place follows
    from the family). Its low half counts the returns; its high half sums
    the game's holds before them, each from the take's look to the last look
    that found a port playing, in whole steps of 2^16 TMU0 ticks (83.9 ms).
  - A return clears the reason and its detail: they are the present
    silence's.
  - `CD O HB LONG TICK KB SKIP`: LV is left out (its stores came out for
    room; MX gives the levels).
  - `tools/toy_cdda_report.py` reads both layouts, names the ring's place by
    family (and says so where the family is 0), and gives returns, holds,
    takes without a return and rings run dry a minute.

### How it was made

- **A study** (workflow `wf_110bee97-238`, four agents):
  - the driver's side, on the model with the owner's 18 standalone images
    read in place;
  - the code design and its room;
  - why the ring ran dry;
  - a critic who checked all three and wrote the spec.
- **An implementation** in its own worktree, from the spec.
- **An independent review** (workflow `wf_a349a05b-fec`): four lenses, each
  finding checked by a sceptic. Fourteen findings, none blocking. Thirteen
  were confirmed (three minor, ten notes) and one refuted.
- **The amendment.** The implementation was amended for the review: the key
  strobe moved into the key-on (it had followed the OFF path's wipe, a wider
  window, and missed a game one-shot inside the prime), the CLOCK reason,
  and the tests and the tool.
- **A second review** of the amendment (workflow `wf_f3a52d36-df4`):
  two lenses (the key-on against the chip and the driver; the tests, the
  mutations and the tool), each finding checked by a sceptic. Five findings,
  none blocking: four confirmed as notes, one refuted.
  - The key-on race is the same class as Test 93's, two stores wider: the
    ring's first register lands on 62 at the 37th of AUDIO64's 38 key-on
    stores, the 35th of 36 before (a run over the 18 images, 504 cases). The
    first build's wider ring-start window is gone. The scenario's comment
    said "unchanged"; corrected in `dee9c514` (comment only).
  - On the chip: MAME's KYONEX runs over every slot, and its non-loop end
    leaves the envelope unreleased, which the strobe covers; in flycast a
    natural end releases, and the strobe does no harm. Our two stores inside
    another port's 0x93 or 0x9C start that port at the same instruction, or
    at most early with its registers complete (model).
  - The RETURN mutations do not include mutants for every amended scenario
    (the wrap, the lent key-off retry, the other families' takes).
  - `toy-cdda-output-mutation-check` stops at its first way (100), whose two
    known survivors fail it, so make alone never reaches way 11111
    (pre-existing): the ways are run one by one.
  - The tool still reads a family-0 slot's ring as a place of the table's and
    its AT/TM as a MANATEE count, as both tools did before.

### What the driver does (the study, on the model)

- **0x93 (play a port):** the port's playing byte := 0xFF first, then
  register 0 := 0x8004 (a key-off strobe), the registers, register 0 :=
  0xC004 (the key-on strobe). It takes 56 to 60 instructions.
- **The poll's end of a one-shot:** the position it reads stands still at
  two visits (and, from 1.80d.2, the loop bit is clear). It then writes
  register 0 := register 0 & 0x87FF with no strobe, and the playing byte :=
  0.
- **A group play (0x9C):** it writes register 0 keyed on without a key-off
  strobe first, so a port the music holds keyed on does not start the game's
  sound (Known limits).
- **The port's choice is the game's.** Toy Commander gives out the lowest
  free port (`cd-audio-corpus.md`), so it reaches 62 only when 0 to 61 are
  busy.

### Room

| | Test 93 | Test 94 |
|---|---|---|
| Worker text | 46,612 | 46,716 |
| Worker rodata | 2,516 | 2,512 |
| Worker bss | 21,312 | 21,312 |
| Worker free (stack limit minus bss end) | 96 | 0 |
| Text slack | 7 | 3 |
| Module bytes | 349,228 | 349,292 |

Under the switch the dead stores come out: the frames of silence (their slot
holds RT), the MANATEE 2 mixer shadow, and the three LV stores. The stack
limit stays at 0xac111400. The output is 296 bytes deep; the auxiliary
1,040/1,096 of 1,776, as in Test 93.

### Scope

No K-UI source, no installed reader recipe and no other Toy suite recipe
changes (Verification). The suite number for the sounding builds moves from
93 to 94 (`retail-toy-test-94.kui`). The MANATEE driver check gives Test
93's lines on its 28 images.

## Console test

The decision it answers: does the music come back in Toy Commander's
missions after the game has used one of its channels, without harm to the
game's own sounds, movies, saves or launch? And how often and for how long
does the game hold the channels? A regression is answered by going back to
Test 93's file, not by another change.

- Test 93's file is in CONTROL/ for going back only. Its console result is a
  day old: there is no control launch.
- The runs:
  - the PAL Toy Commander, 20 to 30 minutes, with two missions or more, a
    pause or two, and a VMU save and load;
  - a repeat launch of 2 to 3 minutes;
  - Mr. Driller for 3 minutes.
  - Virtual VMU Off, Background loading New (X), CD music On, a real VMU in
    port A.
- Check executable on the PAL Toy Commander: Diagnostics names the reader's
  build and payload CRC32.

What the report answers:
1. The returns (RT's low half) against the takes (TK), and whether the owner
   hears the music come back.
2. The mean hold: RT's high half times 83.9 ms over its low half; and takes
   a minute.
3. The game's sounds: an effect missing, cut or garbled, or a short sound
   repeating on one side.
4. Rings run dry a minute of music, against Test 93's 1.86 a minute.
5. LOST, CLK, DRP and the AT/TM ratio as in Test 93; the movies and the
   saves.
6. Launch timing, first and repeat (Test 93: 6,547 and 5,072 ms).
7. Mr. Driller unchanged: TK 0, RT 0, no restart, about 6.4% rebuilt.

## Console result

The owner's files of 30 November 2026, in
`docs/evidence/cdda-background-test-94/console-2026-11-30/`:
- `STREAM.TXT` (3 of 100 slots, ID `2C59AECE...D6F3`);
- two timing files (`T94/`): the first Toy Commander launch and Mr.
  Driller. The repeat launch's file was not kept: a launch settings file
  was copied in its place, and the next launch overwrote it.
- `last-launch-a.txt` and `-b.txt`;
- the Diagnostics photograph (the newest lines, not the reader's line). The
  launch reports and timing files name the module instead: build
  `b2748fb1cfe3`, CRC32 `71577FB9`, K-UI `8e1161da2808`.

`listing.txt` and `reports.txt` are `tools/toy_survey.py read` and
`tools/toy_cdda_report.py` over the report file. The owner's words:
- "Think I screwed something up and copied the wrong file somewhere..
  Which launch timing am I missing? I copied "Launch settings A" on one of
  the runs instead."
- "Also it seems like at some point the Toy Commander audio dies. One of the
  times I pressed pause and then unpaused, the music came back briefly."

| Slot | Game | Time | Music | Takes / returns | Key-ons | Restarts (dry) | Registers put back |
|---|---|---|---|---|---|---|---|
| 000 | PAL Toy Commander | 1,277.5 s | 184.4 s | 14 / 12 | 106 | 85 (8) | 160 |
| 001 | PAL Toy Commander again | 260.9 s | 67.0 s | 2 / 2 | 24 | 19 (3) | 55 |
| 002 | Mr. Driller | | 80.9 s | 0 / 0 | 3 | 0 (0) | 0 |

What the slots show:
1. **The return works.** In slot 000 the music came back after 12 of the 14
   takes; before the other two, a pause, a new play or the save came first.
   In slot 001 it came back after both. Both Toy Commander sessions were
   playing at their save. The game held the channels 54.4 s in all before
   the 12 returns (4.53 s a time), and 7.0 s before slot 001's two (3.52 s
   a time). With the second of free channels, the music was gone about 5.5 s
   at each take: 14 times in 21 minutes.
2. **A new cause of restarts.**
   - Slot 000 began its ring again 85 times. Only 8 of those were dry
     rings, 1 a key the driver dropped, and none a clock fault or a lost
     guard.
   - The output restarts in only two other places: a ring that lost bytes
     in a fill, and a look that finds the plane's address, the loop's end or
     the pitch changed under a ring that runs. A changed register is written
     back, and the ring begins again (`toy_cdda_output.c`, the RUN loop's
     fix-up).
   - 160 registers were put back. Test 93 put back none, because there the
     first take ended the play's music.
   - So the game wrote to its idle ports 62 and 63 while the music played on
     them, about 76 times: its live parameters (the driver study: pitch
     0xAC/0x98, level 0x96, pan 0x97 and send 0x95 write the channel as well
     as the template). Each write the output saw cost a short break.
3. **Why the music dies, most likely.**
   - Each of those restarts counts against the play's eight starts over
     (REARMS). The ninth ends the play's music (reason 7, a key dropped too
     often) until the play changes. A pause and a resume change it: the
     resume begins with the count at 0.
   - That matches the owner's "the audio dies" and "pressed pause and then
     unpaused, the music came back briefly". Dry rings, drops, clock faults
     and lost guards are the other ways to the limit, and they are too few
     here (8 dry rings spend none of it, 1 drop, 0, 0).
   - The report saves only the present state (playing at both saves), so it
     does not show the silence itself.
   - Less likely: a game sound on 62 that runs for minutes (a loop), which a
     pause would also stop. Its take would show as one of the two takes
     without a return.
4. **Less music than in Test 93:** 184 s in 21 minutes, against 483 s in 17.
   The restarts, the silences at the limit and the holds all cut it. How
   much time the CD music itself was paused is not in the report.
5. **The dry rings:** 8 in 184.4 s (2.60 a minute) and 3 in 67.0 s (2.69),
   against Test 93's 1.86 a minute. The card rebuilt 7.0% and 6.8% of
   blocks, with about 5 re-reads a second of music.
6. **The clock:** TMU0 ran −2,467 ± 2 parts in a million against the chip
   over 1,277.5 s, and −2,480 ± 8 over 260.9 s. The output corrects −2,483.
7. **The driver** dropped a key once (DRP 1). No guard line was lost.
8. **Mr. Driller** is as in Tests 92 and 93: MANATEE 2, no restart, no
   take, 6.4% rebuilt, 18 re-reads in 80.9 s.
9. **Launch timing** (K-UI action to handoff):
   - Toy Commander's first launch: 6,301 ms (Test 93: 6,547);
   - Mr. Driller: 6,725 ms;
   - module load and verify: 393 to 397 and 339 to 359 ms;
   - the repeat launch's file is missing (above).
10. **The game's own sounds were intact,** and the owner did not notice short
   breaks, in the owner's words the same day: "Yeah other sound effects were
   fine. I don't think I heard any short breaks but I wasn't fully paying
   attention it seems". About 76 restarts with no breaks heard would fit
   restarts that came in bursts: the eight starts over would then go in
   seconds and leave the music off, rather than spread out as breaks over
   the session. The report keeps no times, so this is an inference.

**Next.** Keep the music from dying when the game writes to the idle
channels. The smallest change would let such a restart spend none of
AUDIO64's starts over, as Test 93 did for drops a second and more into a
ring. A better one would not restart at all where only the level, pan or
send changed, or would find two ports the game leaves alone. Which
registers the game writes, and how often, is not in the report. The worker
has no room left to count them, so room comes first.

## Known limits

- Host and linked results, not a console result. The model ran each
  standalone image's own play and poll, but no game command or SDK INIT.
- **The key-on race** (since Test 93, two stores wider: the ring's first
  register on 62 is the 37th of AUDIO64's 38 key-on stores, the 35th of 36
  before). A game play of port 62 that the driver runs after the key-on
  heartbeat's read, before that store, is overwritten by the ring's first
  register, loop bit set. The poll then
  never ends that port, and the music stays off until the game stops or
  replays it. Reading the playing bytes again just before the stores would
  narrow the window, not close it; it costs 84 bytes or more, against 0
  free.
- **A group play (0x9C)** of a port the music holds keyed on does not start
  the game's sound: the effect is lost, and the play is lent until the
  game's port ends. The single play (0x93, 0xAD) is not affected. Whether
  Toy Commander uses group plays on its ports is not known.
- A game loop on 62 or 63 that is never stopped keeps the music off until
  the play changes. In the five early builds (1.80a.3 to 1.80c.2), a stopped
  loop whose position never stands keeps its byte at 0xFF (model only).
- A driver restart while lent keeps the play silent until the play changes.
- Chip unknowns: the key state after a one-shot ends, how KYONEX reads back,
  release times.
- RT counts returns, not what is heard, and truncates each hold to whole
  steps. The report keeps only the present silence's take detail.
- After a take during a prime, the player's one-second hold bound can refuse
  the return's hold; the ring then lags the drive by up to about 0.1 s.
- The dry rings are unchanged. Their measurements are deferred for room
  (`t94study`: clustered re-reads in play are the likeliest cause).
- The worker has 0 free bytes: the next change needs room found first.
- `toy-cdda-output-mutation-check` stops at way 100 and so never reaches
  way 11111 by make alone: ways 100 and 110 fail on two old mutations ("NAMIHEI's count by the first measure", "the drive reckoned
  from a count older than the player's last visit"). They are caught only
  with the spare ring, and fail the same way at `bef2517a`.
- `tests/test_asm_audit.py` fails as at `eb9662c8`, at
  `src/apps/games_retail.c:46` and `:131`, from Main.

## Verification

On a clean checkout of `b2748fb1` (`tools/verify94.sh` of the session's
scratchpad, from Test 93's; `docs/evidence/cdda-background-test-94/summary-module.txt`),
the Test 94 recipe with `BUILD_ID=b2748fb1cfe3`:

- The module builds, 349,292 bytes; the worker has 0 free bytes (3 bytes of
  text slack); two builds from nothing are byte-identical (`c04c0119...49cb`).
- Pass: `toy-wire-linked-check`, `toy-cdda-parts-check`,
  `toy-wire-package-test`, `toy-wire-save-host-test`, `toy-wire-host-tests`,
  `toy-wire-integration-host-test`, `toy-cdda-drive-host-test`,
  `toy-survey-mixed-pad-host-test`, `toy-cdda-card-host-test`,
  `toy-cdda-card-quiet-check`, `toy-cdda-window-host-test`, and:
  - `toy-cdda-report-tool-test` (new): the formatter's 8 slots read as
    expected, and Test 93's console `STREAM.TXT` reads as its recorded
    `reports.txt` (307 lines);
  - `toy-cdda-output-host-test` in seven ways: the six before with their
    counts (1,701,712,379 / 1,689,080,258 / 2,391,167,656 / 1,672,211,304 /
    1,662,789,012 / 2,720,894,385 checks), and way 11111, with RETURN,
    2,792,884,222 checks.
- With the owner's sound-driver files, read in place and never copied:
  - `toy-cdda-output-audio64-take-check` (new): each standalone image's own
    0x93 of port 62 takes the play, and its own poll's end gives the channels
    back 60 heartbeats later (RT `00170001`, both planes keyed on at one
    strobe, reckoning within 1 frame), on all 18;
  - `toy-cdda-output-audio64-check`: 24 images, 18 admitted and 6 refused, as
    Test 93;
  - `toy-cdda-output-driver-check` (28 MANATEE-lineage images, lines as Test
    93's) and `toy-cdda-manatee-read`.
- Mutations at way 11111 (`tests/test_toy_cdda_output_mutations.py`): the 32
  of RETURN's code and the 59 of AUDIO64's (RETURN's among them), all caught.
  The implementer's full run on the same tree: 11111 269 of 269, 1111 239 of
  239, 111 221 of 221, 110 215 of 217 and 100 195 of 197 (the two
  pre-existing survivors, Known limits).
- `tools/check_native_test_vga.py` on the module the package carries
  (identical to `retail-maple-observe.kui`), `make test-game-vga`,
  `make test-toy-test-switches`.
- `tests/test_asm_audit.py` fails as at `eb9662c8` (Known limits).
- Test 93's recipe without the switch, at Test 93's build ID, against Test
  93's delivered parts: the auxiliary (code and relocations), both residents,
  `worker.bin` and the SD profile identical; `native-worker.bin` differs in
  one byte (the suite number's digit, `3` to `4`), its relocations in 36
  bytes, the stage in 37.
- The switch on against off at one build ID: only `native-worker.bin`
  (49,248 to 49,344 bytes), its relocations (6,408 to 6,392) and the stage
  (340,972 to 341,036) differ.
- Byte-identical to the builds before the change (`abcb2fac`'s): the
  installed reader (`f8807cb16561`, `9dc59fc4...7fd0`), Test 83
  (`06fbddcc...78dc`), Test 84 (`a629ed21...89ed`) and the no-sound build
  (`43d9c8be4c02`, `05e0a519...6b5c`).
- `config/distribution.json`'s reader inputs (`7e3f9ec3...dfbe9`) match
  `--print-reader-inputs` at `b2748fb1`; the later comment commit
  `dee9c514` changes no reader input.
- The installed K-UI's admission, compiled from its own sources at
  `8e1161da2808`, admits the packaged module and the control as the CD music
  reader (`owner-admission.log`). `check_gui_lines.py --installed-has
  72ffad13` passes (`check-gui-lines.txt`).

## Package

`KUI-CD-Music-Reader-Test-94-30NOV2026-0620-CST-b2748fb.zip`, 419,873
bytes, SHA-256 `67c18c0e655d2ab4bf9fa1b09531708d6d699ab3baf4e31e653df73ca8ff36a0`.
Its README, inventory and checksums are in
`docs/evidence/cdda-background-test-94/` with the module. The study's four
reports are in `study/` (`driver.md`, `design.md`, `dry-rings.md`,
`spec.md`), and the two reviews' findings and verdicts in `review/`.

| Path | Bytes | Build | Payload CRC32 | SHA-256 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` (replaced) | 349,292 | `b2748fb1cfe3` | `71577FB9` | `c04c0119359279e6f8afe9e137478aaf91fc795e6529c6e0c812518fc0d049cb` |
| `KUI/SURVEY/STREAM.TXT` (replaced; blank, 100 slots, ID `2C59AECEFED3F76A74E25E27DB01D6F3`) | 154,112 | | | `04b05ae2114dc35b19aa66cfd2fadb173c1ff46370734b5dab8acb3a09d64c09` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (Test 93's, for going back only) | 349,228 | `77d257cadb52` | `F6D22CE8` | `e24ff6b4b542ae2bfb4d5f63d866c8a7e6dcea1e2b14c8daa206367be2fd28d5` |

Recipe: Test 93's with `TOY_CDDA_RETURN=1`, `BUILD_ID=b2748fb1cfe3`, target
`retail-toy-test-94.kui`, packaged as `retail-native-cdda.kui` (the inventory
has the whole line). Retained: the K-UI `8e1161da2808`, the owner's
`retail-native-dual.kui` (still Test 90's no-sound test file in the problem
report of 29 November; the README says so), the adapters and everything
else. No K-UI, updater package, game data or user data.
