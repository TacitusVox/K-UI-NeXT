# Groups E and F: how many families open how many discs (sizing study)

Status: **host study, 9 December 2026. Nothing built, no source changed, no
console run, no independent review.** Asked by the owner: "Looks like the
options open to Opus are pretty slim. Do the E and F sizing study. If you
don't come to a good conclusion, document enough evidence for Fable to pick
up, which can hopefully figure it out." Done on Opus at max effort,
ultracode off. This is Stage 3's study in the
[coverage plan](cdda-coverage-plan.md).

Update, 9 December 2026: rule E1 has a written spec,
[cdda-e1-allocator-spec.md](cdda-e1-allocator-spec.md). Its reading of the
programs corrects two points here. Aqua GT and 102 Dalmatians ×3 start
their whole system again (shape 3), not the controller restart (shape 2).
Looney Tunes Space Race and Rogue Spear boot a loader, and Rogue Spear's 94
tracks are over the reader's track map, so neither is a good first
console disc.

Baseline: K-UI `945f4e0a836c`'s launch check (round D-1), with the CD music
reader's stage end of round A2. Groups as the [stops study](cdda-d1-stops-study.md)
sorts them: **E 147 and F 63, 210 discs, 86 with four or more tracks**
(the plan's first count was 211). Each corpus program is one disc. Every
number is from reading the owner's 426 startup programs on the computer.
Evidence, tools and the rerun script:
[`evidence/cdda-ef-sizing-2026-12-09`](evidence/cdda-ef-sizing-2026-12-09/README.md);
`tally.txt` sections are cited as §1 to §10.

## The answer in short

1. **One family is worth a round.** 59 discs of E carry one allocator build
   that K-UI does not know: syMalloc 2.01 of 27 April 2000. One rule for it,
   tried in a copy of K-UI's launch check, moves **28 discs to group A** (6
   with four or more tracks), 15 to B, 2 to C and 5 to D; 9 stay in E
   [host]. The rule is not small: the reader needs a second code contract
   and a changed release hook as well as K-UI's rule. Not built.
2. **The rest of E has no shared family. Its wall is the start-up call.**
   K-UI must prove, before launch, the pool the game passes to its
   allocator's start-up. For 60 discs it cannot settle one pool (45 not
   proved, 15 with two calls). A looser local proof gets only 6 of the 45 through, and none of
   those to group A [host]. **21 discs (18 with four or more tracks) pass
   every other check and lack only the pool.** Opening them needs a
   different way to learn the pool, such as at run time. That is a design
   question. It is left for Fable, below.
3. **25 discs of E never call the start-up K-UI knows.** No word or branch
   reaches it. Their memory comes from elsewhere, per title. No shared
   lever.
4. **F needs two families that do not exist yet.** 41 discs use the early
   SDK. They need an early card-interrupt table rule **and** a controller
   driver family for pd 1.07 and 1.09. With only the first, they would
   move to D or E, not A. Soul Reaver (5 discs, one track each) would move
   to C with a table rule. The Shenmue and NexGenOS discs (17) have no
   family at all.

So: **one rule (the second allocator build) is a round of its own; the
rest is design work.**

## The 210 by the check that refuses them

"Other checks" are the allocator's release, the controller driver with its
layout rules, and the exit check: every gate but the start-up call (§5,
`after_call.c`).

| Subset | What refuses it | Discs | 4+ tracks | Pass the other checks (4+) |
|---|---|---:|---:|---:|
| E1 | The allocator is a second build K-UI does not know | 59 | 17 | 32 (8) |
| E1x | No allocator of either build is found | 3 | 1 | 0 |
| E2 | No word or branch names the allocator's start-up | 25 | 16 | 13 (9) |
| E3 | The start-up call is found but not proved | 45 | 24 | 15 (13) |
| E4 | Two start-up calls are proved | 15 | 4 | 4 (3) |
| F0 | No card-interrupt family at all | 17 | 1 | 0 |
| F1 | Early family: its stubs or common handler differ | 1 | 1 | 0 |
| F2 | Early family: its table initializer differs (the default matches) | 40 | 22 | 0 |
| F3 | Full family: its table initializer or default differs | 5 | 0 | 5 (0) |
| **Total** | | **210** | **86** | |

