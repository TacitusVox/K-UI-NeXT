# CD music in normal use: what the study of 29 November 2026 found, and the plan

Updated 4 December 2026: the order from here on is in
`cdda-coverage-plan.md` (after Test 102; the owner's "I want to eventually
cover all CDDA games"). This document's findings and decisions stand.

Status: host study and plan, 29 November 2026. Part 1's first round,
Test 91 (the K-UI route and the CD music reader), was delivered the same
day (`cdda-background-test-91.md`), and Test 92 (the standing-stream rule,
module only) after it (`cdda-background-test-92.md`). Test 93 is step 4's
first AUDIO64 round (`cdda-background-test-93.md`): the owner did not
object to taking it before the EDC-failure and timer-register rules. Test 94
gives the music its channels back after the game's sound on them
(`cdda-background-test-94.md`). The
table's numbers below are the plan's own, not the delivered tests'.
The owner answered the decisions the same day (The owner's decisions):
- a separate CD music reader, Virtual VMU Off first;
- the menu change;
- manual-copy only (until 27 December 2026; now in every release);
- raw tracks only;
- AUDIO64 before Virtual VMU On.

Documentation only: no source, recipe or delivered file changed.

The study was a multi-agent workflow run, `wf_e261697d-029`. It had four
reviews, and an independent sceptic checked each claim of each review.
A plan agent then wrote the plan from the four reviews as corrected, and
a completeness critic read that plan. All of it, as returned, is in
`docs/evidence/cdda-normal-use-study-2026-11-29/`:
- `weight.md`, `heartbeat.md`, `reach.md` and `card.md`: each review's
  report, its claims and the sceptic's verdicts;
- `plan.md`, the draft;
- `critique.md`, the critic's gaps.

This document is the plan as I made it from those parts. It follows the
critic where the critic is right, as the table at the end shows. Where I
go beyond what the study reviewed, it says so ([mine]).

Labels, kept apart throughout:
- **[console]**: the owner's reports, as decoded in the repository;
- **[owner]**: the owner's word;
- **[host build]**: builds, `nm` or disassembly, reproduced by at least
  two agents unless it says otherwise;
- **[code]**: reading the source;
- **[host model]**: arithmetic over recorded data;
- **[doc]**: a quoted record;
- **[inference]**: reasoning, not checked against anything.

No game executable was on this machine. Nothing here is original-backed.

## Short answer

1. **Test 90's doubled card repairs come from Test 90's own timer
   study.** The cause was attributed; Test 91's round confirmed it by
   elimination with one control launch of Test 89's file (both files 6.4%
   in Mr. Driller, `cdda-background-test-91.md`). See The card errors.
2. **Step 5 is not a move of the player into the reader that ships.**
   - Room: the installed worker has 384 bytes free beside the virtual
     VMU, and the music needs about 11 KB there.
   - The music's card path: the installed read-ahead cannot carry it.
   - Reports: every CD music build depends on the Toy worker's report.

   See Why step 5 is not a move.
3. **Proposed form: a CD music reader.** It is the stream reader that
   every music and movie test has run on, made into a module of its own.
   K-UI chooses it when CD music is On with Background loading New. The
   installed `f8807cb16561` module stays as it is for CD music Off.
   - **Part 1 [mine]:** CD music with Virtual VMU Off, on the Toy worker
     of Tests 85 to 90. About 5 console rounds, 5 to 8 with regressions.
   - **Part 2:** CD music with Virtual VMU On. About 4 to 6 more rounds.
4. **This amends the roadmap's step 5**, which said "into the
   Background module that ships". Until the two readers converge there
   would be two Background readers. That needs the owner's word, and so
   do the menu change, the audio's byte repair and the updater question
   (Decisions).
5. **What sets the pace** is console rounds, one behaviour change each,
   and the owner's decisions. Faster building does not shorten it
   [inference].

## The card errors of Test 90

From Test 85 to Test 89 the music's rebuilt blocks were 5.5–6.7% in
every game. In Test 90 they were 8.8–12.1% [console].

**What the two counts are** [code]:
- **Rebuilt.** A block's 514-byte frame (512 data bytes and the CRC16)
  arrived with exactly one data byte lost, and the CRC16 supplied it.
- **Read again.** Anything worse: two lost data bytes, a lost CRC byte,
  or a refusal. The stream stops there, the low reader reads that block
  by programmed transfers (1.22 ms), and a new stream starts behind it.

**Where a byte is lost** [code]. Only where the SCI receiver overruns:
- at the end of every DMA run, by design (the SCI stops on a whole byte
  only by overrunning);
- wherever a bus hold longer than about one byte time (0.64 µs) falls
  while a run receives.

One byte lost per 8 KiB run sets a floor of 6.25% of blocks. That floor
holds only for streams without bursts of cuts: KOF's own bursts take it
below 6.25% (`card.md`, sceptic C4) [code, console].

**Why the study is the cause:**
- **The only code difference.** The delivered Test 89 and Test 90
  modules differ at run time only in two places [host build]:
  - the worker's output: the timer study and its report row;
  - the boot stage's VGA code.

  Their auxiliaries are byte-identical, and the low residents differ
  only in the build string. Two agents rebuilt both modules byte for
  byte (`card.md`, C5, C11 and C15). For Mr. Driller, ChuChu Rocket and
  Tetsuman, which are not in the VGA catalogue, the study is the only
  run-time difference on any cable.
- **Where its reads fall.** Test 90 is the first build to read the sound
  chip after the fill. That is three G2 reads at the moment a
  just-restarted card run is still receiving: runs restart inside the
  fill's visits and last 5.24 ms [host build, disassembly; code].
- **One byte a run.** The excess above the floor is +19.0, +19.9 and
  +19.6 rebuilt blocks a second in those three games. That is about one
  extra lost byte for each run begun in a fill, 0.77–0.90 [console,
  arithmetic].
- **The cable did not change.** Test 90 ran on composite cables
  [owner, 29 November: "test 90 was on regular yellow-white-red cables
  ... VGA died this morning when the TV died"]. VGA is not a difference
  between Tests 89 and 90.
- **Nothing else at the console changed.** The game's own reads are
  the same to the block in both tests: ChuChu 11,621 blocks with 245
  overruns, KOF 10,532/217, Mr. Driller 203/2. CRC failures are 0 and a
  programmed block still takes 1.22 ms [console].
- **Bus holds at random times are excluded.** To lose 19.5 more bytes a
  second at random times would take about 165 holds a second, and those
  would hit about 5% of the game's own block receptions. Yet the game's
  overrun rate stayed at 2.06–2.11% [inference from console counts].
- **It has happened before.** In the FTP's SCI card stream, the music
  player's G2 reads of the sound chip made the card DMA fall behind:
  about 78 more retries a second (`docs/HANDOFF.md`, `docs/ftp.md`)
  [doc].

**Not established:**
- How long one AICA read holds the bus.
- Why KOF's rise is about half the others' (model only).
- Most of the visit-time rise.

**Consequences:**
- The study comes out in the next build. Its question is answered (no
  chip timer reads back as a count, so step 4's clock is TMU0
  corrected), and it is the cause.
- One launch of Test 89's file in that round, in the same session, is
  the control. It should read about 6.2–6.6% rebuilt and at most 0.3
  re-reads a second in Mr. Driller (`card.md` (d)).
- **Rule F1, for every later build and for AUDIO64's design: no G2 read
  while a card run may receive.** Keep every sound-chip read before the
  heartbeat's first card visit, as Test 89 did, or start the run only
  after the heartbeat's last G2 access.
- The 6.25% floor itself can only be lowered by changing how runs end
  (F2 to F4 in `card.md` (d)). Each would be one change to the shared
  `toy_wire_stream.c`, with Toy Commander's window compared too. They
  are not proposed now: repairs cost about 0.5 ms of CPU a second.

## Why step 5 is not a move

### Room [host build]

| | Installed `f8807cb16561` | Test 90 |
|---|---:|---:|
| Worker room (72 KiB span) | 384 | 64 |
| Virtual VMU code in the worker | about 13.1 KB, plus about 2.4 KB in `vmu_native_passive.o` | compiled out |
| Auxiliary code free | 1,888 of 8,192 | 288 |
| Auxiliary context page free | 3,128 | 32 |
| Auxiliary stack: deepest path with its gate, of usable | 964 of 4,080 | 1,052 of 1,776 |
| Arena | 196,608: the block cache, 384 blocks | 184,320: staging, window, stream, tables, keep, a 32 KiB ring; about 52 free |
| New low resident | 32 below its stack | Test 66's sliced reader, 772 bytes larger |

- **The music in Test 90's worker is 11,301 bytes:**
  - the output: 6,968 text, 67 rodata, 444 bss;
  - the player: 1,838 text, 136 bss;
  - the card side: 504 text and 1,344 bss, including the 1,312-byte
    mail.

  Two independent links of the installed worker with Test 90's three
  music objects overrun by 10,912 and 10,944 bytes, about 11.1 KB with
  the real helpers (`weight.md`, B3).
- **The virtual VMU paid for the music.** Every Toy suite build
  compiles the virtual VMU out, apart from Test 82's `TOY_WIRE_VMU`
  composition (`weight.md`, A12).
- **What the Toy report takes.** In a VMU-off worker the Toy report and
  its scaffolding take about 6 KB that a module for normal use would
  not need (`weight.md`, A15) [inference from host-build sizes].
- **The study is bigger than recorded.** It is 244 bytes of code and
  60 of state, not the 192 bytes of room recorded.

### The card path [code; host build]

- **The audio rides the Toy reader's stream.** That is Test 81's wire
  stream, Test 84's hook and Test 66's sliced low reader.
  - `toy_cdda_aux_card.inc:33-35` stops the build without the hook, the
    timer, the clean switch and `KUI_SCI_STREAM_TOKEN_SLICED`.
  - `TOY_WIRE_STREAM` compiles only in Toy suite mode 66
    (`native_readahead_layout.h`).
- **The production auxiliary refuses the sliced profile.**
  `native_readahead_aux.c:31-33` stops the build if it is set.
- **The installed read-ahead cannot fetch the audio.** It only
  continues the card stream that is open: in optional work it never
  seeks and never sends a card command (`native_readahead_aux.c:376-466`).
  The audio is 176 KB/s from another place on the card.
- **The card-side room is short** in the installed auxiliary: HOOK and
  CARD take 1,972 bytes, against 1,888 free. The stream would add about
  6.4–6.7 KB.

### The report and the heartbeat [code; host build]

**The report.** Every CD music build needs `TOY_WIRE_SAVE`, through
`SURVEY_MIXED_PAD` and `CDDA_ROOM`, and `SAVE` refuses `TOY_WIRE_VMU`
(`Makefile.vmu-native-toy-suite`). The report stage claims a slot only
in reader-only mode (`toy_survey_stage.inc:103-104`).

**The heartbeat** comes from the worker's controller completion, about
60 a second. The delivered Test 90 worker calls the music from two
sites:
- the fast completion of controller-only batches (`8c10457e`);
- the reader-only mixed completion (`8c10461c`), under the Toy switch
  `SURVEY_MIXED_PAD`.

Both run in Toy builds: `controller_prepare` makes an exception for
reader-only builds (`vmu_native_passive.c:2209-2211`, 2272). The reach
sceptic's "only the mixed site can run" is corrected by the plan, by
the critic, and by me against the code. Which site served each console
session was not counted.

The VMU-On completion of batches that carry the virtual card's traffic
has no music call and no read-ahead TICK (`:2670-2770`) [code].

## The forms step 5 could take

| | A: in the reader that ships | B: a lease for music alone, now | C: a CD music reader |
|---|---|---|---|
| Where | The installed Background module's worker, auxiliary and residents | An image in the Background arena plus a lease of its own on the other routes | The stream reader of Tests 76 to 90 as a module of its own, chosen by CD music On. The installed module untouched |
| Room | About 11 KB worker, about 6.5 KB auxiliary, 772 bytes of low resident. Only the 192 KiB cache can give it, which changes ordinary loads for every game | About 60 KB from each game's pool (more than half of it the ring), plus a low-resident change (`weight.md`, D1) | Part 1: none, on the Toy worker. Part 2: an image of its own, about 11–12 KiB (Part 2) |
| Card | A new audio path in the installed reader: it would have to seek in optional work, which it never does | As A or C, and on the Standard routes the resident has no SCI route at all | The audio card path the console has run, in five games at length |
| Heartbeat | As now | Not proven. Every native GD call and SCI visit runs with SR.BL set, and the output refuses to run then. Mr. Driller sends about 0.3 drive calls a second during music (`heartbeat.md`) | As now |
| Checkpoint | Changes `f8807cb16561` | As C, plus a fifth memory configuration with its own proofs | Leaves `f8807cb16561` byte for byte |
| Cost to the owner | Its own host study, and at least two more rounds before music plays again in a module | Step 6's design, not step 5 | Two Background readers until they converge; the menu change; the decisions below |

**Why C.**
- It is the only form that fits without a new layout of the shipped
  reader.
- It keeps the checkpointed reader byte for byte.
- It uses the one audio card path the console has run.
- It is the FMV plan's own convergence: its decision 7 is "a new module
  file that a changed GUI routes to" (`fmv-stream-reader-plan.md`). The
  owner asked of that reader on 16 November: "remember this is a CDDA
  game so I need that to be universal as well".

If the stream reader's ordinary loading proves as good as the block
cache's, it can later replace the installed reader (that plan's decision
5) and the two become one again [inference].

**What C costs, stated plainly** (the critic's gaps 4 to 7):
1. **Two Background readers to maintain and accept** until they
   converge. Loading then depends on the CD music setting: the window
   with it On, the 192 KiB block cache with it Off.
2. **Cooked images get no read-ahead with CD music On.** The window
   opens only raw-sector cursors (`toy_movie_ahead.inc:202`,
   `toy_wire_ahead.inc:366`), and a cooked image has no parity for its
   repair. The owner's image formats are not recorded.
3. **The audio's byte repair.** The stream hands on an audio block with
   one lost byte rebuilt from its CRC16. That leaves about 8 bits of the
   CRC as a check on that block [inference]. For game data through the
   window, the rebuilt byte must also agree with the sector's Mode-1
   parity and its EDC (`toy_wire_ahead.inc:30-41`, 373-474;
   `mode1_erasure.c`). The roadmap's shared lesson for the low reader is
   to reject lost-byte receptions and read again. This is the owner's
   decision.
4. **Outside the updater.** A new module file is a valid software path
   for the GUI's read wrapper (`update.c:108-131`), so manual-copy ZIPs
   work. But it is not in the updater's member catalog
   (`include/kui/update_catalog.inc`, compiled into K-UI), which the KUP
   and release tools require (`tools/update_build_modules.py:262`,
   `tools/update_release.py:82`). Nor is it in the problem report's
   module list (`problem_report.c:135-141`).
5. **A menu change.** K-UI's Games options page (`shell.c`) is excluded
   without the owner's word.

## The plan

Rules for every build:
- Merge current Main first. Run the host checks, including
  `make test-game-vga` and `tools/check_native_test_vga.py`. The VGA
  stage stays in every build; no VGA test is asked of the console.
- One behaviour change per source commit, with a console comparison
  before the next is stacked. Evidence and documentation commits stay
  separate.
- Deliver module-only manual-copy ZIPs, with
  `check_gui_lines.py --installed-has` and a README asking for the first
  line of the Diagnostics page. A K-UI build follows the One K-UI rule.
- Rule F1 (above).
- No title-specific opt-in.
- Every round:
  - copy `launch-timing.txt` after each launch;
  - say which file was on the card for each launch;
  - run extra games only on the round's control file.

### Part 1 [mine]: CD music with Virtual VMU Off

**What it is.** The music as Tests 85 to 90 ran it: the Toy worker, with
the virtual VMU compiled out, on the stream reader. Saves go to a
physical VMU, as Tetsuman's did in Test 90. K-UI refuses CD music On
with Virtual VMU On, and gives the reason, until part 2.

**Why it comes first:**
- It avoids every open limit of the installed worker beside the stream
  (`toy-wire-stream-test-82.md`, Known limits 1 to 8).
- It needs no image move, no A1 twin, and no round of the installed
  recipe on this source.
- Every Part 1 round also counts for Part 2, apart from the Toy worker's
  own packaging.
- Section 2's separate requirements stay separate: music with the VMU
  Off and music with it On.

The study did not review this split. Its facts are the study's. The
staging is my own.

**The cost to the owner** [inference]. While CD music is On, the
virtual card's saves for those games are not the ones the game sees: a
physical VMU's are.

| # | The one change | What the round asks | Games |
|---|---|---|---|
| 91 | The standing-stream rule: a stream that has stood still for a time is ended, and its sectors kept. The study comes out and Test 89's `CD W` row comes back, which reverts to Test 89's measured behaviour (the plan's argument) | Does the music keep up as before, and does the card error rate come back to Test 89's? One control launch of Test 89's file | Mr. Driller, ChuChu Rocket, KOF; Tetsuman with its VMU in before launch |
| 92 | The rule after repeated EDC failures: stop opening windows after a few in a row have failed | Nothing heard or seen changes | As 91 |
| 93 | Whose the timer is, by its registers: the borrowed timer checked against what the stream left, and the wait's clock | As 92 | As 91 |
| 94 | K-UI: CD music On with Background New and Virtual VMU Off selects the CD music reader (93's module under its own name, report kept), and gives the reason where it cannot. Toy Commander and MDK2 keep their adapters. The module is added to Diagnostics and the problem report | The route and its reasons | An admitted game, a refused one, Toy Commander or MDK2, and CD music Off unchanged |
| 95 | The module for normal use: the test report, its gesture and the `STREAM.TXT` writes out; a stop page of its own; a launch-time reason in Diagnostics | Acceptance (below) | 91's games |

- **The owed rules.** 91 to 93 are the rules the FMV plan owes "before
  the reader is anyone's default" (`fmv-stream-reader-plan.md`, What the
  reviews add, and the standing stream of Test 77's Known limit 1).
  - The critic searched the Test 83 to 90 write-ups and the stream
    sources and found none of them closed; so did I.
  - Their order among themselves is open.
  - The report with a command pending (Test 80's Known limit 6) goes
    with the report in 95.
- **95's acceptance:**
  - launch, and music through loading;
  - a save to the physical VMU, a power cycle and the reload;
  - first and repeat launches against the installed reader with CD
    music Off, in the same session. K-UI-to-bootstrap is taken from
    `launch-timing.txt`; bootstrap-to-game is timed by video of the
    progress captions, because the bootstrap has no phase capture of
    its own;
  - the actual GUI, and the module path, build and payload CRC.
- **The report's room.** Test 90's report is 1,007 of its 1,012 bytes
  at its widest. 91 gives back the study's row. Each later round says
  which rows it drops or adds.

### Part 2: CD music with Virtual VMU On

The plan's builds 91 to 93, as the critic corrected them. These are
design gates, not yet a build list.

- **The music into an image of its own in the arena.** The room is not
  free. The first 150,528 bytes of the arena are also Toy Commander's
  verified-resume staging (`toy_wire_ahead.inc:116-117`, 152-163;
  `toy_resume_verify.inc`). Shortening the window moves requests of 56
  to 60 sectors to the large-request path for every title, which is a
  second change.

  The design must name one source of room, for example:
  - Toy Commander's verified resume left out of this module (Toy
    Commander keeps its adapter with CD music On);
  - the staging capped below the image;
  - the 0x51000 lease, which New (X) takes with a session descriptor
    (`native_background_route.h:22-23`), with its session controls and
    the pools the quarter rule then refuses.

  It must also give:
  - static asserts that every part of the arena is disjoint;
  - the stage's proof of the image's entry and bounds, with its
    relocation and the I-cache flush;
  - the address alias each moved object keeps, the uncached state and
    the mail on its proved lines;
  - the interface the installed worker will reuse.

  The gates: the linked call-site and stack-bound tests through the
  image, `toy-wire-linked-check`, `toy-cdda-parts-check`,
  `make test-toy-test-switches`, the VGA checks, the package test on the
  packaged bytes, the report test, two builds from nothing, and both low
  residents equal to Test 90's apart from the build string.
- **The report written by the image**, not by the Toy worker. It moves
  about 4 KB, which shortens the window again unless the room comes from
  elsewhere.
- **The installed worker in place of the Toy worker.** The image gets an
  auxiliary admission of its own: the installed worker refuses an
  auxiliary over 0x3000 bytes, and Test 90's is 26,592 bytes. Virtual
  VMU Off first, against the round before in the same session.
- **The report stage's claim with Virtual VMU On**, proved on the host
  beside the durable-card stage, with a save gesture that cannot reach
  the installed worker's 180-frame stop (`vmu_native_passive.c:774-786`,
  2716-2723).
- **Virtual VMU On with music, through a save, a power cycle and the
  reload.** Back up the virtual card first.
  - Set each game's slot to A2, or deliver an A1 twin.
  - Name where any physical VMU goes.
  - Report the loans refused and the stream stops that failed.
- **HEAD's installed recipe against the owner's `f8807cb16561` file**,
  as a no-music round of its own, wherever part 2 uses HEAD's worker:
  - It differs by Main's `09b8bdbd`, among other changes. That commit
    is in every Toy build since Test 84 (`git merge-base`), so it has run
    on the console, but only on the VMU-Off Toy path.
  - The plan's "not in any delivered reader" is wrong.
  - The owed item of 16 November stands (`fmv-stream-reader-plan.md`,
    The installed recipe on this source).

### AUDIO64 (step 4)

The order relative to part 2 is the owner's to choose.

**Before the first build:**
- A second host reading of `cdda-background-test-90/console-2026-11-28/reading.md`
  §4, which only one reviewer has done.
- Runs against the owner's AUDIO64 driver images, kept in the scratchpad
  and never committed.

**The first build:**
- a ring at 0xD000–0xFFFF;
- channels 62 and 63, found by their playing bytes;
- the clock from TMU0 corrected, or from the driver's own count at
  0x18C in its seven early builds;
- rule F1.

**Games:** Toy Commander's driver build 1.80d.2 is the reference, but
Toy Commander itself keeps its adapter. Shadowman or Toy Racer (1.80g.3),
and one game that carries both drivers.

**Reach**, by the critic's recount, upper bounds:
- about 3 or 4 new AUDIO64-only games among the 82;
- plus those of the 15 two-driver games, and Dreamcast Generator, where
  AUDIO64 is the driver that runs.

Two or three rounds. The six hybrid builds are a family of their own.

### Step 6 later

A read-only cadence round can go on any round's base when the owner has
time. It counts:
- the game's GD calls, and its idle calls, while the drive plays;
- gaps over 33, 66, 133 and 266 ms;
- which timer each stream borrowed.

**Games:** Mr. Driller, ChuChu, Sega GT, Tetsuman, KOF, POD
(`heartbeat.md` (d)).

**What a heartbeat for music alone must respect** (`heartbeat.md`, the
sceptic's omissions):
- **A rate limit below one field.** One field is about 13,001.6 TMU0
  ticks on this console, against CADENCE's 13,021. Test 87's ChuChu
  sessions show waits of exactly two fields.
- **`O.last_tick` is stored before `bus_begin`.** Calls refused for
  SR.BL or G2 DMA would consume heartbeats.
- **A play needs a burst at its start:** 2 to 3 heartbeats to prime, and
  2 to 3 to wipe a new ring, within the one-second hold.
- **A BL-clear exit tail.** The models are CE's `.Ldeferred_call` and
  `.Lnative_pio_return`.
- **A TMU1 backstop.** It inherits Test 81's open limits 2 and 3, and
  shares the timer with the audio stream's waits.

**The pool study.** "Which pools can spare a lease" is still open. Pool
sizes are recorded for four programs only (`reach.md`, the sceptic's
omissions). The roadmap had this study decide how step 5 is built. For
C that departure does not matter, because C's lease does not change.

## Reach, corrected: host readings, upper bounds

**Proven on the console** [console]:
- Five games have played their music at length: POD SpeedZone, ChuChu
  Rocket, KOF Dream Match 1999, Mr. Driller and Tetsuman Menkyokaiden.
- Two more played briefly: Sega GT 5.6 s, Nasubi no Heya 1.5 s.

**The 82 the Background worker takes.** The count recomputes exactly
from the corpus.
- **80** after K-UI's pool rule: the two Pro Yakyu discs drop.
- **77** with the installed module. Three are "reader too old",
  because the installed module lacks the `KUISDP01` and `KUIHAP01`
  records that the test stages carry (`reach.md`, b2).
- 11 of the 82 have only one short HD audio track (1,000 sectors or
  fewer), most likely a separator.

**MANATEE: about 50 at most.**
- 60 of the 80 carry MANATEE without the short track: 46 alone, 14
  beside AUDIO64.
- Take out the ones known not to play or to run elsewhere:
  - Bangai-O ×3 and Jet Coaster Dream 2 are silent by design;
  - Maken X ×3 asked for no CD music;
  - Quake III PAL restarts the console;
  - The Nomad Soul probably has no play reference;
  - Sega Smash Pack runs on the Smash modules.
- That leaves about 50 at most (the critic's recount).

**Other counts:**
- The roadmap's "23 sound today" cannot be recovered. Two rules give
  14 + 9 with different members, and both leave out POD, which plays
  (`reach.md`, a5).
- A music-only lease's 215 has no heartbeat gate. Option B's "up to
  125" is at most 97: 28 more programs are refused at any lease size
  because their pool overlaps the program.

## The owner's decisions

**Answered by the owner on 29 November 2026:**
1. "Yeah separate music reader, virtual VMU off." That is C in two
   parts, part 1 first.
2. "Yes" to the menu change. Recorded in `AGENTS.md` as the one
   exception to its menu exclusion.
3. The byte repair: "I don't really know enough to say yes or no here.
   Whatever you think is best." Decided as proposed: accepted for this
   reader. An audio block with exactly one lost byte is rebuilt from its
   CRC16, and anything worse is read again. A wrong value would take an
   inconsistent block, which the remaining eight bits of the CRC refuse
   255 times in 256. No report of Tests 85 to 90 has a CRC failure. Game
   data through the window is rebuilt only where the sector's parity and
   EDC also agree.
4. "Yeah, manual copy only until we get it dialed in."
5. "Only doing raw tracks for now. I really want to perfect the raw
   tracks before we try tricks to get the rest of the performance (in
   which case I'd probably do CSO)." So the cooked-image cost does not
   arise now.
6. "AUDIO64. I really want to put a pin in CDDA first." The order is
   part 1, then AUDIO64, then part 2.
7. Not asked: `f8807cb16561` stays unchanged, as proposed.

**One change of order within part 1, made the same day [mine].** With
the menu change authorized, the K-UI route comes first and the three
owed rules follow it as reader-only rounds. The owner then keeps their
own `retail-native-dual.kui` on the card for good, with no file swapped
in and out each round, and the K-UI's risk shows first. So part 1
becomes:
- 91: the K-UI route, with the CD music reader at Test 89's behaviour
  (the study out, `CD W` back, report kept);
- 92 to 94: the standing-stream, EDC-failure and timer-register rules,
  each a module-only round against 91's K-UI;
- 95: the module for normal use.

The table below is the question as it was put.

| | Decision | Proposed |
|---|---|---|
| 1 | The form of step 5: a CD music reader (C) in two parts, Virtual VMU Off first; or C with Virtual VMU On from the start; or the music in the shipped reader (A) | C in two parts. It amends the roadmap's step 5 and means two Background readers until they converge |
| 2 | The menu: may the Games options page let CD music On go with Background loading New, choose the CD music reader, and show the reason where it cannot? May Diagnostics have a line for it? Needed by build 94 | Yes, as a launch-time reason first. An in-game result needs a reader record and a K-UI read: startup or menu work, later |
| 3 | The audio's byte repair: one lost byte of an audio block rebuilt from its CRC16; game data through the window only where its parity and EDC agree | Accept it for this reader. Every music and movie test ran so |
| 4 | The updater: the CD music reader as a manual-copy-only component, or entries in the updater's catalog (an updater change) | Manual-copy only until 27 December 2026; since then in every release and full update, by the owner's decision |
| 5 | Image formats: are the owner's game images raw (2,352-byte) tracks? Cooked images get no read-ahead with CD music On | A question |
| 6 | After part 1: part 2 (Virtual VMU On) or AUDIO64 first | The owner's choice |
| 7 | `f8807cb16561` | Unchanged: the CD music Off reader, and the loading baseline. Which file is on the card (`09c1480c…` or Main's VGA `8afd7790…`) shows in `launch-timing.txt` |

Proposed as the plan has them, unless the owner says otherwise:
- ADPCM only; the 16-bit way stays a Toy switch (the roadmap's open
  question, "two ways to keep").
- No music prepared ahead.
- CD music On where no player can run is refused with the reason and
  the setting, as K-UI does today. That covers Background Legacy (Y) and
  the fallback to the standalone reader: neither has a player.

## Estimate

| Stretch | Console rounds |
|---|---|
| Part 1 (91–95) | About 5; 5 to 8 with regressions |
| Part 2 | About 4 to 6, and 1 more for the installed recipe where it is needed |
| AUDIO64 | 2 to 3 |
| Step 6 | A cadence round, then at least 5 to 7 after a host study |

The roadmap said 2 to 3 rounds for step 5, and Test 90's `reading.md` 3
to 4. Step 5 contains more than they counted:
- the FMV plan's owed rules;
- the virtual VMU beside the stream;
- the report's move.

## Not established

- Which completion site served each console session, and how many
  controller-only batches a Virtual VMU On session completes.
- The stack at a VMU-On site, and how long a virtual card save holds the
  card.
- The stream reader's ordinary loading against the block cache's.
- The owner's image formats, and which reader file is on the card.
- Pool sizes, idle GD-call cadence, and timer availability in the
  Tests 85 to 90 games.
- How long one AICA read holds the bus.
- Any original-backed run: no game executable was on this machine.

## What was done with the critic's gaps

| Gap (`critique.md`) | Done |
|---|---|
| 1, blocking: build 91 not defined; its room not free; the window's shrink a second change | Moved to part 2, with the design it asks for named as gates. Part 1 needs no image |
| 2: 93 contradicted by the code (auxiliary admission, switches, no report with the VMU On, the gesture) | Part 2 split as asked |
| 3: `09b8bdbd` "in no delivered reader" | Corrected: in every Toy build since Test 84. The recipe round stays owed only where part 2 uses HEAD's worker |
| 4: C departs from the roadmap's step 5 and from one build | Stated, and put to the owner as decision 1 |
| 5: the byte repair policy | Decision 3 |
| 6: loading not captured | `launch-timing.txt` after each launch in every round. First and repeat launches against the installed reader in 95's session |
| 7: the updater catalog and Diagnostics lists | Decision 4; build 94 adds the module to both lists |
| 8: 93's VMU set-up and the A1 file | In part 2 as asked. Part 1 has Virtual VMU Off: the VMU is a physical one, in before launch |
| 9: reach not labelled, inflated | Labelled upper bounds and recounted, as the critic did |
| 10: owed rules unchecked | Listed: none closed (the critic's search and mine). Builds 91 to 93 |
| 11: the report's room; 92 mis-stated | Each round says its rows. The old 92 is gone |
| 12, 13: the card check's package and its VGA row | No separate check. The owner's cable word and the host comparison attribute the cause; 91's control launch confirms it |
| 14: the lease statement | Corrected (Part 2) |
| 15: extra games on changed rounds | Only on a round's control file |
| 16: AUDIO64 details | In AUDIO64 |
| 17: routing points for 94 | Legacy (Y) and the standalone fallback refused with the reason. The CE line's four modules have been replaced on that line, so "the eleven retained files" is partly stale. 94 rebuilds each line's delivered modules from the merge and compares their bytes. The order departure is noted under Step 6 |

## Scope (AGENTS.md)

- **The checkpoint.** `f8807cb16561` stays byte for byte. The CD music
  reader is a new file beside it, and test modules stand in only for a
  round, as Tests 79 to 90 did.
- **Excluded areas.** Menus, startup and the updater stay excluded until
  the owner says otherwise (decisions 2 and 4).
- **Any K-UI build:**
  - `check_gui_lines.py`, and an `installed` record in `gui-lines.json`;
  - both GUI aliases, engine revision 3;
  - admission tested against the packaged module bytes.
- **User data.** Back up the virtual card before part 2's saves. No
  KUPs, banks or user data in any delivery.
