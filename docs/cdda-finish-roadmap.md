<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music for every CDDA disc: the roadmap to finish

Status: **a plan, 9 December 2026 (CST). Documentation only.** Nothing was
built, run or measured for it. The owner asked: "Record freestyle as
shelved and give me a concrete roadmap of exactly what we need to do to
finish up ALL of the CDDA music. I would like to know specifically where I
NEED Fable and what I could feasibly finish with Opus. my reset is tomorrow
night". Written on Opus at max effort, ultracode off.

**Update, 9 December 2026:** at the owner's word, the finish line is set
by evidence, not by the owner's ear ([Evidence levels](#evidence-levels)).
The sweep is down to one launch.

**Result, the same evening:** POD SpeedZone, Aqua GT, the PAL MDK2 and
Toy Ranger ran well and played, with no ring run dry. Speed Devils Online
crashed reaching its start screen and is shelved
([result](cdda-class-launch-result.md)). The counts below include it.

**Correction, the same day:** the first version listed both MDK2 discs as
out of reach. The US disc plays its music on its own adapter, as the owner
confirmed [record: `armada-ce-reader-test.md`, `accepted-progress.md`].
K-UI picks that adapter for the exact US program only [code:
`games_retail.c`, `games_cdda_profile.h`]. The PAL disc is another program,
so it takes the CD music reader, where it has a known risk.

**F-1, 11 December 2026:** the study is written
([cdda-f1-pool-table.md](cdda-f1-pool-table.md)). Its finding: K-UI gets a
reviewed table of start-up pools, and nothing is learned while the game
runs. Round 1 is a K-UI-only build for 5 of the 18 soundtrack discs; the
other 13 wait for reader work. The F-1 lines below stand as planned on 9
December.

**F-2, 11 December 2026:** the study is written
([cdda-f2-handover-spec.md](cdda-f2-handover-spec.md)). Its finding: the
reader cannot follow a hand-over, and it cannot stand down while a game
runs. For a disc with a launcher, K-UI starts the game's own program in
place of the launcher (a direct start). Of the 12 soundtrack discs:
- 1 in round 1, a K-UI-only build: Unreal Tournament (US);
- 2 more after a review of their game programs: Looney Tunes and Rogue
  Spear (which also needs the larger track map);
- 9 menu and demo discs are out of reach for CD music and keep CD music
  Off.

The F-2 lines below are marked where this changes them. The counts in
"In short" and "Where it could end" are not recomputed here.

It builds on the [coverage plan](cdda-coverage-plan.md) and the studies it
names. Where the two differ, the order here is the newer one.

Baseline: K-UI `2ef39f4e2f3c` and the CD music reader `36d3b303a1cd`
(rule E1, [record](cdda-e1-round.md)). The low-keep readers `116aa23527c4`,
if they are still on the card, behave like those for every game except
Freestyle Scooter, which is shelved ([shelved.md](shelved.md)).

Labels: [console] a console result; [count] a host count over the owner's
426 programs; [record] another record; [estimate].

## In short