[count] §1, §5. The refusing source line of each program is in `why.json`
(K-UI's decisions there equal round D-1's in 426 of 426).

## E1: the second allocator build (59 discs)

**What it is** [program, §3]. syMalloc 2.01, built 27 April 2000 at 11:3x.
All 59 carry the same code: one initializer, one allocate and one release
(the literal operands aside). Its start-up keeps the reviewed build's cells
around the sentinel but is two bytes longer: it calls release through the
dispatch table instead of a tail branch. So allocate begins at +0xE4
(reviewed: +0xE2); release stays at +0x1B0. Release's head keeps the old
interrupt mask in R5 (`MOV R0,R5`, 0x6503) where the reviewed build uses R7.
Apart from the shift, allocate differs from the reviewed contract in 59 of
its 88 checked words, and release in 67 of 77.

**The trial** [host, §2]. A copy of K-UI's check with a candidate for this
build, tried after the reviewed one (`make_v2_trial.py`). 59 rows change,
none outside E1:

| After the trial | Discs | 4+ tracks | Which |
|---|---:|---:|---|
| A | 28 | 6 | the 4+: Aqua GT, Speed Devils Online, Rogue Spear, Freestyle Scooter, Looney Tunes Space Race, Ms. Pac-Man Maze Madness. Also 102 Dalmatians ×3, Alone in the Dark 4 ×3, Army Men ×3, Chicken Run ×3, The Grinch ×2, Jedi Power Battles ×2, MTV Skateboarding ×2, Soldier of Fortune, Test Drive Le Mans, Le Mans 24 Hours, Frogger 2 |
| B (the exit check) | 15 | 6 | Sega Extreme Sports ×2, Xtreme Sports, Kao the Kangaroo ×2, EOS, Rush 2049 ×3, Conflict Zone ×2, Dragonriders ×2, MoHo, the office sample disc |
| C (pool 10 KiB, under four leases) | 2 | 0 | Jeremy McGrath Supercross 2000 ×2 |
| D (no layout rule) | 5 | 1 | UEFA Dream Soccer, Who Wants to Be a Millionaire ×2, Evil Twin ×2 |
| E | 9 | 4 | Star Wars Demolition ×2 (call not proved; all else passes), Vanishing Point ×2 and Ready 2 Rumble 2 ×3 (call and layout), NBA Hoopz ×2 (no slot) |

With the rule, the groups would read A 142, B 40, C 47, D 37, E 97, F 63
[host].

**What a production rule needs** [code, read; nothing written]. K-UI and
the reader both:
- K-UI: the candidate in `src/core/vmu_native_heap.c`, a new layout value
  in `include/kui/vmu_native_heap.h` in place of the trial's relaxed
  metadata check, and its users: `vmu_native_resolution_cache.c`
  (`heap_schema`, `release_window`), `vmu_native_program.c`
  (`reclaimed_heap`), `vmu_native_heap_budget.c`,
  `vmu_native_stage_placement.c`.
- The reader: a second contract table in
  `src/core/vmu_native_heap_bottom_code.inc` and its check in
  `src/loader/vmu_native_heap_probe_stage.c` (`bottom_code_valid`); the
  release replay check in `vmu_native_passive_stage.inc`
  (`readonly_release_replay_valid`); the release hook stub in
  `vmu_native_passive_hooks.S`, which takes the mask from R7 today and must
  take it from R5 for this build; `vmu_native_passive.c`,
  `native_heap_restart_worker.inc` and `toy_pool_watch_stage.inc` where
  they read the allocator's shape.

