# CD music for every CDDA game: where it stands, and the plan (4 December 2026)

**9 December 2026: the roadmap to finish, after rule E1 and Freestyle's
shelving, with the steps that need Fable and those Opus can do, is
[cdda-finish-roadmap.md](cdda-finish-roadmap.md).** Its order is newer than
this page's.

Status: a plan, written 4 December 2026 after Test 102's console result and
its regression set. Documentation only: nothing was built or run for it, and
no source, recipe or delivered file changed. It replaces the order of
`cdda-normal-use-plan.md` (29 November) where the two differ; that plan's
findings and the owner's decisions of 29 November stand. Brought up to date
the same day with the owner's decisions, the room note, the sweep's
first sitting (Stage 1a), the room round's written spec and its build
(Test 103, delivered, console test pending). On 5 December: Test 104's
console result, study B2 with round 1's written spec
([study](cdda-group-b-exit-study.md)), and the EDC rule's study with its
written spec ([study](cdda-edc-rule-study.md)), then built and delivered
as Test 105 ([record](cdda-background-test-105.md)), which passed on the
console the same day.
Round 1 (R1) was built from B2's spec and delivered the same day, K-UI and
reader `f178e0bc09d5`, console test pending ([record](cdda-b2-round-1.md)).
On 7 December: the host study of groups C and D, with Round D-1's written
spec ([study](cdda-groups-c-d-study.md)). The same day, Round D-1 (layout
rules D2 and D1) was built and delivered, K-UI `945f4e0a836c` only, and run
on the console: 0 of 2. The rules admitted both games, but Speed Devils
stops after its intro when the game restarts its controller driver, and
Heisei Mahjong stops in its first frame when the game starts its heap
again. The owner chooses the next step ([record](cdda-d1-round.md)).
The owner asked for a study first, the same day
([study](cdda-d1-stops-study.md), host only): the heap pattern is in 3
programs (Heisei Mahjong, Spec Ops US, Marionette Handler), the driver
restart in Speed Devils E, J and U, and a full restart in 6 more of group
A. Two fixes in the CD music reader only, S then H1, are recommended;
nothing is built. Their spec is written
([spec](cdda-d1-spec-s-h1.md)). S was built and delivered the same day
([record](cdda-d1-s-delivery.md)). On the console, Speed Devils US and PAL
passed the intro into the menu. Then both stopped as a race began to load,
because a race does not fit in the game's pool beside the lease
([result](cdda-d1-s-result.md)). With CD music Off, the race loads. A
RAM-map run that measures the room for a fix ran once on 8 December 2026
(R = 31,776 bytes: neither option 3 nor option 2)
([spec](cdda-speed-devils-ram-map.md),
[delivery](cdda-speed-devils-ram-map-delivery.md)). A study the same day
finds a fix: the game asks for 288 KiB less, so a race fits beside the
lease (fix 5b, not built) ([study](cdda-speed-devils-fix-study.md)). Its
spec corrects that to 258 KiB less, because the study's channel 0 cut
would stop the game at boot ([spec](cdda-speed-devils-5b-spec.md)). H1 is
not built. Its readiness, and fix H2 for the six programs whose whole
start runs again, are written ([spec](cdda-h2-spec.md)).
Later on 8 December:
- Fix 5b was built and run. Races load, but no music plays and the menu
  textures are garbled. Speed Devils with CD music On is shelved
  ([result](cdda-speed-devils-5b-result.md)).
- H1 was built and run. Heisei Mahjong J and Spec Ops US both play.
  Heisei's ring runs dry, and Spec Ops' music is cut by AUDIO64's own
  command history ([result](cdda-h1-result.md)).
- Fix A's spec is written: AUDIO64's ring moves to 0xD040, past the
  history, with both planes on 32 bytes ([spec](cdda-fix-a-spec.md)).
  Built and delivered the same day as `1d54e56020a9`
  ([delivery](cdda-fix-a-delivery.md)). On the console Spec Ops' music
  plays through, 1 guard lost in 295 s against H1's 61, and the PAL Toy
  Commander is as before ([result](cdda-fix-a-result.md)). The music at
  a mission start was there all along, at the game's low default volume
  (the owner, 9 December): Spec Ops US is covered.
