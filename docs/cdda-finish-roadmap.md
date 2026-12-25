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

**Update, 12 December 2026: the counts.** Opus, medium; documentation
only. The counts are recomputed for every console result since 9
December: round 3 ([record](cdda-bd-round.md)), F-1 and F-2 round 1
([record](cdda-f1-f2-round-1-delivery.md)), the serial route re-bind
([record](cdda-sci-route-rebind-round-1-delivery.md)), the fixed wait
([record](cdda-wait-all-round-1-delivery.md)), MagForce's stack
([record](cdda-magforce-stack-round-1-delivery.md)), the TMU2 reset
([record](cdda-tmu2-reset-round-1-delivery.md)) and room round 2
([record](cdda-room-round-2-delivery.md)). Of the 183 soundtrack discs:
- **41 heard** [console]: 40 on the CD music reader, and the US MDK2 on
  its own adapter. Was 29.
- **14 should play by evidence** [inference]: regional copies and trials
  of games heard, not run. Was 10. They are not counted as heard.
- **5 run and ask for no CD track** [console]. As before.
- **76 within reach by a shared lever** (a rule or a design) and **23 by
  work for each title** [count, record].
- **24 out of reach**: the 15 of 9 December and the 9 disc menus of F-2's
  study, which were listed apart. No disc moved in or out.