**Known in advance** [count, from the stops study's detectors]: 4 of the
28 start their whole system again, heap included, with no guard (shape 3):
Aqua GT and 102 Dalmatians ×3. This study first said shape 2, the
controller restart with the heap skipped that Speed Devils has. With the
2.01 initializer known, the same detectors give shape 3
([spec](cdda-e1-allocator-spec.md#82-the-28-game-by-game)). Speed Devils
Online is a different program from Speed Devils; whether it shares Speed
Devils' race-load trouble, or the mode change that wipes the reader's SCI
entries (why Speed Devils is shelved), is not checked.

**What a console round would answer.** Whether the reader's hooks hold on
the second build's code in play: the lease from the pool, the release hook
with R5, the stage. One or two of the 4+ discs without the restart would
do (for example Ms. Pac-Man Maze Madness or Freestyle Scooter), with CD
music On. Looney Tunes Space Race and Rogue Spear are not good choices:
both boot a loader, and K-UI refuses Rogue Spear's 94 tracks. The spec's
round: [section 7](cdda-e1-allocator-spec.md#7-console-round).

## E3, E4 and E1's last: the start-up call (60 discs, and 9)

**How K-UI proves the call today** [code]. `call_discover` (line 388) and
`call_expression` (line 221) in `src/core/vmu_native_heap.c` need one
immutable word naming the initializer (the slot), loaded into R0 to R3 and
called by a JSR within 16 bytes. A window of up to 48 bytes before the JSR
must give R4 (the pool's begin) and R5 (its size) as constants, with one
consumer. The proof stops at the first instruction it does not model.
K-UI then uses the pool for the lease's place and three refusals: the pool
overlaps the program, the pool is under four leases (the quarter rule), or
it meets a reader's stage.

**What the reader already sees at the call** [code]. At launch the reader
puts its low heap hook in the slot word. When the game calls through it,
the real start-up runs with the game's own R4 and R5. The stage then has
those values and refuses them unless they equal the pool proved before
launch (`kui_vmu_observe_stage_install` in
`src/loader/vmu_native_heap_probe_stage.c`, report 4); the caller's return
and the stack are checked too (report 5). Only then does it take the lease
from the fresh heap, and later patch the initializer and release entries
(`src/loader/vmu_native_passive_stage.inc`, lines 570 to 606).

**E3, 45 discs, by what the proof meets** [program, §7]:

| Class | Discs | 4+ | Pass the other checks (4+) | Programs |
|---|---:|---:|---:|---|
| 1. No JSR through R0 to R3 after the load | 7 | 4 | 0 | 4 Wheel Thunder ×2, Marionette Handler 2, Pro Mahjong Kiwame D (a tail jump, JMP: a wrapper); GTA2 ×2 (the call goes through R8); Viva Rock Vegas (no call near) |
| 2. Two slot loads: one call proved, the other not | 3 | 3 | 2 (2) | Roadsters ×2 (the other is a tail jump); Lake Masters Pro (the other has no call near) |
| 3. An argument loaded from RAM | 5 | 0 | 0 | Star Wars Episode I Racer ×2, Surf Rocket Racers ×2, Power Jet Racing 2001 |
| 4. An argument set before the window | 23 | 13 | 11 (9) | Suzuki Alstare ×2 and Dave Mirra ×2 (a store through R4, 0x1421); Cleopatra Fortune, Last Blade 2, PenPen ×2, PSO demo (NEG R5, 0x655B); Hydro Thunder (OR), Monaco ×2 (SUB), NFL Blitz 2001 (ADD), Piacarrot 2.5 and Fushigi no Dungeon (AND), each with a register set earlier; NHL 2K ×2 and NHL 2K2 ×2 (MOV from a register set earlier); Re-Volt ×4 (the stack pointer moves in the window) |
| 5. The lenient model proves it | 6 | 4 | 2 (2) | Vigilante 8 ×3, Dreamcast Browser 2.0, 2.0 with SegaNet and 2.62 |
| 6. Arguments known; the final check refuses them | 1 | 0 | 0 | Card of Destiny |

**A looser local proof is not the lever** [host, §4]. Trial 2 lets unknown
values flow instead of refusing (stores, FPU and FPSCR loads skipped; control
flow, R15 and the final checks kept). That bounds any local model from above.
It proves 6 of 45, and none reaches A: Vigilante 8 Second Battle goes to B,
Second Offense ×2 to C, the three Browsers to D.

**E4, 15 discs: two calls proved** [host, §6]:
- **One pool, two calls (8):** Rippin Riders, Snow Surfers, Spec Ops II
  Omega Squad (PAL), Cool Boarders Burrrn ×2, J.League Pro Soccer Club
  Maker, JRA PAT, Mat Hoffman's Pro BMX. Both calls give the same pool. [idea]
  K-UI could take the pool when both calls agree. The second call then
  starts the heap again in play, the case H1 and H2-A handle for other
  games (the US Spec Ops disc is in group A and plays on H1's reader).
  Which of the eight's second calls is such a restart, and when it runs,
  is not checked.
- **Two pools (7):** WWF Attitude ×2, ECW ×5. A first start on 192 KiB,
  then a second on 2.5 MiB from 32 bytes further on: the same memory
  started twice, larger the second time. All have one track.
- 4 pass every other check (3 with 4+): Rippin Riders, Snow Surfers, Spec
  Ops II PAL, Cool Boarders Burrrn (the one-track copy).

**The 21 that lack only the pool** [host, §5]: E3 15, E4 4 and Star Wars
Demolition ×2 from E1. 18 have four or more tracks: Roadsters ×2, Suzuki
Alstare ×2, Vigilante 8 Second Offense ×2, Dave Mirra ×2, Hydro Thunder,
Monaco ×2, PenPen ×2, Rippin Riders, Snow Surfers, Spec Ops II PAL and
Star Wars Demolition ×2 (one track: Fushigi no Dungeon, NFL Blitz 2001,
Cool Boarders Burrrn). All 21 have a slot, so the reader's hook can sit in
it.

### For Fable: the design question

Can K-UI launch a game whose pool it cannot prove, and learn the pool at
run time instead?

- **What the hook would see.** Every one of the 21 has a slot, so the low
  heap hook can sit in it. The stage already holds the game's real pool at
  that call and only compares it with the proved one (above) [code].
- **What moves to run time.** The three refusals above (overlap, the
  quarter rule, the stage) and the lease's place are taken before launch
  today. Run time would need them in place of that comparison, and a clean
  way to step aside when they fail: the start-up has already run on the
  whole pool, so take no lease and leave the reader idle with no page.
  Whether the reader can step aside that late, after its stage is placed
  and the game's start-up has run, is the first thing to settle.
- **The lease's risk.** A pool learned at run time is not checked before
  launch. [The lease can starve a game](lease-starves-pool.md) that fills
  its pool slowly; the hook's checks must be at least as strict.
- **Wrappers.** In classes 1 and 2 the start-up is reached through a tail
  jump. The hook's caller check (its PR) would see the wrapper's caller.
- **The plan's other idea** ([coverage plan](cdda-coverage-plan.md),
  Stage 3): ask the game's allocator for the reader's memory after
  start-up. It differs from today less than it seemed. The stage already
  takes the lease through the game's own allocator, right after the
  start-up returns [code]. What the idea would drop is the hook in the
  slot; without it, the reader would not know when the start-up has run.
- **Smaller pieces, separable:** E4's one-pool case (8 discs, 4 pass the
  rest), and class 2 (Roadsters ×2 pass the rest), where one call is
  already proved.

Start from: `why.json` (each slot load, the refusing line and opcode),
`tally.txt` §5 to §7, `e4-calls.json`, `src/core/vmu_native_heap.c`
(`call_discover`, `call_expression`), `vmu_native_passive_stage.inc`
(the hook's install), `vmu_native_heap_budget.c`, the
[stops study](cdda-d1-stops-study.md) and H1 and H2-A for second starts.

## E2: the start-up is never called (25 discs)

[program, §8] In all 25, no word names the initializer in any of its three
address forms, and no BRA, BSR, BRAF or BSRF reaches it. So the SDK's
allocator is never started by any path the code shows. Yet most of them
name its allocate and release, or the short public entries that call them:
- **The reviewed build (9):** AlienFront Online, Pachitte Chonmage, Sega
  Worldwide Soccer 2000 EE, Test Drive V-Rally, V-Rally 2 EE, Dogu Senki,
  Fire Pro Wrestling D, Fisheyes Wild, Reel Fishing Wild. Allocate and
  release are named once each, side by side: the default table. The public
  entries, which call through the dispatch cell, are named up to 162 times
  (Dogu Senki). Four of them (Dogu Senki, Fire Pro D, Fisheyes Wild, Reel
  Fishing Wild) also name the helper that switches the dispatch table,
  which none of three group A and B programs of the same build name.
  [inference] Those four probably put their own allocator behind the SDK's
  entries.
- **The older build without a table (16):** Sega Worldwide Soccer 2000 ×2,
  South Park Rally ×2, TrickStyle ×2, Deep Fighter ×4, Mortal Kombat Gold
  ×3 name allocate and release 0 to 4 times; Ecco ×3 name neither.

Either way there is no SDK start-up to take a pool from, before launch or
at run time. A reader would need another memory source, per title
[inference]. K-UI has two such plans already, keyed by the program's hash
and set from console RAM maps: Crazy Taxi 2's fixed plan and The House of
the Dead 2's arena plan (`fixed_plans` and `arena_plans` in
`src/core/vmu_native_heap.c`) [code]. Each E2 disc would need its own,
with a console RAM map. 13 pass every other check (9 with 4+).

## E1x: no allocator found (3 discs)

The Typing of the Dead ×2 and Idol Janshi wo Tsukuttyaou. Neither build is
found. None passes the other checks. Not read further.

## F: the early SDK, Soul Reaver and the rest (63 discs)

[count, §9]
- **The early SDK, 41 discs (F1 1, F2 40; 23 with 4+):** syInt 1.02 to
  1.05, controller library pd 1.07 (10), 1.09 (29) or 1.09a (2). The early
  default table is the reviewed one, found once in each. The check refuses
  F2 at the table initializer (`native_sdk_sci_family.inc` line 213) and F1
  at its stubs or common handler. **No program has a controller driver
  family:** driver 0 in all 41. Groups A to E carry pd 1.46 or later only.
  So a card-interrupt rule alone would move them to D (22, whose allocator
  and call are proved) or E (19), not A. They also need a driver family for
  pd 1.07 and 1.09, then layout and exits. Titles: Airforce Delta ×2,
  Deadly Skies, Star Gladiator 2 ×2, Plasma Sword ×2, PenPen ×4, Hydro
  Thunder (US), Monaco (J), Puyo Puyo 4 ×2, Godzilla Generations, Sydney
  2000 ×8 and others (§10).
- **Soul Reaver, 5 discs (F3, one track each):** the full family, whose
  table initializer or default differs (`.c` line 76). Everything else
  passes. With a table rule they would join C: their pool overlaps the
  program.
- **No family, 17 discs (F0):** the Shenmue programs (13, with Ys Game
  Works and What's Shenmue), NexGenOS's Floigan Bros. ×2 and Ooga Booga,
  and Dream Passport. No shared lever.

## Recommendation

1. **The second allocator build, as one round.** First its written spec
   (the parts listed under E1, with host checks over the 426), then the
   build, then a console round on one or two of the 28.
2. **The run-time pool question, as a study.** It is the only lever for
   most of E. It is a design decision where a wrong answer costs console
   rounds.
3. **Later, smaller:** E4's one-pool case, once the second-start story
   (H1, H2-A) is settled for it. Soul Reaver's table rule only with other
   C work. The early SDK's two families are a project of their own.
4. **Not worth a lever:** E2, E1x and F0.

Model and effort, per AGENTS.md:
- E1's spec: Opus at max effort can write it from this study; the build
  from the spec is high effort. Ultracode off.
- The run-time pool study: the strongest model at max effort, ultracode
  off (one question). **It would run on Fable and use the owner's Fable
  usage, so it waits for the owner's go-ahead.**

## Not established

- Anything on a console. All counts are host reads.
- The second build's reader side: nothing written, nothing run. Trial 1
  tried K-UI's launch check only.
- Whether the reader can step aside after launch (the run-time question).
- E2: whether the four discs that name the table switch really install
  their own allocator. Their call sites were not read.
- E3: the arguments' sources beyond the "rough source pass", a reading aid
  that walks at most 96 bytes back.
- F2's table initializers: their shapes were not compared with each other.
- The pd 1.07 and 1.09 controller drivers: not read.
- No independent review of this study was run.

## Running it again

    sh docs/evidence/cdda-ef-sizing-2026-12-09/rerun.sh <games dir> <empty scratch folder>

About 100 seconds; it prints the seven output hashes recorded in the
evidence README.