1. **The finish line is set by evidence, not by ear** (the owner, 9
   December; [Evidence levels](#evidence-levels)). Each disc gets an
   expected outcome and the evidence for it. A launch is asked for only
   where one launch settles a whole class of discs, or for a disc with a
   known risk. The work is done when every soundtrack disc (four or more
   CD tracks) is expected to play by evidence, or is recorded as out of
   reach with the reason.
2. **Today, by evidence** [console, inference]:
   - **39 soundtrack discs should play their music.** 29 were heard (23
     games): 28 on the CD music reader, and the US MDK2 on its own
     adapter. The other 10 are regional copies and trials of games heard.
   - **About 70 discs should run with nothing to play:** 16 shown, about 54
     by evidence.
   - **8 are uncertain** (a known risk), and **25 won't play their music
     on this reader yet.**
   - **The other 284 are refused CD music.** Most launch with CD music
     Off, without their CD tracks.

   So the soundtrack games K-UI offers today are about the 23 heard. More
   need the rules and designs below, not more testing.
3. **Fable is needed for two design studies, and a third if wanted:**
   - **F-1.** Learn the game's memory pool while it runs (group E). This
     reaches 32 soundtrack discs; 18 of them are held back by nothing else
     [count].
   - **F-2.** Keep the reader through a program hand-over: loaders, and
     discs whose menu starts another program. This reaches 12 soundtrack
     discs [count]. *11 December: the study reaches 3 of them, by a
     direct start in K-UI; see the note above.*
   - **F-3, optional.** Place the lease away from the pool's bottom (group
     C). This reaches 3.

   A console diagnosis goes to Fable only after Opus has read the same
   fault twice without finding its cause. Each Fable step is one session at
   max effort and ends in a written spec. Opus builds from each spec.
4. **Opus can do everything else.** The records name no CD music step that
   ran on Fable [record]. Opus's share:
   - reading the one launch owed (POD SpeedZone; done 9 December);
   - a second room round;
   - the exit and layout rules left in groups B and D;
   - the sound-channel rule;
   - the early SDK's two families (group F);
   - the measurements and every build;
   - the everyday module.

   That work reaches up to 58 more soundtrack discs [count, upper
   bound]. Some of the early SDK's discs then wait for F-1 as well.
5. **19 soundtrack discs need work for each title, not a shared rule.**
   They are group E's 16 that never start the SDK's allocator and group
   C's 3 small pools. Each needs a map of the console's RAM, then a memory
   plan of its own: about two console rounds a title [estimate]. Opus can
   do them, title by title, if the owner wants them.
6. **15 soundtrack discs are out of reach for CD music.** 8 fail with CD
   music Off too, or run on their own modules. Speed Devils' 3 and Speed
   Devils Online are shelved. L.O.L.'s program is too large. 1 has no allocator K-UI knows,
   and 1 has no card-interrupt family ([Out of reach](#out-of-reach)).
7. **Before the reset (Opus only),** four steps:
   - one launch by the owner (POD SpeedZone), with no build (done);
   - reading its report;
   - the second room round's study and spec;
   - the host study of what is left in groups B and D.

   Two Fable briefs can be written as well, so that each Fable session
   starts on its design question ([Phase 1](#phase-1-opus-now-until-the-reset)).
8. **Console rounds left: about 15 to 33,** one behaviour change each,
   then 1 or 2 for the everyday module [estimate]. Work for single titles
   comes on top. This is a lower bound: AUDIO64 took eight rounds where
   two or three were planned [record].

## Where it stands [count, console]

These are the groups after rule E1. They come from the sizing study's
trial [count]. The E1 build's check 1 confirmed the 28 new records for the
reader and the 2 refused at the pool rule [record: cdda-e1-round.md].
Each disc sits in the first group whose check it fails.

| Group | What stops it first | Discs | Soundtrack |
|---|---|---:|---:|
| A | Nothing: K-UI offers the CD music reader | 142 | 70 |
| B | The exit check | 40 | 19 |
| C | Placement: the pool covers the program, is too small, or meets the reader's stage | 47 | 11 |
| D | No controller hook, or no layout rule for it | 37 | 10 |
| E | The heap family or its start-up call is not found | 97 | 49 |
| F | No card-interrupt family | 63 | 24 |
| | | 426 | 183 |

Group A's 70 soundtrack discs:

| Standing | Discs |
|---|---:|
| Play [console]. 28 on the CD music reader (POD SpeedZone, Aqua GT, the PAL MDK2 and Toy Ranger on 9 December): Heisei Mahjong breaks up; Ms. Pac-Man had one silence; Monaco is shown by its report only. The US MDK2 on its own adapter (the owner) | 29 |
| Asked for no CD track (Maken X ×3, Kitahe, Seimataisen) | 5 |
| Not tried: 10 regional copies and trials of games that play, Looney Tunes | 11 |
| Silent: the game leaves no two stream ports for the music (Bangai-O ×3, Boku no Tennis, Coaster Works ×2, Jet Coaster Dream 1 and 2) | 8 |
| Fail with CD music Off too (Dorimaga GD 1, DreamOn 4, Generator US, Panzer Front, Quake III ×2, Freestyle), or run on their own modules (Smash Pack) | 8 |
| Refused before launch by other checks: L.O.L. (a 5.5 MB program), Yamazaki and Rogue Spear (more tracks than the reader's track map holds) | 3 |
| Shelved: Speed Devils ×3, Speed Devils Online | 4 |
| Restarts: its launcher copies the game over the lease (Unreal Tournament US) | 1 |
| A disc of several programs (Sengoku Turb) | 1 |
| | 70 |

### Evidence levels

The owner, 9 December 2026: "You know there's no way in hell I'm
personally testing every single game, right? We are making a universal
loader - so while we don't know 100% through the experience of playing,
we should have an inkling "Games 34-90 should work based on evidence
A,B,C"."

So each disc's expected outcome rests on evidence:
- **K-UI's own checks.** A disc in group A has passed every one. Each
  rule in them has let at least one game run on the console: the
  allocator builds, the pool's placement, the exit hooks, the controller
  layouts and the card-interrupt family [record].
- **What the checks cannot see.** That is the game's sound driver, how it
  uses its sound ports, and what it does later in play. The rows below
  name the evidence for those.

Group A, all 142 discs, with CD music On:

| Expected | Discs | Soundtrack | Evidence |
|---|---:|---:|---|
| Play their music: heard | 29 | 29 | [console]. 28 on the CD music reader: Heisei Mahjong breaks up, Ms. Pac-Man had one silence, Monaco by its report only. The US MDK2 on its own adapter, which K-UI picks for that exact program; the owner confirmed its music and effects [record] |
| Should play: regional copies and trials of games heard (ChuChu Rocket PAL and J, ChuChu Tentou, Mr. Driller PAL and J, KOF Dream Match 1999 J, Sega GT US, Sega GT Homologation Special Taikenban, F1 World Grand Prix II J, Formula 1 World Grand Prix PAL) | 10 | 10 | The same game and sound driver family, and K-UI's checks pass [inference] |
| Run, and asked for no CD track | 16 | 5 | [console] |
| Should run, with nothing to play | about 54 | 0 | K-UI's checks pass. All 11 discs of this kind run on this reader since Test 91 started, two after a fix [record: base-rates §1] |
| Uncertain: a known risk | 8 | 1 | 102 Dalmatians ×3 (the whole start runs again in play), Looney Tunes, Le Mans ×2 and Soldier of Fortune (loaders, or perhaps one), Nasubi no Heya (slow on an older reader, Test 88) |
| Won't play their music on this reader yet, or shelved | 25 | 25 | [console] for 17. The other 8 by a tested copy, a K-UI check or their own route |
| | 142 | 70 | |

- **The other 284 discs** are refused CD music. Most launch with CD music
  Off, without their CD tracks [record: the corpus's route column, from an
  older K-UI]. With CD music On, K-UI stops them before launch with a
  sentence; it does not fall back by itself [record].
- **One launch can settle a class.** POD SpeedZone checks rule E1's change
  to the release hook for every game on the TAIL32 allocator. KOF Dream
  Match 1999 checked the DIRECT32 kind on 9 December [record].
- **A copy can still differ** in what the checks cannot see, such as its
  sound driver's version [inference].
- **The PAL MDK2** (T12501D 50, 751,572 bytes) is not the program the
  adapter knows (750,804 bytes), so K-UI sends it to the CD music reader
  [code]. Its music is expected to play, with gaps [inference]:
  - MDK2's own code streams on channel 63 and hands its effects out in
    turn over 0 to 62. The adapter patches that to keep two channels for
    the music. The CD music reader does not; it lends the music's channel
    to the game and takes it back a second after the game's sound ends
    [code: `toy_cdda_output.c`, Test 94's rule].
  - Test 84's survey of MDK2 found channel 63 in use in 74 and 62 in 57 of
    1,377 looks [console].
  - MDK2 also asks for its track again whenever the drive is not playing,
    and on this reader a disc read ends the play [record: Test 102].

  On 9 December it played: the game held the music's channels 1.3 s in
  about 30 s [console]. If its gaps are heard as a fault, a port rule like
  Test 100's, from the adapter's patch, is the fix (Opus).

## Fable or Opus: the rule used here

- **Fable** is for a design that has no pattern in the code yet, where a
  wrong design costs several console rounds. It is also for a console fault
  that Opus has read twice without finding the cause. The E/F sizing study
  (Opus, max) stopped at one such question and left it for Fable.
- **Opus at max** writes studies and specs that extend a pattern already
  proved on the console. Examples: a new SDK build (as E1), an exit or
  layout rule (as R1 and D-1), restart rows (as H1 and H2-A), a port rule
  (as the Toy Commander rounds), a room move (as Test 103), a measurement
  row.
- **Opus at high** builds from a written spec. **Opus at medium** packages,
  records, and reads a console result that went as expected.
- **Ultracode stays off** throughout: each step asks one question.
- **The record** [record]:
  - no CD music record names a step that ran on Fable;
  - the Speed Devils fix study and the H2 spec were written on the session
    model because Fable was at its limit;
  - H2-A, built from that spec, passed on the console.
- **Every Fable step waits for the owner's go-ahead**, each time.

## Phase 1: Opus, now until the reset

The reset is tomorrow night, 10 December. Each step happens at the owner's
word, one at a time.

### 1.1 One launch (the owner, no build)

**POD SpeedZone (US, T-17713N).** Rule E1 changed the release hook for
every game on the TAIL32 allocator; KOF Dream Match 1999 checked the
DIRECT32 kind on 9 December [record: E1 round]. One launch covers the
class. Use the files now on the card. In Games, Options: Background
loading On - New (X), CD music On. Virtual VMU stays Off. Race for two or
three minutes, and save the report while the music plays.

- **Optional, for those games only:** Toy Ranger (J, HDR-0052), MDK2
  (PAL, T12501D 50), Speed Devils Online (PAL) and Aqua GT (PAL), each
  with a known risk ([Evidence levels](#evidence-levels)). The US MDK2
  needs no launch: it keeps its own adapter.
- **No launch needed:** the 10 regional copies, which are expected to
  play by their tested copies, and the discs with nothing to play.
- **Reading the report:** Opus, medium. A stop: Opus, max. Fable only after
  two failed reads.

The list below was the sweep before the owner's word of 9 December. It
stays for reference; none of it is asked for now.

| Disc | Why |
|---|---|
| POD SpeedZone (US, T-17713N) | E1's owed control: its change to the release hook on the TAIL32 allocator |
| ChuChu Rocket (PAL, MK-5104950; J, HDR-0039), ChuChu Tentou (J, 6107384) | Copies of a game that plays (the US disc) |
| Mr. Driller (PAL, T7020D; J, T1402M) | Copies of a game that plays (the US disc) |
| KOF Dream Match 1999 (J, T3101M) | A copy of a game that plays (the US disc) |
| Sega GT (US, MK-51053), Sega GT Homologation Special Taikenban (J, 6107727) | Copies of a game that plays (the Homologation Special, Test 89) |
| F1 World Grand Prix II (J, T3002M), Formula 1 World Grand Prix (PAL, T3001D 50) | Copies of games that play |
| Toy Ranger (J, HDR-0052) | AUDIO64 with Toy Commander's own allocator at other addresses. The music may drop while the game uses channels 62 and 63 [record] |
| Speed Devils Online (PAL) | Admitted by E1. Its forerunner is shelved, so a stop is possible |
| Aqua GT (PAL) | Admitted by E1. Expected to play until its whole start runs again, then page 0x100 [record: E1 spec] |
| Monaco Grand Prix 2 (PAL) | Its music is shown by its report only. One listen settles it |
| Optional: Soldier of Fortune (PAL, 2 tracks) | Admitted by E1. Its boot may be a loader |


### 1.2 Room round 2 (Opus)

The reader's worker is full. Since H2-A its data ends exactly at the
stack ([record](cdda-h2a-delivery.md)). Rule E1 left its code 4 bytes
shorter and its data where it was ([record](cdda-e1-round.md), Room and
stack). Any new report row, port rule or worker-side hook needs room
found first. The stage has about 176 KB free.

- **The study and spec:** Opus, max. It decides what leaves the worker,
  following Test 103's pattern (stand-ins, then a page moved to the
  auxiliary).
- **The build:** Opus, high. Packaging: Opus, medium.
- **One console round** with control games only. Nothing is expected to
  change.

### 1.3 Groups B and D after E1: a host study (Opus, max; docs only)

This study reads:
- the 20 programs that E1 moved, 15 to B (6 soundtrack) and 5 to D (1
  soundtrack);
- B's seven games with exit code of their own: Aero Dancing ×2, MagForce
  ×2, Draconus, Dragons Blood, and F1 World Grand Prix J (disc 432);
- the seventh exit rule: an ordinary pair with the compact loader, for
  Sega GT (PAL) and Virtual-On;
- D's leftover shapes: D3 (Soul Fighter ×2), D4 (F1 Racing Championship),
  D6 (Guilty Gear X ×2), W (Seventh Cross, Marionette Handler) and S
  (Stunt GP).

It gives one spec for the next widening round. The exit rules need a new
K-UI and a new reader [record: the C/D study].

### 1.4 The Fable briefs (Opus, medium; docs only)

One page for each of F-1 and F-2:
- the question;
- what is ruled out;
- the files to start from;
- the output wanted.

This saves Fable from finding its own way in.
F-1's brief starts from the sizing study's section "For Fable: the design
question".

### What Opus can do before tomorrow night

- 1.1's reading, once the owner runs it;
- 1.2's study and spec, and likely its build;
- 1.3;
- 1.4.

1.2's console round and the rounds after it follow the owner's time.

## Phase 2: Fable, after the reset

Each step is one session at max effort, with ultracode off and the owner's
go-ahead first. Each ends in a written spec, or a finding that the design
cannot be done safely.

| Step | The question | Soundtrack discs | Start from |
|---|---|---:|---|
| **F-1** (first: the largest reach) | Can K-UI launch a game whose pool it cannot prove, and the reader learn the pool at the start-up call, then step aside with no page if the pool fails the checks? | 18 that lack only the pool: Roadsters ×2, Suzuki Alstare ×2, Vigilante 8 Second Offense ×2, Dave Mirra ×2, Hydro Thunder (PAL), Monaco ×2, PenPen ×2, Rippin' Riders, Snow Surfers, Spec Ops II (PAL), Star Wars Demolition ×2. Then 14 more that also need another rule, and the early SDK's discs that land in E | [Sizing study](cdda-ef-sizing-study.md), "For Fable"; [lease-starves-pool.md](lease-starves-pool.md) |
| **F-2** | Can the reader keep going, or stand down cleanly, when the game hands over to another program? There are two cases: a launcher that loads the game over the lease, and a disc menu that starts a program | 12: Unreal Tournament US, Looney Tunes, Rogue Spear (also over the track map), Sengoku Turb, DreamOn 1, and B's 7 magazine, demo and launcher discs | [UT diagnosis](cdda-unreal-diagnosis.md); E1 spec 8.2 (the loaders); [H2-A's result](cdda-h2a-result.md) (Sengoku's page) |
| **F-3** (optional; first put its question in F-1's brief) | Can the lease sit above a start-up stack that lives at the pool's bottom? | 3: Centipede (US), Walt Disney World Quest ×2 | [C/D study](cdda-groups-c-d-study.md), "The start-up stack"; [cdda-small-lease.md](cdda-small-lease.md) |
| **F-4** (only if needed) | A console fault that Opus has read twice without finding the cause | — | That round's record |

**Not worth Fable for CD music** [count]:
- **Moving the reader off the low area:** of the games that write there, only
  Freestyle and What's Shenmue have soundtracks. Shenmue and Rush 2049
  have one to three tracks.
- **A heartbeat without the controller:** D's 12 discs without a usable
  driver have no soundtracks.
- **Speed Devils' textures:** shelved.

**Fable sessions in all:** two, plus F-3 if F-1 does not settle it, plus
0 to 2 diagnoses [estimate].

## Phase 3: Opus builds and console rounds

Each round has one behaviour change and is compared on the console before
the next. The order is by reach and readiness:

| # | Round | Needs | Soundtrack discs it can reach [count] | Rounds [estimate] |
|---|---|---|---:|---|
| 1 | POD SpeedZone (1.1); optional: Toy Ranger, MDK2 (PAL), Speed Devils Online, Aqua GT | — | **Done 9 December**: 3 play, 1 shelved | — |
| 2 | Room round 2 | 1.2's spec | — | 1 |
| 3 | B and D rules (from 1.3) | A new K-UI and reader (room round 2 not needed) | up to 19: B 12, D 7. Built for 12: g, h, i, census, D3, D4. **Run 9 December** ([record](cdda-bd-round.md)): 6 of 8 new discs play (g ×3, h, census, D3). MagForce stops on its own moved stack (a reader fix like UT's); F1 Racing Championship sets up its heap before its hardware (a K-UI refusal, or a later study for its music) | 1 or 2 |
| 4 | Stream ports: two music ports when the game takes its own | Room; an Opus study first (as the Toy Commander port study) | 8 | 1 to 3 |
| 5 | Measuring: Ms. Pac-Man's silence (a level row) and Heisei's dry ring | Room | 2 to clean | 1, then 1 or 2 fixes |
| 6 | Follow-ups, only if needed: the PAL MDK2's ports if its gaps are heard as a fault; 2.01 restart rows for Aqua GT and 102 Dalmatians if their starts run again | The owner's word | — | 0 to 2 |
| 7 | The early SDK: a card-interrupt table rule and a controller driver family for pd 1.07 and 1.09 | An Opus study and spec first (as E1). Fable only if the old drivers have no hook of today's kind | up to 23. About half are expected to land in E afterwards and wait for F-1 | 2 to 4 |
| 8 | The run-time pool. **Study written 11 December** ([spec](cdda-f1-pool-table.md)): a reviewed pool table in K-UI; 5 in round 1, K-UI only; 13 after reader work | F-1's spec | 18, then up to 14 more with round 3's rules | 2 to 4 |
| 9 | The hand-over. **Study written 11 December** ([spec](cdda-f2-handover-spec.md)): no stand-down or follow in the reader; K-UI starts the game program behind a launcher. 1 in round 1 (Unreal Tournament US), K-UI only; it can share round 8's first build. 2 more after file reviews. 9 menu and demo discs are out of reach | F-2's spec | 3 of the 12 | 1 to 3 (was 2 to 4) |
| 10 | Stops in rounds 3 to 9 | — | — | About 3 to 8 (base rate: a third of new discs stop at their first run [record: base-rates §2]) |
| 11 | Optional, small: the track map over 80 tracks (Yamazaki, then Rogue Spear); C's short tail (Expendable J, Millennium Soldier, first launch only) | Room | 3 | 1 each |
| | **Total before the everyday module and work for single titles** | | | **about 14 to 32** (15 to 33 before F-2's study) |

Work for single titles, at the owner's choice: one map of the console's
RAM, then a memory plan and a round, for each title [estimate: two rounds
a title]:
- Group E's 16 soundtrack discs with no SDK start-up (Deep Fighter ×4,
  Mortal Kombat Gold ×3, South Park Rally ×2, TrickStyle ×2, Test Drive
  V-Rally, V-Rally 2 EE, Fire Pro Wrestling D, Fisheyes Wild, Reel Fishing
  Wild);
- group C's 3 small pools (Shutokou Battle, Tokyo Highway Challenge, Tokyo
  Xtreme Racer).

K-UI already has such plans for Crazy Taxi 2 and The House of the Dead 2
[code]. The CD music reader's use of one is designed for Sakatsuku, but
not built [record]. The first title's spec: Opus, max. Fable only if the
reader cannot take a plan.

## Phase 4: finishing (Opus)

- **The everyday module:** the test report out, a stop page of its own,
  and the reason in Diagnostics. Spec: Opus, max. Build: Opus, high. 1 or 2
  rounds. It comes last because the report is how every game is measured.
- **The discs with one to three tracks, or one short track:** no sweep.
  They are expected to run by evidence ([Evidence levels](#evidence-levels));
  a launch only where a class is new.
- **The updater's catalog entry:** only at the owner's word (AGENTS.md).
- **Virtual VMU On with CD music:** shelved by the owner, so not in this
  plan.

## Every soundtrack disc, by lever [count]

| Group | Class | Soundtrack discs | Lever | Who |
|---|---|---:|---|---|
| A | Play, or asked for none (the US MDK2 on its own adapter; Heisei and Ms. Pac-Man not yet clean: round 5) | 34 | Done, or nearly | — |
| A | Copies of games heard | 10 | Expected to play by evidence; no launch | — |
| A | Not tried, with a known risk | 1 | Looney Tunes: a direct-start row, after a review of its game program ([F-2](cdda-f2-handover-spec.md), 6) | Opus |
| A | Silent ports | 8 | A port rule | Opus |
| A | Track map | 2 | A larger map (Rogue Spear also needs a direct-start row: F-2, 6) | Opus |
| A | Loader, several programs | 2 | UT US: direct start, round 1 (F-2, 5). Sengoku: a disc menu, out of reach for CD music (F-2, 8) | Opus for UT US |
| A | Out | 13 | — | — |
| B | Own exit code; the seventh rule; E1's new ones | 12 | Exit rules | Opus (1.3) |
| B | Magazine, demo and launcher discs | 7 | None: F-2 found no way for disc menus. They keep CD music Off | Out |
| C | Short tail | 5 | Trim rule (2 in practice; Incoming ×2 too large; Expendable US also needs the data-word proof) | Opus |
| C | Start-up stack | 3 | The lease above the stack | Fable F-3, then Opus |
| C | Small pools | 3 | Per title | Opus |
| D | D3, D4, W, S, E1's one | 7 | Layout rules | Opus (1.3) |
| D | D6 (Guilty Gear X ×2) | 2 | A layout rule. Their sound driver is AICADRV, which the reader does not play, so they would stay silent | Opus, low value |
| D | D5 (DreamOn 1) | 1 | None: a disc menu (F-2, 8). Its layout rule is not worth building for CD music | Out |
| E | Lack only the pool | 18 | The run-time pool | Fable F-1, then Opus |
| E | The pool and another check | 14 | F-1, then rules as in 1.3 | Fable F-1, then Opus |
| E | Never start the SDK's allocator (E2) | 16 | Per title | Opus |
| E | No allocator found (E1x) | 1 | — | Out |
| F | Early SDK | 23 | Two families, then layout and exits | Opus; some then need F-1 |
| F | No family (What's Shenmue) | 1 | — | Out |
| | | **183** | | |

Out of A's 70: 8 fail with CD music Off too or run on their own modules,
3 Speed Devils, Speed Devils Online and L.O.L. That is 13. With E1x and
F's one, it makes the 15 below.

## Out of reach

- **Not a CD music fault (8):** Dorimaga GD 1, DreamOn 4, Generator US,
  Panzer Front, Quake III ×2 and Freestyle fail with CD music Off too
  [console]. Smash Pack plays on its own accepted modules, which K-UI
  picks only with CD music Off [code]; they stay exactly as accepted
  (AGENTS.md). F-2 found no way for disc menus, so the three menu discs
  do not come back by it. Quake III ×2 have a launcher of Unreal
  Tournament's kind and might return by a direct start [inference:
  [F-2](cdda-f2-handover-spec.md), 6].
- **Disc menus (9), from F-2's study of 11 December:** Sengoku Turb
  F.I.D, DreamOn 1, DreamOn HW2, Dreamcast Express Extra, Dreamcast
  Generator (J), Dreamcast Magazine GD Vol 3, 5 and 8, and Visual Park.
  Their menus start other programs, which the reader cannot follow. They
  keep CD music Off. These 9 are not in the 15 above.
- **Shelved (4):** Speed Devils US, PAL and J, and Speed Devils Online. Sakatsuku 1 and 2 are
  shelved too, but they have one track each.
- **Too large (1):** L.O.L.'s 5.5 MB program.
- **No allocator or family K-UI knows (2):** Idol Janshi (E1x) and What's
  Shenmue (F0).

[estimate] **Where it could end:**
- Opus's work alone could take the soundtrack discs expected to play
  from 39 today to about 45 to 60.
- Fable's two designs, once built, could add about 10 to 20 more.
  (Written before the studies. F-2's share is now 1 to 3.)
- The work for single titles could add up to about 10.

The base rates behind these: of new discs that asked for music, 47% played
at the first run and 65% in the end [record: base-rates §2]. Copies are
taken to play like the disc already tested.

## Not established

- **The post-E1 groups:** the split (15 to B, 2 to C, 5 to D, 9 stay in E)
  is the sizing study's trial count. The E1 build's check 1 counted only
  the 28 records and the 2 refusals with production code.
- **The B and D programs that E1 moved:** their shapes are not read. Study
  1.3 reads them.
- **Room round 2:** whether it can find the room needed.
- **Fable's designs:** whether F-1 and F-2 can be done safely at all. Opus
  has not tried them; the sizing study declined F-1. *11 December: both
  studies are written. Neither design is safe as it was asked. Each
  study gives a K-UI-only way in its place: a reviewed pool table (F-1),
  and a direct start for launcher discs (F-2). Neither has run on a
  console.*
- **The early SDK:** the pd 1.07 and 1.09 controller drivers have not been
  read.
- **Memory plans for single titles:** the CD music reader has never run on
  one.
- **The evidence levels:** an expected outcome is inference from K-UI's
  checks, tested copies and base rates. A copy can still differ in what
  the checks cannot see. The discs with one to three tracks, or one short
  track, are mostly not run.
- **This plan itself:** no console run, and no independent review.

## Model, effort and ultracode for each step

| Step | Model and effort | Ultracode |
|---|---|---|
| 1.1 Reading the launch | Opus, medium; a stop: Opus, max | Off |
| 1.2 Room round 2 | Study and spec: Opus, max. Build: Opus, high. Package and record: Opus, medium | Off |
| 1.3 Groups B and D after E1 | Opus, max | Off |
| 1.4 The two Fable briefs | Opus, medium | Off |
| Port study and rule; measurements; follow-ups; the early SDK; the track map; work for single titles | Studies and specs: Opus, max. Builds: Opus, high | Off |
| F-1, F-2, F-3 | **Fable at max. This uses the owner's Fable usage: ask first, every time** | Off |
| Builds from F-1 and F-2 | Opus, high | Off |
| A console fault Opus has read twice without a cause | **Fable at max, ask first** | Off |
| The everyday module | Spec: Opus, max. Build: Opus, high | Off |