The tables in [Where it stands](#where-it-stands-count-console),
[Every soundtrack disc, by lever](#every-soundtrack-disc-by-lever-count),
[Phase 3](#phase-3-opus-builds-and-console-rounds) and
[Out of reach](#out-of-reach) carry these counts, with the 9 December
figures beside them. The text of 9 December otherwise stands as written.

**Update, 18 December 2026: the counts.** Written on Opus at medium
effort; documentation only. Nothing was built, run or measured for it.
It recounts every console result since the 12 December update, from
[accepted-progress.md](accepted-progress.md) (12 to 15 December) and the
records it links. Soundtrack disc: 4 or more HD audio tracks in
`docs/evidence/cd-audio-corpus-2026-11-20/games.json` [count]. It agrees
with the recount in
[Every soundtrack disc, by lever](#every-soundtrack-disc-by-lever-count)
(69 heard, 17 by evidence) [count]. Of the 183 soundtrack discs:
- **69 heard** [console]: 68 on the CD music readers, and the US MDK2 on
  its own adapter. Was 41.
- **17 should play by evidence** [inference]: regional copies and trials
  of games heard, not run. Was 14. They are not counted as heard.
- **5 run and ask for no CD track** [console]. Was 5.
- **42 within reach by a shared lever** (a rule or a design) [count].
  Was 76.
- **23 within reach by work for each title** [count, record]. Was 23.
- **27 out of reach or shelved** [record]. Was 24. The 24 of 12 December
  stand. The 3 added are shelved by the owner, not found out of reach:
  Jet Coaster Dream 2 (J) on 12 December (music plays, no picture) and
  Roadsters (PAL, US) on 15 December. The 12 December count already put
  the shelved Speed Devils discs here.

The 28 discs heard since 12 December, and the round that admitted each
[console; record: accepted-progress.md]:
- Stream ports round 1 (12 December, reader `87b0cf7e4123`): Coaster
  Works (US), Boku no Tennis Jinsei (J), Bangai-O (US), Bangai-O (PAL).
- Early SDK round 1 (12 December, reader `2e92c839c1aa`): Wetrix+ (US).
- The CART lease reader (13 December, `be05b52800ec`): CART Flag to Flag
  (US), Super Speed Racing (J).
- pd 1.07 round 2 (13 December, K-UI `3ec361b0fabb`): PenPen TriIcelon
  (J, T17001M, two programs) and PenPen Trial Version (J).
- pd 1.07 round 3 (13 December, K-UI `98e7183e1f40`): Incoming (J), Puyo
  Puyoon (J, retail and Taikenban), Seventh Cross (J). Tetris 4D also
  played; it has 2 HD tracks, so it is not a soundtrack disc. Seventh
  Cross is counted by its report: the game paused its CD track after 5.9
  s, and the owner did not hear it [console].
- pd 1.07 round 4 (14 December, K-UI `fb41effd8238`): Godzilla
  Generations (J), Monaco Grand Prix Racing Simulation 2 (J).
- F-1 later kinds round 1 (14 December, K-UI `e3690f642191`): Star Wars
  Demolition (PAL, US).
- F-1 later kinds round 2 (14 December, K-UI `31305dc93085`): Rippin'
  Riders (US), Snow Surfers (PAL), Spec Ops II (PAL).
- F-1 later kinds round 1b (14 December, K-UI `8eec1e9b3db7`): Vigilante
  8: Second Offense (PAL, US).
- F-1 later kinds round 3 (14 December, K-UI `24e67e824a4c`): Suzuki
  Alstare Extreme Racing (PAL, US), F1 Racing Championship (PAL).
- Fix A1 (15 December, reader `75805fbde542`): Dave Mirra Freestyle BMX
  (PAL, US).

Fixes S1, S2 and S5 and the launch-preparation speed-up (14 and 15
December) shortened launches. They admitted no disc [record]. Round 2b
(14 December) admitted Cool Boarders Burrrn (J, 6107174), which played;
it has 1 HD track, so it is not a soundtrack disc [console, count].

The 3 copies added to "should play by evidence" [record]:
- Coaster Works (PAL) and Bakuretsu Muteki Bangaioh (J): they take the
  same port-split rows as their heard copies
  ([record](cdda-stream-ports-round-1-delivery.md#accepted-12-december-2026)).
- Wetrix+ (PAL): a copy by evidence of Wetrix+ (US), as the early SDK
  round 1 acceptance records.

Left out, with the reason [record]:
- Vigilante 8: Second Battle (J): round 1b refuses it
  ([record](cdda-f1-later-round-1b-delivery.md)).
- Incoming (PAL, US): C's short tail, too large; no record shows them
  admitted.
  *Corrected 25 December 2026:* they are not too large. The reader has room
  beside them, and K-UI can check them in pieces
  ([study](cdda-large-programs-study.md)).
- Seventh Cross Evolution (US): group D's W, work for its own title.
- Jet Coaster Dream (J): it needs no row, but it has not been run. No
  record says it passes the same rule as a heard disc. It is counted
  within reach (one launch), not by evidence.

Pending, not counted as heard:
- Re-Volt (PAL, US, J) ×3: group E round 1 is built and delivered
  (K-UI `2dd9a4d6d048`, reader `713ffc33dbcf` unchanged,
  [record](cdda-group-e-round-1-delivery.md)). Its console run is
  awaited [record].
- The A/B R3 candidates on branch `codex/cdda-ab-r3`: Marionette Handler
  2 (J), MagForce Racing (US), UEFA Dream Soccer (E), Expendable (US),
  Millennium Soldier (E), Rush 2049 EU beta. They are host-checked only
  and not on Main, so they are not counted. Each stays in its 12
  December row. The corpus lists every Rush 2049 disc with 1 HD track;
  whether the beta is a soundtrack disc is not settled by the records.
- Viva Rock Vegas (E): on hold. It reached its menus with music, then
  reset entering a race [record: the branch's
  `docs/evidence/cdda-ab-r3/history/R2.md`]. It stays in group E; which
  E row is not settled by the records.

The tables in [Where it stands](#where-it-stands-count-console),
[Every soundtrack disc, by lever](#every-soundtrack-disc-by-lever-count),
[Phase 3](#phase-3-opus-builds-and-console-rounds) and
[Out of reach](#out-of-reach) carry these counts, with the 12 December
figures beside them.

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

   **Update, 12 December 2026** [console, inference, count]:
   - **55 soundtrack discs should play their music.** 41 were heard: 40
     on the CD music reader, and the US MDK2 on its own adapter. The 12
     new ones:
     - round 3: Sega Extreme Sports (E), EOS (E), Sega GT (E), Kao the
       Kangaroo (E), F1 World Grand Prix V1.011 (J), Soul Fighter (E);
     - MagForce Racing (E), after its stack and TMU2 rounds (accepted 12
       December);
     - Unreal Tournament (US), by the direct start;
     - PenPen (PAL), PenPen TriIcelon (US), Monaco Grand Prix (US, after
       the serial route re-bind) and Racing Simulation Monaco GP (PAL,
       17701D), by the F-1 rows.
   - **The other 14 are copies, not heard** [inference]: the 10 of 9
     December, and Sega Extreme Sports (J), Xtreme Sports (U), Kao the
     Kangaroo (U) and Soul Fighter (U). Each passes the same rule as its
     heard copy [count: round 3's check, 12 soundtrack discs admitted].
   - **Group A now holds 168 programs, 87 of them soundtrack discs**
     [count]. The other 258 programs are refused CD music.
   - **Two new A discs stop:** F1 Racing Championship (E: its heap before
     its hardware) and Hydro Thunder (PAL: a disc read into sound memory,
     refused by every reader, also with CD music Off). NFL Blitz 2001
     (1 to 3 tracks) stops too, cause not shown [console].
   - The rows of non-soundtrack programs (about 70 with nothing to play,
     8 uncertain) were not recounted.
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
   *Corrected 25 December 2026:* L.O.L. is not too large. K-UI can check it
   in pieces ([study](cdda-large-programs-study.md)).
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

**Update, 12 December 2026, to points 3 to 8** [record, count, estimate]:
- **F-1 and F-2 (point 3)** are studied. Their first rounds ran on 11
  December: 5 soundtrack discs heard (Unreal Tournament US, PenPen ×2,
  Monaco ×2). Hydro Thunder (PAL) stops on every reader.
- **Work for each title (point 5): 23 soundtrack discs**, was 19. The 4
  added: Virtual-On (J), which round 3's rule g sends to C's small pools;
  Seventh Cross Evolution, Marionette Handler and Stunt GP, for which
  study 1.3 found no layout rule [record:
  [study](cdda-groups-b-d-after-e1-study.md)].
- **Out of reach (point 6): 24 soundtrack discs**, the 15 above and the
  9 disc menus. No change since 9 December.
- **Console rounds (point 8):** 7 ran from 9 to 12 December. About 10
  to 27 remain, then 1 or 2 for the everyday module [estimate; see
  [Phase 3](#phase-3-opus-builds-and-console-rounds)].

## Where it stands [count, console]

These are the groups after rule E1. They come from the sizing study's
trial [count]. The E1 build's check 1 confirmed the 28 new records for the
reader and the 2 refused at the pool rule [record: cdda-e1-round.md].
Each disc sits in the first group whose check it fails.

**Update, 12 December 2026.** The table now counts K-UI `70cec325e38a`
(round 3's rules and F-1's six rows) [count, record]:
- Round 3 admits 20 programs, 12 of them soundtrack discs: 16 from B
  (9 soundtrack) and 4 from D (3). Virtual-On (J) moves from B to C; Max
  Steel (no soundtrack) from D to B [count: round 3's check over the
  426, [record](cdda-bd-round.md)].
- F-1's rows admit 6 programs from E, 5 of them soundtrack discs [count:
  [F-1 study](cdda-f1-pool-table.md), the prototype over the 426].
- F-2's direct start changes no group: Unreal Tournament (US) was in A.
- The split inside B to F is otherwise the 9 December one.

| Group | What stops it first | Discs | Soundtrack | 9 December: discs, soundtrack |
|---|---|---:|---:|---|
| A | Nothing: K-UI offers the CD music reader | 168 | 87 | 142, 70 |
| B | The exit check | 24 | 9 | 40, 19 |
| C | Placement: the pool covers the program, is too small, or meets the reader's stage | 48 | 12 | 47, 11 |
| D | No controller hook, or no layout rule for it | 32 | 7 | 37, 10 |
| E | The heap family or its start-up call is not found | 91 | 44 | 97, 49 |
| F | No card-interrupt family | 63 | 24 | 63, 24 |
| | | 426 | 183 | 426, 183 |

Group A's 87 soundtrack discs, 12 December 2026:

| Standing | Discs | 9 December |
|---|---:|---:|
| Heard [console]. 40 on the CD music reader, and the US MDK2 on its own adapter. The 29 of 9 December; round 3's six (Sega Extreme Sports E, EOS E, Sega GT E, Kao E, F1 World Grand Prix V1.011 J, Soul Fighter E); MagForce Racing (E); Unreal Tournament (US); PenPen (PAL), PenPen TriIcelon (US), Monaco Grand Prix (US), Racing Simulation Monaco GP (PAL, 17701D). Not clean: Heisei Mahjong breaks up; Ms. Pac-Man fell silent three times (round 5); Sega Extreme Sports (E) stopped once in four runs ([shelved](shelved.md)); 17701D ran one ring dry | 41 | 29 |
| Asked for no CD track (Maken X ×3, Kitahe, Seimataisen) [console] | 5 | 5 |
| Should play by evidence, not run [inference]: the 10 regional copies and trials of 9 December, and Sega Extreme Sports (J), Xtreme Sports (U), Kao the Kangaroo (U), Soul Fighter (U), each admitted by the same rule as its heard copy | 14 | 10 |
| Not tried, with a known risk: Looney Tunes (a direct-start row, after a review of its game program) | 1 | 1 |
| Silent: the game leaves no two stream ports for the music (Bangai-O ×3, Boku no Tennis, Coaster Works ×2, Jet Coaster Dream 1 and 2) | 8 | 8 |
| Stop, new [console]: F1 Racing Championship (E: heap before hardware; the late route bind), Hydro Thunder (PAL: a disc read into sound memory that every reader refuses) | 2 | — |
| Fail with CD music Off too (Dorimaga GD 1, DreamOn 4, Generator US, Panzer Front, Quake III ×2, Freestyle), or run on their own modules (Smash Pack) | 8 | 8 |
| Refused before launch by other checks: L.O.L. (a 5.5 MB program), Yamazaki and Rogue Spear (more tracks than the reader's track map holds) | 3 | 3 |
| Shelved: Speed Devils ×3, Speed Devils Online | 4 | 4 |
| Restarts: Unreal Tournament (US). Now heard, by the direct start | 0 | 1 |
| A disc of several programs (Sengoku Turb): a disc menu, out of reach | 1 | 1 |
| | 87 | 70 |

Group A's 70 soundtrack discs, as written 9 December:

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

**Update, 18 December 2026** [count, record]. The soundtrack column
moves the 26 soundtrack discs admitted since 12 December into A: 13
from E (F-1 later kinds' 11 heard and Roadsters ×2, now shelved) and 13
from F (the early SDK's 12 heard and Wetrix+ PAL). B, C and D did not
move. The program column (all 426) is not recounted here.

| Group | Soundtrack, 18 December | 12 December |
|---|---:|---:|
| A | 113 | 87 |
| B | 9 | 9 |
| C | 12 | 12 |
| D | 7 | 7 |
| E | 31 | 44 |
| F | 11 | 24 |
| | 183 | 183 |

- The launch check gives a slightly different figure. The recount of 13
  to 15 December finds 109 soundtrack discs READY on K-UI
  `24e67e824a4c` [count]. Round 2b's K-UI adds Roadsters ×2 [record:
  [delivery](cdda-f1-later-round-2b-delivery.md), READY 195 to 198 of
  the 426]. A is a group, not the launch check: L.O.L., for one, is in
  A and refused before launch. What makes up the rest of the gap is not
  settled by the records.

Group A's 113 soundtrack discs, 18 December 2026:

| Standing | Discs | 12 December |
|---|---:|---:|
| Heard [console]: the 41 of 12 December and the 28 since (listed in the 18 December update above) | 69 | 41 |
| Asked for no CD track [console] | 5 | 5 |
| Should play by evidence, not run [inference]: the 14 of 12 December, Coaster Works (PAL), Bakuretsu Muteki Bangaioh (J), Wetrix+ (PAL) | 17 | 14 |
| Not tried, with a known risk: Looney Tunes | 1 | 1 |
| Not tried, needs no row: Jet Coaster Dream (J) | 1 | — |
| Silent ports | 0 | 8 |
| Stop: Hydro Thunder (PAL) [console]. F1 Racing Championship is now heard | 1 | 2 |
| Fail with CD music Off too, or run on their own modules | 8 | 8 |
| Refused before launch by other checks (L.O.L., Yamazaki, Rogue Spear) | 3 | 3 |
| Shelved: Speed Devils ×3, Speed Devils Online, Jet Coaster Dream 2, Roadsters ×2 | 7 | 4 |
| A disc menu (Sengoku Turb) | 1 | 1 |
| | 113 | 87 |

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

*Update, 12 December 2026:* this table is as of 9 December. For the
soundtrack column today: heard 41, copies of games heard 14 (the four
added are round 3's admitted copies), asked for no track 5, uncertain 1
(Looney Tunes), won't play yet or shelved 26 (Unreal Tournament US out;
F1 Racing Championship and Hydro Thunder PAL in). The 26 non-soundtrack
programs that joined A were not sorted into these rows; NFL Blitz 2001
among them stops [console]. See [Where it stands](#where-it-stands-count-console).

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
  *Corrected 25 December 2026:* the Speed Devils Online disc that ran on 9
  December was the US one ([study](cdda-speed-devils-online-study.md)).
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
| 2 | Room round 2 | 1.2's spec | — | 1. **Done: built, run and accepted 12 December** (`99d6c6eb6b93`, [record](cdda-room-round-2-delivery.md)): 4,612 bytes free in the worker |
| 3 | B and D rules (from 1.3) | A new K-UI and reader (room round 2 not needed) | up to 19: B 12, D 7. Built for 12: g, h, i, census, D3, D4. **Run 9 December** ([record](cdda-bd-round.md)): 6 of 8 new discs play (g ×3, h, census, D3). MagForce stops on its own moved stack (a reader fix like UT's); F1 Racing Championship sets up its heap before its hardware (a K-UI refusal, or a later study for its music). **Done** (12 December): MagForce (E) plays after its stack round and the TMU2 reset, accepted; F1 Racing Championship waits for the late route bind (row 8) | 1 or 2. **1 run.** Left: 0 or 1 (the handoff's 2b for F1 Racing Championship, at the owner's choice) |
| 4 | Stream ports: two music ports when the game takes its own | Room; an Opus study first (as the Toy Commander port study). **Study 12 December** ([spec](cdda-stream-ports-spec.md)): 7 by a port-split list; Jet Coaster Dream (J) needs none. **Built, run and accepted 12 December** (`87b0cf7e4123`, [record](cdda-stream-ports-round-1-delivery.md)): 4 heard (Coaster Works US, Boku no Tennis, Bangai-O US and PAL); 2 copies by evidence; Jet Coaster Dream 2 plays music with no picture, shelved; Jet Coaster Dream still to try | 8 | 1 to 3 |
| 5 | Measuring: Ms. Pac-Man's silence (a level row) and Heisei's dry ring | Room | 2 to clean | 1, then 1 or 2 fixes |
| 6 | Follow-ups, only if needed: the PAL MDK2's ports if its gaps are heard as a fault; 2.01 restart rows for Aqua GT and 102 Dalmatians if their starts run again | The owner's word | — | 0 to 2 |
| 7 | The early SDK: a card-interrupt table rule and a controller driver family for pd 1.07 and 1.09 | An Opus study and spec first (as E1). Fable only if the old drivers have no hook of today's kind. **Round 1 built and delivered 12 December** (K-UI `daa1ec0316e1`, reader `2e92c839c1aa`, [record](cdda-early-sdk-round-1-delivery.md)): pd 1.09 as family 4 for 7 programs. **Run 12 December**: Wetrix+ (U) plays with music (99.8 s, 0 dry); CART (U) stops at the stage's table check (phase 0A, 07), its image in memory no longer equals the file, as Super Speed Racing's; the three controls play. **Accepted 12 December.** CART diagnosed ([spec](cdda-early-sdk-cart-spec.md)): syInt 1.05's nesting install routine; a reader-only fix for CART and Super Speed Racing was built and delivered 12 December (reader `8f3c7caca525`, [record](cdda-early-sdk-cart-delivery.md)). **Run 12-13 December**: the table check passes, then the reader's own GD service stops both games (a page labelled as a caught exit, code 0x100); not accepted; [diagnosis](cdda-early-sdk-cart-exit-diagnosis.md): the stop-page build (`990176ee5645`, 13 December) shows a refused disc request: SOUND.BIN read into `00048B40`, not RAM; where that buffer comes from is open. A diagnostic stop page that tells them apart was built and delivered 13 December (reader `990176ee5645`, [record](cdda-early-sdk-cart-stop-page-delivery.md)). The cause, the lease starving the pool at start-up, and its fix F1, a 0x37000 lease for these two only: built and delivered 13 December (K-UI `d72ce8cbc8c1`, reader `be05b52800ec`, [record](cdda-early-sdk-cart-lease-delivery.md)). **Run 13 December: CART (U) and Super Speed Racing (J) play with music** (51.6 s and 55.6 s, 0 dry; [result](cdda-early-sdk-cart-lease-delivery.md#console-result-13-december-2026)). **Accepted 13 December.** Next in this row: pd 1.07 round 2 ([spec](cdda-early-sdk-pd107-spec.md)): **built and packaged 13 December** (K-UI `3ec361b0fabb`, reader `372697beaff9`, [record](cdda-early-sdk-pd107-round-2-delivery.md)) for the three PenPen discs; the independent read found no defect. **Run 13 December: the three PenPen discs (J) play with music** (45.7, 44.1 and 28.3 s, 0 dry; the two controls as before; [result](cdda-early-sdk-pd107-round-2-delivery.md#console-result-13-december-2026)). **Accepted 13 December.** Next in this row: round 3, the RAM-end tolerance (5 programs): built and delivered 13 December (K-UI `98e7183e1f40`, reader `36dda6dc085a`, [record](cdda-early-sdk-pd107-round-3-delivery.md)). **Run 13 December: all five start and play** (Incoming, Puyo Puyoon ×2, Seventh Cross, Tetris 4D; 0 dry); Seventh Cross's CD music only 5.9 s, paused by the game; the report pages' reboot refused for Tetris 4D and Puyo Puyoon ×2 (shelved as a note). **Accepted 13 December.** Next: round 4, Godzilla and Monaco ([spec](cdda-early-sdk-pd107-round-4-spec.md)): built and delivered 13 December (K-UI `fb41effd8238`, reader `36dda6dc085a` unchanged, [record](cdda-early-sdk-pd107-round-4-delivery.md)). **Run 14 December: both play with music** (Monaco 2 (J) 60.5 s, Godzilla Generations 122.6 s, 0 dry; [result](cdda-early-sdk-pd107-round-4-delivery.md#console-result-14-december-2026)). **Accepted 14 December.** All ten pd 1.07 programs play. Next: the F-1 later kinds study: round 1 (the zero tail) built and delivered 14 December (K-UI `e3690f642191`, reader `005d600b1889`, [record](cdda-f1-later-round-1-delivery.md)); **run 14 December: Star Wars Demolition ×2 play with music, accepted**; Vigilante 8 ×2 stop (fault code 5), under diagnosis; round 2 (the second heap calls) built and delivered 14 December (K-UI `31305dc93085`, reader `76ed0379abc9`, [record](cdda-f1-later-round-2-delivery.md)); **run 14 December: Rippin' Riders, Snow Surfers and Spec Ops II play with music, accepted**; Vigilante 8 diagnosed (driver family 3 start-up not recognised; [spec 1b](cdda-f1-later-round-1b-spec.md)); round 1b built and delivered 14 December (K-UI `8eec1e9b3db7`, reader `ccc4bb8af0f3`, [record](cdda-f1-later-round-1b-delivery.md)); **run 14 December: Vigilante 8: Second Offense ×2 play with music, accepted** (input lag the same with CD music Off, so not the reader's); round 3 specified ([spec](cdda-f1-later-round-3-spec.md)); round 3 (the late route bind) built and delivered 14 December (K-UI `24e67e824a4c`, reader `40a75f064390`, [record](cdda-f1-later-round-3-delivery.md)): F1 Racing Championship, Suzuki Alstare ×2 and Dave Mirra ×2, console run pending; fix A1 (the disc check left to the reader's resident, for Dave Mirra ×2; [spec](cdda-disc-check-a1-spec.md)) built and delivered 14 December (reader `75805fbde542`, K-UI `24e67e824a4c` unchanged, [record](cdda-disc-check-a1-delivery.md)); **run 15 December: Dave Mirra ×2 play with music, accepted**; round 2b (Roadsters ×2, Cool Boarders Burrrn) specified ([spec](cdda-f1-later-round-2b-spec.md)); round 2b (the DIRECT32 heap restart) built and delivered 14 December (K-UI `fdec3387be2a`, reader `9d30e9155a1e`, [record](cdda-f1-later-round-2b-delivery.md)): Roadsters ×2 and Cool Boarders Burrrn, console run pending; fix S1 (the cached zero-tail check, reader `84b6a23bde6c`, [record](cdda-s1-zero-tail-cache-delivery.md)): **run 14 December, the check about 3 s to 1 s, accepted 15 December**; fix S2 (K-UI `5e555cf70a86`, the prefix SHA from the whole-file pass, [record](cdda-s2-prefix-sha-delivery.md)): **run 14 December, K-UI's phase about 2 to 3 s shorter, accepted 15 December**; fix S5 (Dave Mirra's 18 s COLD 40, [diagnosis](evidence/cdda-cold40-dave-mirra-diagnosis/README.md), [spec](cdda-s5-cached-route-bind-spec.md)): built and delivered 14 December, with Suzuki (reader `713ffc33dbcf`, K-UI `5e555cf70a86` restored as exact copies, [record](cdda-s5-cached-route-bind-delivery.md)): **run 14 December, Dave Mirra's COLD 40 about 18 s to 2 s, accepted 15 December**; round 2b run 14 December: Cool Boarders Burrrn 169 plays; Roadsters ×2 stopped by the reader's disc service on a read into sound memory ([diagnosis](evidence/cdda-f1-later-round-2b/console-2026-12-14/diagnosis.md)); the fix, the reader delivers that read into sound memory ([spec](cdda-sound-memory-read-spec.md)): **built and delivered 15 December** (reader `75d195c74fd5` on round 2b's `9d30e9155a1e`, K-UI `fdec3387be2a` restored as exact copies, [record](cdda-sound-memory-read-delivery.md)), console run pending | up to 23. About half are expected to land in E afterwards and wait for F-1 | 2 to 4 |
| 8 | The run-time pool. **Study written 11 December** ([spec](cdda-f1-pool-table.md)): a reviewed pool table in K-UI; 5 in round 1, K-UI only; 13 after reader work. **First round run 11 December** ([record](cdda-f1-f2-round-1-delivery.md)): PenPen ×2 play; Monaco Grand Prix (US) plays after the serial route re-bind; Racing Simulation Monaco GP (PAL) plays; Hydro Thunder (PAL) stops on every reader (a read into sound memory) | F-1's spec | 18, then up to 14 more with round 3's rules. **4 heard**; 13 wait | 2 to 4. **1 run.** Left: 1 to 3 (the late route bind, after its study; the zero tail with the top stack; restart rows) |
| 9 | The hand-over. **Study written 11 December** ([spec](cdda-f2-handover-spec.md)): no stand-down or follow in the reader; K-UI starts the game program behind a launcher. 1 in round 1 (Unreal Tournament US), K-UI only; it can share round 8's first build. 2 more after file reviews. 9 menu and demo discs are out of reach. **First round run 11 December**, with row 8's: Unreal Tournament (US) plays with music twice, 0 dry | F-2's spec | 3 of the 12. **1 heard** | 1 to 3 (was 2 to 4). **1 run, shared with row 8.** Left: 0 to 2 (Looney Tunes, Rogue Spear; their game programs are not on hand) |
| 10 | Stops in rounds 3 to 9 | — | — | About 3 to 8 (base rate: a third of new discs stop at their first run [record: base-rates §2]). **4 run** (11 and 12 December: the serial route re-bind, the fixed wait, MagForce's stack, the TMU2 reset; all accepted). Left: about 2 to 5 |
| 11 | Optional, small: the track map over 80 tracks (Yamazaki, then Rogue Spear); C's short tail (Expendable J, Millennium Soldier, first launch only) | Room | 3 | 1 each |
| 12 | *Added 12 December.* Hydro Thunder (PAL): the readers accept a disc read into sound memory ([study](cdda-hydro-thunder-dma-destination.md)). Not designed; at the owner's choice | A spec first | 1 | 0 or 1 |
| | **Total before the everyday module and work for single titles** | | | **about 14 to 32** (15 to 33 before F-2's study). **12 December: 7 run; about 10 to 27 left** |

**Update, 12 December 2026: rounds run and left** [record, estimate]:
- **Run since 9 December: 7 console rounds.** Round 3 (9 December); F-1
  and F-2's first rounds, together (11 December); the serial route
  re-bind, the fixed wait and MagForce's stack (11 December); the TMU2
  reset (11 and 12 December); room round 2 (12 December).
- **Done:** rows 1, 2 and 3; the first rounds of rows 8 and 9; 4 of row
  10's stops.
- **Left, by row** [estimate]: 3: 0 or 1. 4: 1 to 3. 5: 2 or 3. 6: 0 to
  2. 7: 2 to 4. 8: 1 to 3. 9: 0 to 2. 10: about 2 to 5. 11: 2 or 3. 12:
  0 or 1.
- **That is about 10 to 27 console rounds left**, then 1 or 2 for the
  everyday module. Work for single titles comes on top. The 9 December
  total less the 7 run would give 7 to 25; the rows give a little more,
  because row 12 is new and rows 5 and 11 are not started.
- The lower bound still holds as a caution: AUDIO64 took eight rounds
  where two or three were planned [record].

**Update, 18 December 2026: rounds run** [record, count]:
- **Run since the 12 December update: 15 console rounds for CD music**
  [record]. Was 7 by 12 December. Stream ports round 1 and early SDK
  round 1 (12 December); the CART fix, the CART stop page and the CART
  lease (12 and 13 December); pd 1.07 rounds 2, 3 and 4 (13 and 14
  December); F-1 later kinds rounds 1, 2, 1b and 3 (14 December); fix
  A1 (15 December); round 2b (14 December); the sound-memory read (15
  December).
- **Also run: 4 speed rounds** that admitted no disc: fixes S1, S2 and
  S5 (14 December) and K-UI's launch-preparation speed-up (15
  December) [record].
- **Done, by row** [record]:
  - Row 3: F1 Racing Championship is heard (by row 8's late route bind).
  - Row 4: 4 heard, 2 copies by evidence, Jet Coaster Dream 2 shelved.
    Jet Coaster Dream (J) is still to be tried.
  - Row 7: all ten pd 1.07 programs play; of pd 1.09, Wetrix+ (US), CART
    and Super Speed Racing are heard. Star Gladiator 2 ×2 and Plasma
    Sword ×2 are still refused at the pd 1.09 driver.
  - Row 8: F-1 later kinds' 13: 11 heard, Roadsters ×2 shelved. Group E
    round 1 (Re-Volt ×3) is delivered; its console run is awaited.
  - Row 10: the CART fix, the CART stop page and fix A1 were stops of
    rows 7 and 8.
- **Soundtrack discs left in the rows** [count]: row 4, 1 (Jet Coaster
  Dream J); row 7, 10 (F's early SDK; 4 of them named above, the rest
  not named by the records read); row 8, E's 14 with another check;
  rows 9, 11 and 12 as on 12 December.
- **Rounds left are not re-estimated here.** The 12 December estimate
  was about 10 to 27; 15 have run against it. How many remain is not
  settled by the records.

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
- **The confirmation list, then "experimental" goes** (the owner, 13
  December 2026: "for games highly suspected of working, you could just
  give me a list at the end of our CDDA work and I can test at my leisure
  to 'confirm' them. Then we can get rid of the text 'CD music
  experimental' or whatever the wording was, in the K-UI menu"). At the
  end of the CDDA work: one list of every disc expected to play by
  evidence and not run, for the owner to try at leisure; no round waits
  on it. After that, a K-UI change that drops the word "experimental"
  from the regular games' CD music texts (today `src/apps/games.c` 1122,
  "optional CD music uses checked experimental adapters", and
  `src/apps/games_retail.c` 1935, "Experimental CD music: unrecognized
  native runtime ..."; the Windows CE thread's texts are not in it). The
  owner authorized that wording change for then. Each round meanwhile
  asks for runs only of what is new.
- **Virtual VMU On with CD music:** shelved by the owner, so not in this
  plan.

## Every soundtrack disc, by lever [count]

**Recount, 13 December 2026, after pd 1.07 round 3** [count, console,
inference, estimate]. Soundtrack disc: 4 or more HD audio tracks in
`docs/evidence/cd-audio-corpus-2026-11-20/games.json` (183). Admission:
K-UI `98e7183e1f40`'s launch check over the 426
(`evidence/cdda-early-sdk-pd107-round-3/outputs/check4-route-new.jsonl`):
**96 of the 183 are READY**, 87 refused.
Updated 14 December after round 4 (K-UI `fb41effd8238`): Godzilla Generations
and Monaco 2 (J) heard, so **98 READY**, 85 refused. Updated 14 December
after F-1 later kinds round 1 (K-UI `e3690f642191`): Star Wars Demolition
×2 heard; Vigilante 8: Second Offense ×2 admitted but stopping (under
diagnosis), so **102 READY**, 81 refused. Updated 14 December after round 2
(K-UI `31305dc93085`): Rippin' Riders, Snow Surfers and Spec Ops II heard,
so **105 READY**, 78 refused. Updated 14 December after round 1b (K-UI
`8eec1e9b3db7`): Vigilante 8: Second Offense ×2 heard (READY already, so
still **105 READY**, 78 refused). Updated 14 December after round 3
(K-UI `24e67e824a4c`): Suzuki Alstare ×2 and F1 Racing Championship heard;
Dave Mirra ×2 admitted but stopping at the disc check (fix A1, spec
written), so **109 READY**, 74 refused. Updated 15 December after fix A1
(reader `75805fbde542`): Dave Mirra Freestyle BMX ×2 heard (READY already,
so still **109 READY**, 74 refused); the table below counts them.

| Standing | Discs |
|---|---:|
| Heard on the console | 69 |
| Expected to play by evidence, not run: copies and same-rule discs | 17 |
| Run, ask for no CD track (Maken X ×3, Kitahe, Seimataisen) | 5 |
| **Settled working** | **91** |
| READY but known not to play yet: track map over 80 (Rogue Spear, Yamazaki), Looney Tunes (a known risk), Hydro Thunder (PAL) | 4 |
| Shelved: Speed Devils ×3, Speed Devils Online, Freestyle Scooter, Jet Coaster Dream 2 | 6 |
| Out: fail with CD music Off too, own modules, disc menus and magazines, What's Shenmue, and the rest of 12 December's "Out" rows | about 24 |
| Refused today, within reach of a step below | about 58 |

Steps and what each is expected to release (cumulative from 77):

| Step | Discs it reaches | Expected [estimate] | Running total |
|---|---:|---:|---:|
| pd 1.07 round 4: Godzilla Generations, Monaco Grand Prix 2 (J); accepted 14 December (K-UI `fb41effd8238`), both play | 2 | 2 | 79 |
| F-1 later kinds: the late route bind (Suzuki ×2, Dave Mirra ×2, F1 Racing Championship), the zero tail with the top stack (Vigilante 8 ×2, Star Wars Demolition ×2), restart rows (Roadsters ×2, Rippin' Riders, Snow Surfers, Spec Ops II) | 14 | 9 to 12 | 88 to 91 |
| F-1's rows plus another rule each (group E's 14) | 14 | 5 to 10 | 93 to 101 |
| Early SDK leftovers refused at the pd 1.09 driver (Star Gladiator 2 ×2, Plasma Sword ×2) | 4 | 0 to 4 | 93 to 105 |
| Small shared rules: B's two (MagForce U, Virtual-On U), C's short tail (2 in practice), D's UEFA Dream Soccer | 5 | 3 to 5 | 96 to 110 |
| F-2 and the track map: Looney Tunes, Rogue Spear, Yamazaki | 3 | 1 to 3 | 97 to 113 |
| **After the shared steps** | | | **about 100 to 113 of 183** |
| Per title (memory plans): group E's 16 with no SDK allocator, C's small pools 4, C's start-up stack 3 (needs a study on the strongest model), D's W and S 3 | 26 | at the owner's choice, about 2 builds a title | up to about 135 |

Not reachable or not planned: Guilty Gear X ×2 (AICADRV, which the
reader does not play), Hydro Thunder (PAL), the shelved six, the out
rows. The step rows are by refusal reason and the 12 December groups;
the split of group E's two rows is not recounted per program.

**18 December 2026** [count, record, console]. The 12 December table
below, with each row moved for the results since. Heard discs that left
B to F are counted in A, as on 12 December:

| Group | Class | Soundtrack discs | 12 December | Lever, if changed |
|---|---|---:|---:|---|
| A | Heard, or asked for none [console] | 74 | 46 | Done. The 28 new: the 18 December update |
| A | Copies of games heard [inference] | 17 | 14 | Coaster Works (PAL), Bakuretsu Muteki Bangaioh (J), Wetrix+ (PAL) added |
| A | Not tried, with a known risk (Looney Tunes) | 1 | 1 | — |
| A | Not tried, needs no row: Jet Coaster Dream (J) | 1 | — | One launch |
| A | Silent ports | 0 | 8 | Done: 4 heard, 2 copies, Jet Coaster Dream 2 shelved, Jet Coaster Dream (J) above |
| A | Track map | 2 | 2 | — |
| A | F1 Racing Championship | 0 | 1 | Heard: round 3, the late route bind |
| A | Hydro Thunder (PAL) | 1 | 1 | — |
| A | Sengoku Turb: a disc menu | 1 | 1 | Out |
| A | Out | 13 | 13 | — |
| A | Shelved since 12 December: Jet Coaster Dream 2, Roadsters ×2 | 3 | — | Shelved ([shelved.md](shelved.md)) |
| B | MagForce Racing (U), Virtual-On (U) | 2 | 2 | MagForce (U) is an A/B R3 candidate, host-checked only, not counted |
| B | Magazine, demo and launcher discs | 7 | 7 | Out |
| C | Short tail | 5 | 5 | Expendable (US) and Millennium Soldier (E) are A/B R3 candidates, not counted |
| C | Start-up stack | 3 | 3 | — |
| C | Small pools | 4 | 4 | Per title |
| D | UEFA Dream Soccer | 1 | 1 | An A/B R3 candidate, not counted |
| D | D6 (Guilty Gear X ×2) | 2 | 2 | — |
| D | W, S | 3 | 3 | Per title |
| D | D5 (DreamOn 1) | 1 | 1 | Out |
| E | Lack only the pool | 0 | 13 | Done: 11 heard (F-1 later kinds rounds 1, 2, 1b, 3 and fix A1), Roadsters ×2 shelved |
| E | The pool and another check | 14 | 14 | Round 1 (Re-Volt ×3) delivered 18 December, console run awaited |
| E | Never start the SDK's allocator (E2) | 16 | 16 | Per title |
| E | No allocator found (E1x) | 1 | 1 | Out |
| F | Early SDK | 10 | 23 | 12 heard (early SDK round 1, the CART lease, pd 1.07 rounds 2 to 4), Wetrix+ (PAL) by evidence. Left: Star Gladiator 2 ×2, Plasma Sword ×2, and 6 not named by the records read |
| F | No family (What's Shenmue) | 1 | 1 | Out |
| | | **183** | **183** | |

In sum, 18 December [count]:

| Standing | Soundtrack discs | 12 December | 9 December |
|---|---:|---:|---:|
| Heard [console] | 69 | 41 | 29 |
| Should play by evidence: copies of games heard, not run [inference] | 17 | 14 | 10 |
| Run, and ask for no CD track [console] | 5 | 5 | 5 |
| Within reach by a shared lever (a rule or a design) | 42 | 76 | 96 |
| Within reach by work for each title | 23 | 23 | 19 |
| Out of reach or shelved (the 24, and 3 shelved since) | 27 | 24 | 24 |
| | 183 | 183 | 183 |

- The 13 December recount above puts C's start-up stack with work for
  each title (26). This table keeps the 12 December split, where it is
  a shared design (F-3) [record].
- Not counted as heard: Re-Volt ×3 (delivered, not run), the A/B R3
  candidates (host-checked only, not on Main) and Viva Rock Vegas (on
  hold) [record].

**12 December 2026** [count, record, console]:

| Group | Class | Soundtrack discs | Lever | Who |
|---|---|---:|---|---|
| A | Heard, or asked for none (Heisei and Ms. Pac-Man not yet clean: round 5) | 46 | Done | — |
| A | Copies of games heard | 14 | Expected to play by evidence; no launch | — |
| A | Not tried, with a known risk | 1 | Looney Tunes: a direct-start row, after a review of its game program ([F-2](cdda-f2-handover-spec.md), 6) | Opus |
| A | Silent ports | 8 | A port rule (round 4) | Opus |
| A | Track map | 2 | A larger map (Rogue Spear also needs a direct-start row: F-2, 6) | Opus |
| A | F1 Racing Championship | 1 | The late route bind (Design B), shared with Suzuki Alstare ×2 and Dave Mirra ×2 | A study first (the handoff names Fable), then Opus |
| A | Hydro Thunder (PAL) | 1 | The readers accept a disc read into sound memory ([study](cdda-hydro-thunder-dma-destination.md)). Not designed | Opus |
| A | Sengoku Turb: a disc menu | 1 | None (F-2, 8) | Out |
| A | Out | 13 | — | — |
| B | MagForce Racing (U): a data-table proof; Virtual-On (U): a second island | 2 | A design question each ([study 1.3](cdda-groups-b-d-after-e1-study.md)) | Opus |
| B | Magazine, demo and launcher discs | 7 | None: F-2 found no way for disc menus. They keep CD music Off | Out |
| C | Short tail | 5 | Trim rule (2 in practice; Incoming ×2 too large; Expendable US also needs the data-word proof) | Opus |
| C | Start-up stack | 3 | The lease above the stack | Fable F-3, then Opus |
| C | Small pools: the 3 of 9 December and Virtual-On (J) | 4 | Per title | Opus |
| D | UEFA Dream Soccer (E1's one) | 1 | A register root rule, then exit rule j | Opus |
| D | D6 (Guilty Gear X ×2) | 2 | A layout rule. AICADRV, which the reader does not play, so they would stay silent<br>*Corrected 25 December 2026:* a layout rule alone would not leave the game merely silent. The game would wipe the reader's memory right after the start ([study](cdda-unknown-sound-driver-study.md)). | Opus, low value |
| D | W (Seventh Cross Evolution, Marionette Handler), S (Stunt GP) | 3 | None shared: study 1.3 found no route to W's start-up, and S's pool takes program data<br>*Corrected 25 December 2026:* both W games openly call their start-up; what was traced is an unused twin ([study](cdda-hidden-start-study.md)). The bytes in S's pool are code that never runs again, not data ([study](cdda-stunt-gp-study.md)). | Per title |
| D | D5 (DreamOn 1) | 1 | None: a disc menu (F-2, 8) | Out |
| E | Lack only the pool, after F-1's round 1 | 13 | F-1's later kinds: the late route bind (Suzuki ×2; Dave Mirra ×2 also the zero tail), the zero tail with the top stack (Vigilante 8 Second Offense ×2, Star Wars Demolition ×2), restart rows (Roadsters ×2, Rippin' Riders, Snow Surfers, Spec Ops II) | Opus; the late route bind's study first |
| E | The pool and another check | 14 | F-1's rows, then rules as in 1.3. Round 1 (Re-Volt PAL, US, J): built and delivered 18 December (K-UI `2dd9a4d6d048`, reader `713ffc33dbcf` unchanged, [record](cdda-group-e-round-1-delivery.md)), console run pending | Opus |
| E | Never start the SDK's allocator (E2) | 16 | Per title | Opus |
| E | No allocator found (E1x) | 1 | — | Out |
| F | Early SDK | 23 | Two families, then layout and exits | Opus; some then need F-1 |
| F | No family (What's Shenmue) | 1 | — | Out |
| | | **183** | | |

In sum [count]:

| Standing | Soundtrack discs | 9 December |
|---|---:|---:|
| Heard [console] | 41 | 29 |
| Should play by evidence: copies of games heard, not run [inference] | 14 | 10 |
| Run, and ask for no CD track [console] | 5 | 5 |
| Within reach by a shared lever (a rule or a design) | 76 | 96 |
| Within reach by work for each title | 23 | 19 |
| Out of reach (the 15, and the 9 disc menus) | 24 | 24 |
| | 183 | 183 |

- The 9 December figures are those of the table below, with Sengoku,
  DreamOn 1 and B's 7 menu discs moved to "out", as F-2's study found.
- **F-1's 18, 12 December:** 4 heard (PenPen ×2, Monaco ×2), Hydro
  Thunder (PAL) stops, 13 wait for F-1's later kinds [console, record].
- **The E rows** keep the 9 December split. F-1's study counts 18
  soundtrack discs that lack the call's proof and one more check, across
  groups [count: [F-1 study](cdda-f1-pool-table.md), 9]; that is another
  cut, not recounted here.
- **Hydro Thunder (PAL)** fails with CD music Off too, which the roadmap
  otherwise counts as out of reach. It is counted within reach because
  its cause is known and lies in K-UI's readers: each refuses a read
  into sound memory [record]. Whether the console's own disc service
  takes that address was not checked.

As written 9 December:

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
  *Corrected 25 December 2026:* it is not too large. K-UI can check it in
  pieces ([study](cdda-large-programs-study.md)).
- **No allocator or family K-UI knows (2):** Idol Janshi (E1x) and What's
  Shenmue (F0).

**Update, 12 December 2026** [console, record]:
- **24 soundtrack discs are out of reach:** the 15 above and the 9 disc
  menus. No disc has moved in or out since 9 December.
- **Not added:**
  - Hydro Thunder (PAL) stops on every reader, also with CD music Off.
    Its cause is K-UI's: each reader refuses its disc read into sound
    memory ([study](cdda-hydro-thunder-dma-destination.md)). It is
    counted within reach, as Phase 3's row 12.
  - F1 Racing Championship stops on the CD music reader. The late route
    bind is its lever (row 8).
  - Sega Extreme Sports (E) stopped once in four runs, and is heard. The
    stop is listed in [shelved.md](shelved.md).
- **MagForce Racing (U)** still has no CD music: K-UI does not admit it
  (a data-table proof, study 1.3). It is within reach, not out.
- **Seventh Cross Evolution, Marionette Handler and Stunt GP** have no
  shared rule (study 1.3). They are counted as work for each title, not
  as out of reach [record]. Whether a memory plan can reach Seventh Cross
  and Marionette Handler, whose start-up K-UI cannot find by any visible
  route, is not established.
  *Corrected 25 December 2026:* K-UI can find the start-up of the first two.
  It is called openly, and each game needs one row in K-UI and one in a reader
  file ([study](cdda-hidden-start-study.md)).

**Update, 18 December 2026** [console, record]:
- **27 soundtrack discs are out of reach or shelved.** Was 24. The 24
  above stand; no disc left them.
- **Shelved since 12 December (3)** ([shelved.md](shelved.md)):
  - Jet Coaster Dream 2 (J), 12 December: its music plays, with no
    picture on the owner's composite cable; "almost done".
  - Roadsters (PAL, US), 15 December: both pass the bootstrap on the
    sound-memory read reader, then hard reboot near the main menu; not
    diagnosed.
  - They are shelved by the owner, not found out of reach. They are
    counted here as the shelved Speed Devils discs were.
- **Freestyle Scooter** stays shelved and in the 8 above.
- **Not added:**
  - Hydro Thunder (PAL): as on 12 December, within reach as Phase 3's
    row 12.
  - Viva Rock Vegas (E): on hold after it reset entering a race [record:
    the `codex/cdda-ab-r3` branch]. Not shelved; it stays in group E.
- **F1 Racing Championship** left the stops: it is heard (round 3).

*Update, 18 December 2026* [console, inference]: 86 soundtrack discs are
expected to play today (69 heard, 17 copies), against 55 on 12 December
and 39 on 9 December. That is above the "45 to 60" below.

[estimate] **Where it could end:**
- Opus's work alone could take the soundtrack discs expected to play
  from 39 today to about 45 to 60.
- Fable's two designs, once built, could add about 10 to 20 more.
  (Written before the studies. F-2's share is now 1 to 3.)
- The work for single titles could add up to about 10.

*Update, 12 December 2026* [console, inference]: 55 soundtrack discs are
expected to play today (41 heard, 14 copies), against 39 on 9 December.
That is within the "45 to 60" above. 5 of the 16 came from F-1's and
F-2's first rounds, not from Opus's share alone.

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