- H2-A is built and delivered as `201d5199b434`, for Boku Doraemon, the
  Rayblades and Sengoku Turb: the start again takes the lease back instead
  of stopping with 0x100. All four starts also refill the vector table, so
  the music is expected to stop after it until H2-B
  ([delivery](cdda-h2a-delivery.md)). On the console, 9 December
  ([result](cdda-h2a-result.md)): Boku Doraemon and Rayblade played with
  no page, and asked for no CD track. Sengoku Turb F.I.D is a disc of
  several programs: its menu hands each part to a loader program, whose
  read over the reader's memory is refused by design. It joins those
  discs below. A second Doraemon run the same day: its soft reset started
  the game again through H2-A with no page (HEAP RESTARTS 1)
  ([result, 3a](cdda-h2a-result.md#3a-doraemons-soft-reset-a-second-run-9-december-2026)).

On 9 December the group table below was counted again under K-UI
`945f4e0a836c`, and the SDK libraries of groups E and F were counted from
the programs themselves (Stage 3). Counts only
([evidence](evidence/cdda-coverage-plan-2026-12-09/README.md)).
The same day, groups E and F were sized ([study](cdda-ef-sizing-study.md)),
and the first rule it found, E1, has a written spec: K-UI and the CD music
reader learn the second allocator build, syMalloc 2.01
([spec](cdda-e1-allocator-spec.md)). Not built. Its estimate: about 9
games (6 to 13), about 16 discs (about 12 to 24), playable with CD music
On, and music heard in about 1 to 2 at the first run, 2 to 3 in the end
[estimate].

The owner, 4 December 2026: "Give me an updated plan. I want to eventually
cover all CDDA games."

Labels, kept apart throughout:
- **[console]**: the owner's reports and words, as recorded in the repository;
- **[count]**: my recount over the corpus tables of 20 November
  (`evidence/cdda-coverage-plan-2026-12-04/coverage.py`, its output
  `coverage.txt`), and from 9 December over K-UI `945f4e0a836c`'s gates
  and the programs' library banners
  (`evidence/cdda-coverage-plan-2026-12-09/tally.py`, its output
  `tally.txt`): host readings of each program's structure, necessary and
  not sufficient;
- **[code]**: read in the source;
- **[doc]**: a quoted record;
- **[inference]** and **[estimate]**: reasoning, not checked against anything;
- **[idea]**: a possibility nobody has reviewed.

When this plan was first written no game program of the 426 was on this
machine. The owner uploaded them again on 5 December
(`evidence/cd-audio-corpus-2026-11-20/reupload-2026-12-05.txt`); the
studies since, and the library counts of 9 December, read the original
programs on the host. Nothing here ran on a console unless marked
[console].

## Short answer

1. **Eleven discs play their music today, by ear and by report** [console]:
   POD SpeedZone, ChuChu Rocket, KOF Dream Match 1999, Mr. Driller, Tetsuman,
   Sega GT and the PAL Toy Commander; and, from the sweep's first sitting
   (4 December, below), both F1 World Grand Prix discs, Jah-Mong and Zusar
   Vasar. Test 102 (`b2d83178c68f`) is the baseline.
2. **K-UI offers the CD music reader to 82 of the 426 discs** in the owner's
   library that have CD audio tracks (80 after its pool rule). The other 344
   are stopped before the music is ever asked, by five different checks of
   the game's program (Where each disc stands). Toy Racer is one of them.
   *Update, 9 December:* under K-UI `945f4e0a836c` the count is 114 (its
   rules took in 24 of group B and 9 of D); 312 are stopped.
3. **So "every CDDA game" is three kinds of work, of unlike size:**
   - finish the 82 (about fourteen soundtrack titles there have never been
     tried);
   - widen the door for 133 more (102 on 9 December), whose programs
     fail checks that the virtual VMU needs. Whether music needs them is
     the first thing to study;
   - the far half, 211 discs (210 on 9 December) that have no Background
     worker of any kind today. Music for them waits on work that is
     larger than CD music. *Sized 9 December* ([study](cdda-ef-sizing-study.md)):
     one allocator build is worth a round (28 discs to group A on the
     host); the rest is design work. That rule's spec is written
     ([spec](cdda-e1-allocator-spec.md)), not built.
4. **Next, in this order:** the owner tries the untried games of the 82 on
   the file already on the card (no build); I study the 133 on the host,
   which needs the game programs uploaded again; then one fix or one
   widening a round, chosen by how many discs each gains.
5. **The everyday build** (the test report out) and **Virtual VMU On** come
   after the reach work, not before it, unless the owner says otherwise: the
   report is how every game in this plan gets measured.

## What "every CDDA game" is

- **The corpus.** 426 regular Dreamcast discs in the owner's library carry at
  least one audio track in the high-density area (`cd-audio-corpus.md`).
  Regional copies count separately; titles are fewer.
- **Not all 426 have music to play** [count]:
  - 183 have four or more audio tracks: real soundtracks;
    *Corrected 25 December 2026:* this counts tracks, not start programs
    that play them. In 14 of the 183 the start program never asks for a
    track. Two more could not be judged
    ([study](cdda-dreamcast-browser-study.md)).
  - 145 have one to three: some music, some a single long track;
  - 98 have one short track of at most 1,000 sectors (13 seconds), most
    likely a separator between data tracks. These probably need nothing.
- **Some never ask the drive.** Maken X, Shadowman and Omikron made no CD
  play where the owner played them [console]. Floigan Bros (two discs) and
  Ooga Booga make no drive call at all [doc, `cd-audio-corpus.md`].
- **Windows CE games with CD music are not in the 426.** They are the other
  thread's work (`wince-roadmap.md`, `docs/gui-lines.json`).
- **A disc is covered** when the owner has heard its music for a few minutes
  with CD music On, with no break, and its saved report shows no ring run
  dry. A game that asks for no music, or has none, is covered when that is
  shown.

## Where each disc stands [count]

Each disc is put in the first group whose check it fails, in the order a
music reader with Virtual VMU Off would need them. Counted again on
9 December under K-UI `945f4e0a836c` (round D-1's rules), sorted as the
stops study sorts them. Every disc is listed by group in
`evidence/cdda-coverage-plan-2026-12-09/tally.txt` (sections 6 and 8); the
4 December listing is `evidence/cdda-coverage-plan-2026-12-04/coverage.txt`.

| Group | What stands in the way | Discs | With 4+ tracks | 4 December |
|---|---|---:|---:|---:|
| A | Nothing: K-UI offers the CD music reader today | 114 | 64 | 82 (45) |
| B | Only the exit check fails | 25 | 13 | 39 (20) |
| C | The worker's memory cannot be placed: the game's pool covers its program, is too small, or meets the reader's stage | 45 | 11 | 51 (16) |
| D | No controller hook, or no layout rule for it, so the music has no heartbeat | 32 | 9 | 43 (15) |
| E | The game's heap family or its start-up call is not found: no memory for a worker | 147 | 62 | 148 (63) |
| F | No card-interrupt family: no New reader at all | 63 | 24 | 63 (24) |
| | | 426 | 183 | |

Moves since 4 December [count]: B to A 24, D to A 9, D to B 2, C to B 9,
A to C 2, B to C 1, E to A 1 (the rounds since: round 1, the data-word
proof, A2's pool rule and round D-1; which rule moved each disc is not
counted here). Group A is still
an upper bound: K-UI makes checks the host does not, and the console has
refused or stopped some of it (Stage 1).

What the checks are for [code]:
- **Exit check (B).** The worker hooks the places where a game leaves:
  back to the console's menu, or into another program it loads. There it
  stops the music and winds itself up. Left unhooked, a worker would stay in
  memory that the next program reuses [inference].
- **Placement (C).** The reader's 284 KiB come from the bottom of the game's
  own memory pool. K-UI refuses where the pool covers the program or is
  under four times the lease.
- **Controller hook (D).** The music's heartbeat, about 60 a second, comes
  from the game's controller polling.
- **Heap (E) and card interrupts (F).** Without the first there is no memory
  to put a worker in. Without the second the card cannot be read behind the
  game's back at all, and the game runs only with Background loading Off.

Today's routes with CD music Off, by the corpus's route column (made with an
older K-UI, `4d4dcff77494`): B, and all but a few of C, D and E, launch on
the standalone New reader, which has no worker and no player. F's discs stop
at the reader's stop screen or are refused.

By sound driver (9 December groups):

| Group | MANATEE | AUDIO64 | Both | AICADRV | Visual Concepts |
|---|---:|---:|---:|---:|---:|
| A | 86 | 11 | 16 | 1 | 0 |
| B | 15 | 2 | 6 | 2 | 0 |
| C | 21 | 13 | 11 | 0 | 0 |
| D | 20 | 4 | 6 | 2 | 0 |
| E | 46 | 60 | 38 | 3 | 0 |
| F | 41 | 1 | 5 | 13 | 3 |

Sixteen discs carry an AUDIO64 MIDI/DA hybrid build (A 2, D 2, E 12, by
the 4 December groups). Where that is the driver that runs, the reader
stays silent today.

Soundtrack games by group, as examples (the 4 December groups; several of
B's and D's are in A now, see `tally.txt` section 8):
- **B:** Toy Racer, Giga Wing, POD 2, Unreal Tournament (US), MagForce Racing,
  Monaco Grand Prix 2 Online, Sega GT (PAL), F1 World Grand Prix (J),
  Seimataisen, Boku no Tennis Jinsei.
- **C:** Tokyo Xtreme Racer and its two other regions, Incoming, Expendable,
  Millennium Soldier, Centipede, Walt Disney World Quest, three Dreamcast
  Magazine discs.
- **D:** Virtual-On Oratorio Tangram, Speed Devils, Soul Fighter, Seventh
  Cross Evolution, Stunt GP, Guilty Gear X, F1 Racing Championship.
- **E:** Hydro Thunder, Re-Volt, Vigilante 8 Second Offense, Mortal Kombat
  Gold, Star Wars Demolition, V-Rally 2, Rogue Spear, South Park Rally, Dave
  Mirra, PenPen, Trickstyle, 4 Wheel Thunder, Test Drive V-Rally.
- **F:** Plasma Sword, Puyo Puyo 4, Airforce Delta, Godzilla Generations,
  Redline Racer, Seventh Cross, Super Speed Racing, What's Shenmue.

## What Tests 91 to 102 settled since the last plan

- **The route** (Test 91): CD music On with Background loading New and
  Virtual VMU Off takes the CD music reader, from K-UI `8e1161da2808`, and
  gives a reason where it cannot.
- **The standing-stream rule** (Test 92): in, nothing heard changed.
- **AUDIO64** (Tests 93 to 100): its standalone builds, 1.80a to 1.90h, are
  admitted. The
  PAL Toy Commander plays through whole sessions. It took eight rounds, not
  the two or three the plan gave it, because under AUDIO64 the game's own
  program hands out the sound channels and the driver reserves none. Toy
  Commander's fix is a rule for its own program: slots 62 and 63 reserved in
  the game's table, for the PAL and the US program (`cdda-toy-commander-port-study.md`).
  **Every other AUDIO64 game has its own program and needs its own reading**
  [doc, that study's Limits].
- **The dry rings** (Test 101): a fixed wait behind every byte lost in the
  music's card stream. Toy Commander went from 5 to 10 dry rings a minute to
  none in 18.6 minutes [console]. Those left, in POD and ChuChu Rocket, were
  Test 102's.
- **A data read ends the play** (Test 102), as on a drive with one pickup.
  POD SpeedZone's breaks are gone; the plan's "music through loading" is
  given up for games that read while their music plays.
- **Still owed from the last plan:** the rule after repeated EDC failures,
  the rule for whose the timer is, and the module for normal use. (5
  December: the timer rule is Test 104; the EDC rule has its
  [written spec](cdda-edc-rule-study.md) and is built and delivered as
  [Test 105](cdda-background-test-105.md), passed on the console.)
- **Room is nearly gone** [doc, Tests 100 to 102]: the worker has 224 bytes
  free and the auxiliary 15. Every rule since Test 96 was paid for with rows
  of the report.

## The plan

Rules for every build stand as in `cdda-normal-use-plan.md` (The plan): Main
merged first, the VGA checks, one behaviour change a commit and a round,
module-only manual-copy ZIPs, no title-specific opt-in for performance, and
`f8807cb16561` unchanged. A K-UI build follows the One K-UI rule.

### Stage 1: the 82 that K-UI already offers

**1a. The owner tries the untried ones. No build.** Test 102's file, the
same settings, two or three minutes with music each, the report saved while
music plays, and a word on what was heard. For a refusal, the Diagnostics
log. The report file has 91 free slots.

Soundtrack titles never run on this reader (four or more tracks):

| Title | Driver | What to expect [inference] |
|---|---|---|
| Coaster Works / Jet Coaster Dream, Jah-Mong, Kitahe Photo Memories, Panzer Front, Sengoku Turb F.I.D, Zusar Vasar, Dreamcast Magazine GD Vol 1 | MANATEE | Play, unless the game gives all its stream ports away, as Bangai-O does |
| F1 World Grand Prix (US or PAL), F1 World Grand Prix II | MANATEE, named by the game's library only | Play if the build is one of the 27 read |
| Toy Ranger (J) | AUDIO64 1.80g.3 | Plays; the music drops out while the game uses channel 62 or 63 and comes back after (Test 94) |
| Spec Ops Omega Squad, Dreamon 4 | AUDIO64 and MANATEE | Depends on which driver runs |
| Dreamcast Generator | AICADRV, AUDIO64 and MANATEE | Silent if AICADRV runs |
| Sega GT (US), ChuChu Rocket (PAL, J), Mr. Driller (PAL, J), KOF (J) | as their tested copies | As their tested copies |

With one to three tracks, after those: Fighting Force 2, NFL Blitz 2000, NBA
Showtime, Arabian Nights, Memories Off Complete, Striker Pro 2000, Record of
Lodoss War, Prismaticallization, Winning Post 4, and Nasubi no Heya again
(it played 1.5 seconds and ran slowly in Test 88).

Not worth trying: MDK2 (its adapter), Quake III Arena (its own loader
overwrites the reader; the PAL disc restarted the console in Test 89), Sega
Smash Pack (the Smash modules), the two Pro Yakyu discs (K-UI's pool rule).

A game that runs at the wrong speed or freezes with CD music On, and not
with it Off, is a finding too: the timer rule is not in yet (1c).

**1a, first sitting (4 December 2026).** Eleven launches; the record is in
[Test 102's](cdda-background-test-102.md) last section, the files in
`evidence/cdda-background-test-102/console-2026-12-04-sweep/`.

| Result | Discs |
|---|---|
| Plays, no ring run dry [console, report] | F1 World Grand Prix (US), F1 World Grand Prix II (PAL), Jah-Mong, Zusar Vasar |
| Silent: no two stream ports left for the music [report] | Coaster Works (US) |
| Asked for no CD music where played [report]; a screen fault, open [console] | Kitahe Photo Memories |
| Its menu comes up; starting a game from it stops on the reader's page (Dorimaga) or fails (DreamOn 4). The same with CD music Off [console] | Dorimaga GD Vol 1, DreamOn Volume 4 |
| The console restarts. The same with CD music Off [console] | Dreamcast Generator (US) |
| Black screen after the bootstrap. The same with CD music Off [console] | Panzer Front |
| Launched; no report and no word yet | Spec Ops Omega Squad |

Group A's 45 soundtrack discs after it [count, console]:

| Standing | Discs |
|---|---:|
| Play | 11 |
| Regional copies and trial versions of games that play, not run | 10 |
| Silent for want of two stream ports (3 run, 4 regional copies not run) | 7 |
| Asked for no CD music where played (Maken X's three, Kitahe) | 4 |
| On their own adapters (MDK2's two, the US Toy Commander) | 3 |
| Fail on the CD music reader and on the installed New readers alike (the three demo discs, Panzer Front); Quake III (its PAL disc run on this reader, the US one not); Smash Pack on its own modules | 7 |
| Not known (Spec Ops) | 1 |
| A disc of several programs, found 9 December: stops when its menu starts a part (Sengoku Turb F.I.D) | 1 |
| Titles not tried (Toy Ranger) | 1 |

**1b. Fix what the sweep shows, one cause a round.** The causes that can be
named now:

| Cause | Discs in A | What a fix needs |
|---|---|---|
| An AUDIO64 game takes channels 62 and 63 for its own sounds | 25 carry AUDIO64 (10 alone, 15 beside MANATEE) | A reading of that game's program, as Toy Commander had. First: which programs share a port picker, so one rule serves many. **First look, 5 December** ([study](cdda-group-b-exit-study.md)): the shared picker is the SDK library's own; of group A's 25, 12 let it pick (3 only through it), 8 open ports from their own code, 5 are not classed. Toy Ranger carries Toy Commander's allocator at other addresses |
| The US Toy Commander still takes its old adapter | 1 | A K-UI route change; the reader's rule already knows the US program. **Built in round 1** (`a148f332`, with Virtual VMU Off; with it On the adapter stays, as it has a virtual VMU); console test pending |
| An AUDIO64 MIDI/DA hybrid | 2 | Its own driver reading |
| No two stream ports free: Bangai-O (3 discs, one run), Jet Coaster Dream 2 (run), Coaster Works (2, the US one run), Jet Coaster Dream | 7 | A study: where else the music's two channels can come from. The largest single cause in group A now |
| A disc of several programs, whose menu starts the games: Dorimaga GD Vol 1, DreamOn 4, Generator, Sengoku Turb F.I.D | 4 run; about twenty such discs in the 426 by title [estimate] | **Not CD music work**: the first three fail the same with CD music Off (the owner, 4 December); Sengoku Turb F.I.D was not tried Off. A reader with a worker stops, by design, when a game starts another program [code]. Sengoku's menu reads each part's loader to `8CE00000` and jumps there; its loader's read of a 4.8 MB program was refused over the reader's lease ([H2-A's result](cdda-h2a-result.md)). They need a stage for the disc's launcher, as Sega Smash Pack has: a design of its own, not planned here |
| Panzer Front's black screen | 1 | **Not the CD music reader's**: the same with CD music Off. A diagnosis of the New readers, with its program on the host; not planned here |
| Kitahe's screen fault | 1 | Whether it comes again, and with CD music Off |
| AICADRV runs (Dreamcast Generator) | 1 | A study of AICADRV, which hands all 64 channels out in turn. 13 of its 21 discs are in F, so it comes late. Generator does not start yet (above) |
| Nasubi no Heya's slowness | 1 | A diagnosis from its report |

**1c. Room, then the two owed rules.** Both rules live in the auxiliary,
which has 15 bytes. Room comes first, as a design question of its own:
- a larger lease needs a new K-UI: the installed one admits exactly
  0x47000 bytes at the CD music reader's path [code,
  `native_background_route.h`];
- a page of the arena, which shortens the loading window for every game and
  so is a round of its own with loading compared;
- some of the auxiliary's private stack, as Test 84 did once: 1,792 bytes
  against a deepest path of about 1 KiB when last measured (Test 90), to be
  measured again [inference];
- more rows of the report.

Design note of 4 December ([room note](cdda-reader-room-note.md)): the
worker still holds about 5.6 KB of the virtual VMU's memory that this
reader never uses [build, code]. Taking it out and moving the worker's end
down a page gives the auxiliary 4,096 bytes of code, with the installed
K-UI, the same lease and the same loading window. That is the room round:
no change in what the reader does, checked on the seven regression games.
The stack has 128 bytes to give at most; the report, a larger lease and the
arena stay in reserve, in that order.

Written spec of 4 December ([Test 103 (spec)](cdda-background-test-103.md)),
not built: the auxiliary stays where it is and gets the freed page in front
of it, for code; the two small low readers change in six numbers each; one
new start-up check runs code in the new page. The note is corrected where
it said otherwise.

Built and delivered 4 December as Test 103 (`f32be88a41f8`, with
`e7894ddff0e3` as its `CONTROL/`), not yet run on a console
([as built](cdda-background-test-103.md#as-built-4-december-2026)). Room
measured: the worker 1,728 bytes free (Test 102: 224), the auxiliary's new
front page 4,084. Its console test is the seven regression games against
Test 102; if they are as before, Test 103 is the baseline for the timer
rule.

Console, 5 December: all seven as before, by ear and in nine reports. Test
103 is the baseline; the timer rule is next, with 4,084 bytes of room.

Then the timer rule (the borrowed timer checked by its registers before
each use) and the EDC rule (no more windows after a few in a row fail), a
round each. The timer rule matters more as more games arrive: each new game
may use the timers its own way [inference].

The timer rule is built and delivered, 5 December
([Test 104](cdda-background-test-104.md), build `1693ca28a8cd`), and
passed on the console the same day on six of the seven regression games
(Toy Commander not run): it is the baseline. It puts the
timer back as the game left it after every wait, looks before every write,
and bars a timer the game has touched for the rest of the session. Its
report rows also say, for the first time, whether a game leaves a timer
free at all.

The EDC rule is studied and specified, 5 December, and corrected the
same day after one independent read
([study and spec](cdda-edc-rule-study.md)). It is built and delivered as
[Test 105](cdda-background-test-105.md), build `0b7ba38f8142`, and
passed on the console, 5 December. The
window's check stays as it is. A window that holds nothing for the game
is given up when its next sector fails its check a second time, read
whole by the reader; three such windows in a row, with no sector
accepted between them, end the windows for that session. A few lines in
one function that runs only when a window stumbles; its size is not
measured (the first form's was 72 bytes of the auxiliary's 416 free
[build, a prototype]). No console run has had a window given up for an
error (3,621 windows in 95 reports), so the round also brings one report
row that would show one, and one launch of a test-only build that forces
the failure, which is also the only console proof that the rule is
reached at a real game's pace of calls. A failing sector among good ones
is left as it is today. A module-only round against K-UI `8e1161da2808`,
three games.

### Stage 2: widen the door (groups B, C and D: 133 discs, 51 with soundtracks; 102 and 33 on 9 December)

These programs lack what the virtual VMU needs. The roadmap's premise is that
music needs less (its step 6); no check has tested that premise yet. **A
host study comes first**, over the original programs, and it decides between
two ways:
- gate by gate on the present worker: B first, since it needs no new
  heartbeat and no new memory;
- once, as the roadmap's step 6: a small lease for music alone (about 60 KB
  against 284 KiB, by the 29 November study), with a heartbeat of its own.

What the study must answer:

| Group | Question | Known today |
|---|---|---|
| B (39) | Which exit shapes do these programs have, and do a few cover most? Or can a reader with Virtual VMU Off run safely without the exit hooks, when a game loads another program? | The standalone New reader takes all 39 today with no exit hooks, but it holds none of the game's memory [count, doc]. **Answered 5 December** ([study](cdda-group-b-exit-study.md)) [host]: gate by gate works for B. Six rules, each one arrangement of exit code the check already knows in parts, admit 14 of the 39; 13 pass the whole launch check. 12 more wait on the scanner's reading of data words, 6 are launcher discs, 7 have exit code of their own. Without the exit hooks the reader is not safe as it stands; that way belongs with step 6 |
| C (51) | Each pool's place and size, and where else a lease could go when the pool covers the program | Pool sizes are recorded for four programs only [doc]. Tokyo Xtreme Racer leaves 272 bytes of its pool, so a smaller lease does not help it. **Answered 7 December** ([study](cdda-groups-c-d-study.md)) [host]: 45 today. Of the 33 pools that cover the program, 21 hold the game's start-up stack where the lease goes, so the refusal is right; 10 pools are too small and 2 meet the stage. One rule, the short-tail trim for the DIRECT32 allocator, would admit 2 discs on a first launch only, and needs a new reader: held |
| D (43) | A heartbeat without the controller hook: the game's own drive calls, with a borrowed timer behind them | Designed on paper on 29 November, not built. It changes the low residents every native reader shares, and wants one read-only measuring round first (`cdda-normal-use-plan.md`, Step 6 later). **Answered 7 December** ([study](cdda-groups-c-d-study.md)) [host]: the driver is found in 31 of the 43, not its layout. Three layout rules admit 11 programs, 5 with four or more tracks, with a new K-UI only. The heartbeat would reach three short-track discs and two untraced games: not now |

Every widening needs a new K-UI as well as a new reader, because K-UI makes
the check before launch. The reader file alone cannot widen anything.
Layout rules are the exception, by the [C and D study](cdda-groups-c-d-study.md)
(7 December): the reader replays K-UI's record without running the layout
proof again, so they need a new K-UI only.

A game brought in this way gets music, with saves on a real VMU. Whether it
also gets the stream reader's loading depends on the way chosen: a lease for
music alone has no loading window.

### Stage 3: the far half (groups E and F: 211 discs, 87 with soundtracks; 210 and 86 on 9 December)

These games have no Background worker today, with or without music. What
they lack is shared New-reader work (the roadmap's section 3), not CD music
work:
- **E (148; 147 on 9 December):** no heap family found (78; on
  9 December 62, and 15 with more than one candidate), or the family found
  but not its start-up call (70). [idea] For those 70 a worker might ask the game's own
  allocator for its memory after start-up, in place of redirecting the
  start-up call. Nobody has reviewed this.
- **F (63):** no card-interrupt family. Many are early titles of 1998 and
  1999 [inference from the titles]; 13 are AICADRV discs.

Proposed: a sizing study only, after Stage 2's study, with the same uploaded
programs: how many SDK families cover how many of the 211. Not estimated
before that. It may show a few families that open dozens of discs, or one
family a disc.

**The libraries, counted 9 December** [count]
([evidence](evidence/cdda-coverage-plan-2026-12-09/README.md),
`tally.txt` sections 2, 4 and 7). The banners in each program's boot file,
by the gate that fails. This counts; it does not size a fix:

| Group, gate | Discs | What they carry |
|---|---:|---|
| E, no heap family found | 62 | 59 carry one library set: Shinobi 1.68 with syMalloc 2.01. Group A has 14 Shinobi 1.68 programs, B to D 4. The other 3 are Shinobi 1.42 |
| E, heap family found, start-up call not found | 70 | Spread: Shinobi 1.42 to 2.25, syMalloc 1.35 (35), 1.50 (11), 2.01 (19), none (5). 33 are Shinobi 1.43 |
| E, more than one heap candidate | 15 | Shinobi 1.42 to 1.73, syMalloc 1.35 (10), 1.50 (4), 2.01 (1) |
| F, card-interrupt family found and refused | 46 | Early SDK: Shinobi 1.08 to 1.37 (41) or 1.43 (5); every one has syInt 1.02 to 1.10, a version no program of A to E has (A to E carry 1.35, 1.50 or 2.0x) |
| F, no family found | 17 | 16 carry no Shinobi banner: the Shenmue programs (13: Shenmue, Shenmue II, US Shenmue, What's Shenmue, Ys Game Works) and NexGenOS (3: Floigan Bros. twice, Ooga Booga). 1 is Shinobi 1.03 |

So [count]: one library set accounts for 59 of E's 62 "no heap family"
discs, and the early SDK (syInt before 1.35) accounts for all 46 of F's
refused discs. The 70 whose start-up call is not found share no single
version. Whether one rule per set would open those discs is the sizing
study's question, not answered here.

**The sizing study, 9 December** [host] ([study](cdda-ef-sizing-study.md),
[evidence](evidence/cdda-ef-sizing-2026-12-09/README.md)). Nothing built.
- The 59 discs of one library set carry a second build of the allocator
  (syMalloc 2.01 of 27 April 2000). One rule for it, tried in a copy of
  K-UI's check, moves 28 to group A (6 with four or more tracks), 15 to B,
  2 to C and 5 to D. It needs a K-UI rule and reader changes (a second code
  contract, the release hook's register). Worth a round of its own.
  **Specified 9 December** ([spec](cdda-e1-allocator-spec.md)): a new
  record form, a bit the CD music reader publishes, and both modules in one
  ZIP. Not built. Estimate: about 9 games (6 to 13), about 16 discs (about
  12 to 24), playable with CD music On; music heard in about 1 to 2 at the
  first run, 2 to 3 in the end [estimate].
- For 60 more, the start-up call is not proved (45) or proved twice (15).
  21 of them (18 with four or more tracks) pass every other check. A
  looser local proof opens none to group A. The lever would be to learn
  the pool at run time: a design question, left for a Fable study at the
  owner's word.
- 25 never call the allocator's start-up that K-UI knows: per title only.
- F: the early SDK (41) needs an early table rule and a controller driver
  family for pd 1.07 and 1.09, neither written. Soul Reaver (5) would join
  C with a table rule. The Shenmue and NexGenOS discs (17) have no family.

### Everyday use, and where it fits

- **The module for normal use** (the test report, its gesture and the
  `STREAM.TXT` writes out; a stop page of its own; the reason in
  Diagnostics). It frees about 6 KB in the worker [doc, an inference of the
  29 November study]. Proposed after
  Stage 1, when the 82 are known: until then the report is the instrument,
  and taking it out is real work (the music's heartbeat site hangs on a
  switch of the report's).
- **Virtual VMU On** (the last plan's part 2): shelved by the owner. It
  applies to the discs that pass every check: group A, and B's if their exit
  shapes are found.
- **The updater's catalog** and one Background reader in place of two: last,
  at the owner's word.
- **The K-UI's line** "music plays with MANATEE or NAMIHEI drivers only" is
  out of date since Test 93. It goes right with the next K-UI.

### Later, by their size

- The disc's 16 bits in place of ADPCM where a game's sound memory has the
  room: the spare memory used today holds 0.18 to 0.28 seconds of ADPCM and
  would hold a quarter of that in 16-bit sound.
- Cooked images and CSO, music prepared ahead: the owner's "raw tracks
  first" of 29 November stands.
- What only a real disc can settle: the drive's status after a read (the
  reader answers 1), and POD's loading screen by ear.

## The order proposed, with effort

Effort is in the terms of `AGENTS.md` (the owner's standing request of 1
December): the strongest model at max effort for studies, design decisions
and console diagnoses; high effort for a build from a written spec; medium
or low for packaging, records and routine reading.

| # | Step | Who | Effort, ultracode |
|---|---|---|---|
| 1 | Sweep the untried games of group A on Test 102's file | Owner, one or two sittings | Reading the reports: medium. A game that misbehaves: strongest, max. Ultracode off |
| 2 | Upload the `--cd-audio` startup bundle again (the ten archives of 20 November) | Owner | None |
| 3 | Stage 2's study on the host, with a first look at which AUDIO64 programs share a port picker. **B and the AUDIO64 look: done 5 December** ([study](cdda-group-b-exit-study.md)); C and D are step B4, **done 7 December** ([study](cdda-groups-c-d-study.md)) | Me | Strongest, max. Ultracode off if taken one group at a time (B first); on only if the owner wants B, C and D and the AUDIO64 programs read in one run |
| 4 | Room for the reader (a short design note, then one round) | Me, then a console round | The note: strongest, max. The build: high |
| 5 | Fixes from the sweep, one cause a round | Me, then a console round each | A study or a console diagnosis: strongest, max. A build from a written spec: high. Packaging and records: medium |
| 6 | The first widening (B, if the study bears it out), with a new K-UI. The study bears it out for 14 of the 39; the [spec is written](cdda-group-b-exit-study.md) | Me, then a console round | The spec: strongest, max (done). The build: high |
| 7 | The timer rule ([passed on the console](cdda-background-test-104.md)), then the EDC rule (the [spec](cdda-edc-rule-study.md) is built and delivered as [Test 105](cdda-background-test-105.md), 5 December; [passed on the console](cdda-background-test-105.md)) | Me, a round each | The spec: strongest, max (done). The build: high |
| 8 | C and D, by the study's choice: Round D-1 (two layout rules, a new K-UI only), [spec written](cdda-groups-c-d-study.md); **built and delivered 7 December** ([record](cdda-d1-round.md)); on the console 0 of 2, both stops outside the rules (a driver restart, a second heap start); next step the owner's | Me, then a console round | As 6 |
| 9 | The module for normal use; then Virtual VMU On if un-shelved | | The spec: strongest, max. The builds: high |
| 10 | Stage 3's sizing study. **Done 9 December** on Opus at the owner's word, ultracode off: [study](cdda-ef-sizing-study.md). Its first rule, E1: [spec written](cdda-e1-allocator-spec.md) 9 December on Opus, ultracode on; not built | Me, then a console round | Strongest, max; ultracode on (broad). E1's build: high |

Steps 1 and 2 are the owner's and can run at once. Step 3 needs only step 2.

## Estimate [estimate]

Console rounds, one behaviour change each. The last plan's estimates ran
low (AUDIO64: two or three given, eight taken), so these are lower bounds.

| Stretch | Rounds |
|---|---|
| Stage 1: fixes from the sweep | 1 to 3 a cause; about 6 to 10 |
| Room, and the two owed rules | 3 |
| Stage 2, B | 2 to 3, with a K-UI |
| Stage 2, C | 2 to 4 |
| Stage 2, D | A measuring round, then 5 to 7 |
| The module for normal use | 1 to 2 |
| Virtual VMU On | 4 to 6, and 1 for the installed recipe |
| Stage 3 | Not estimated before its study |

Reach, as upper bounds: Stage 1 to the 82 (45 soundtrack discs, about 26
titles); Stage 2 to 215 (96); Stage 3 to all 426 (183).

## The owner's decisions, 4 December 2026

1. **The order:** "Yes": reach first, the everyday build after.
2. **The 98 discs with one short track.** The owner asked: "If they have a
   reader we've done work on before, can't we just blanket allow that CD
   music reader to run during those games? Or are we thinking they don't
   actually have CD music?" Both hold, and nothing needs deciding:
   - No rule singles them out. K-UI counts every audio track of the
     high-density area as a candidate, whatever its length
     (`game_image.h`, `candidate_tracks`) [code]. A short-track disc gets
     the CD music reader wherever its program passes the same checks as any
     other disc: 11 of the 98 are in group A today.
   - Most are thought to have no music: a track of 13 seconds or less
     between two data areas is usually a spacer [inference]. If a game does
     ask for it, the reader plays it.
   - So they are left out of the owner's test lists only. A report with no
     PLAY in it settles a disc when one happens to be run.
3. **Two route changes in one K-UI:** "Sounds good to me." The US Toy
   Commander's route and group B's check go in one K-UI as two commits,
   each judged by its own games.

## Next steps as agreed

**The owner, no build (A1). On the card as it is: Test 102's file and its
report file, which has 91 free slots.**
1. Cold boot. Diagnostics, top line: build `8e1161da2808`. VMU tools: "Use
   virtual VMU" Off. A real VMU in port A before a launch if the game saves.
2. For each game of Stage 1a's list, in Games, Options: Background loading
   On - New (X), CD music On. Launch, and play two or three minutes to
   where music should be.
3. Save the report while music plays (or where it should): controller in
   port A, both triggers and A+B+X+Y for about three seconds, then Start.
4. Note for each game: music or none, breaks, anything odd (wrong speed, a
   freeze). For a refusal, the sentence on screen.
5. Afterwards send `KUI/SURVEY/STREAM.TXT` and the notes. No timing files.

**A2 is done, 5 December:** the ten parts and the sound-driver archive came
again, complete and equal to the recorded corpus in every program's hash
([intake](evidence/cd-audio-corpus-2026-11-20/reupload-2026-12-05.txt)).
**B2 is done, 5 December:** [the study and round 1's written spec](cdda-group-b-exit-study.md).
Round 1 (R1) was built from it on the owner's word of 5 December ("Build B2
round 1"), with the recommended option under each of its four decisions, and
delivered: [record](cdda-b2-round-1.md). Console test pending. As asked on 4 December:
**The owner (A2):** upload the ten `CD-audio-NN.zip` parts of the 20
November run again (`tools/kui-library-startup-bundle-README.md`, `--cd-audio`;
the sound-driver archive is still here).

**Then, in this order:**

| # | What | Needs | Gives |
|---|---|---|---|
| B1 | Read the sweep's reports; the scoreboard brought up to date; the causes listed. Done 4 December for the first sitting (Stage 1a, above); five faults still want a cause | A1 | Which discs of group A play, and each fault's cause |
| B2 | Host study of group B's 39 programs: their exit shapes, and whether the reader can do without the hooks. With it, which AUDIO64 programs share a port picker. **Done 5 December**: [study and spec](cdda-group-b-exit-study.md) | A2 | A written spec for round 1, or the finding that B needs the larger design. Given: the spec; B does not need the larger design for its first 14 |
| B3 | Design note: room in the reader. Done 4 December: [room note](cdda-reader-room-note.md), and the room round's [written spec](cdda-background-test-103.md), built and delivered the same day as Test 103 (console test pending) | nothing | Where the next rules' bytes come from: the unused VMU memory in the worker, then a page moved to the auxiliary |
| R1 | Round 1, a new K-UI and reader: group B's check, the US Toy Commander's route (its own commit), the K-UI's out-of-date driver line. **Built and delivered 5 December**, `f178e0bc09d5`: [record](cdda-b2-round-1.md); not yet run on a console | B2 | 13 discs offered the reader by the host's whole launch check (14 pass the exit check; one is then refused by the pool rule); Toy Racer among them, with drop-outs expected until it has a port rule. Not 39: see the study |
| R2 on | One cause from B1 a round, the room round, the timer rule, the EDC rule | B1, B3 | Group A finished |
| B4 | Host study of C and D, by B2's finding. **Done 7 December**: [study and spec](cdda-groups-c-d-study.md) | A2 | The spec for the next widenings. Given: Round D-1's spec, layout rules D2 and D1 with a new K-UI only, for 11 programs (5 with four or more tracks); no small change for C |

**The owner, no build (A3), asked 4 December after the first sitting.** Each
is one launch of a minute or so, with nothing to play:
1. Dorimaga GD Vol 1, DreamOn Volume 4, Dreamcast Generator and Panzer
   Front, each with CD music **Off** and Background loading left On - New
   (X). **Done 4 December: all four fail as with CD music On.** The owner:
   "This probably isn't a CD music issue". Agreed: the four leave this
   plan's list (Test 102's record, last section).
2. For those four, once with Background loading Off: whether they run at
   all from K-UI today. Open; of use to the owner as a player, not to this
   plan.
3. What Spec Ops Omega Squad did. **8 December: it plays on H1's reader.
   Its music was cut by AUDIO64's own command history; with fix A it
   plays through ([H1's result](cdda-h1-result.md),
   [spec](cdda-fix-a-spec.md), [fix A's result](cdda-fix-a-result.md)).**
4. Kitahe, when convenient: whether the game went on after the fault, and
   whether it comes again at the same place, with CD music On and Off.
   Open.

## Not established

- Whether the rest of group A plays: the regional copies, Toy Ranger and
  the discs with one to three tracks. Group A's 82 is
  a count of programs that pass the checks; the sweep showed that it holds
  launchers of demo discs as well as loaders such as Quake III's.
- What Kitahe's screen fault is. (Spec Ops: answered 8 December, it
  plays with fix A, and its quiet start is the game's low default
  volume.)
- For the three demo discs and Panzer Front, which fail with CD music Off
  as well: which of the readers' stops each one meets, and whether they
  run with Background loading Off. Not this plan's work.
- Which driver runs in the discs that carry two.
- How many AUDIO64 programs share a port picker: a first look is in the
  [B2 study](cdda-group-b-exit-study.md) (75 of 173 let the library's own
  picker choose; 50 not classed). No console run on any of them yet.
- Any drive-call rate of groups B to D, and pool sizes outside group C.
  Group B's exit shapes are in the B2 study; group C's pools and group D's
  root shapes are in the [C and D study](cdda-groups-c-d-study.md), with
  what it left unmeasured (among them D's exit check outside the rules'
  rows, which it approximated).
- How much of the auxiliary's stack is spare today.
- Whether a reader without exit hooks is safe when a game loads another
  program: as it stands it is not (B2 study); what would make it safe is
  listed there and not designed.
- Anything about groups E and F on a console. Their host sizing is in the
  [sizing study](cdda-ef-sizing-study.md), with what it left unmeasured.
- Bootstrap-to-game times on Test 102, and a save, power cycle and reload on
  it.

## Scope (AGENTS.md)

- K-UI's launch check and its reasons are Games loading and the 29 November
  exception. No startup, branding or updater change. The reader stays
  manual-copy only.
- `f8807cb16561` stays byte for byte. A K-UI that learns a new exit shape
  gives those games to the CD music reader only: the installed reader's own
  stage does not know the shape, so with CD music Off they stay on the
  standalone reader, as "reader too old" games do today [inference].
- A heartbeat at the drive-call entry changes the low residents every native
  reader shares: behind a Toy switch first, the production text unchanged.
- The game programs stay in the scratchpad and are never committed.
