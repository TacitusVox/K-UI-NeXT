<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Handoff: the Fable session after the 10 December reset

Status: **a handoff, written 9 December 2026 late evening (CST) on Opus at
medium effort, as the owner's usage ran out. Documentation only.**

The owner will continue on Fable after the reset. Their goal for that reset
is to **finish native CD music**, meaning the CD music reader for regular
games. Windows CE CD music is the other thread and is not this page's work.

## Read first, in this order

1. This page.
2. `AGENTS.md`. It loads by itself. The rules that come up most:
   - Do only the step asked. Ask before any extra build, run or review,
     and say what it answers and what it costs.
   - Recommend model, effort and ultracode at every step.
   - One behaviour change per source commit. Docs and evidence commits
     stay separate from code.
   - Deliver manual-copy ZIPs. Run `check_gui_lines.py` before building
     a K-UI, and record a delivered K-UI as `installed` in
     `docs/gui-lines.json`.
   - Never ask for a photo of the Diagnostics first line: the owner checks
     it before every run.
3. [cdda-finish-roadmap.md](cdda-finish-roadmap.md): the plan, the
   Fable-or-Opus rule, and the evidence levels. **Its counts predate
   round 3.** *12 December: updated for every console result to that
   date ([In short](cdda-finish-roadmap.md#in-short), step 1 below).*
4. [cdda-bd-round.md](cdda-bd-round.md): the last round, its console
   result and the two stops, diagnosed.
5. [shelved.md](shelved.md): start none of it unasked.

## Using Fable well

- The owner chose Fable for the session itself. Per `AGENTS.md` (8
  December), a Fable **subagent or workflow** still needs the owner's
  go-ahead for that step.
- To make the Fable usage last, keep Fable for **design decisions,
  studies and console-fault diagnoses**. These are where a wrong answer
  costs console rounds.
- Hand **builds from a written spec** to Opus subagents at high effort,
  and **packaging and records** to Opus at medium. Name the step and the
  model to the owner as usual.

## Where it stands (end of 9 December, CST)

**On the owner's card:**
- K-UI `1ea24df141e9` (`installed`; the owner's Diagnostics log of 9
  December names it).
- CD music reader `2169b7ca8619` at `KUI/apps/games/retail-native-cdda.kui`.
- The round's ZIP also holds the files they replaced, in `CONTROL/`: K-UI
  `2ef39f4e2f3c` and reader `116aa23527c4`.

**Round 3 (groups B and D), 9 December** [console]:
- **6 of the 8 new discs played music:**
  - Sega Extreme Sports, EOS and Sega GT (all E): rule g;
  - Kao the Kangaroo (E, retail): rule h;
  - F1 World Grand Prix V1.011 (J): the census-data-word rule;
  - Soul Fighter (E): D3.
- **Controls:** KOF Dream Match 1999 and Ms. Pac-Man ran as before. F1
  World Grand Prix V2.002 was not played; the owner has only V1.011.
- **Two stops, both diagnosed on the host.** Neither is the rule's fault,
  and no console run is needed to settle either:
  - **MagForce Racing (E):** the game moves its stack into its own data
    before its first heap call. The CD music reader's low heap hook
    refuses that stack, and its failure page shows only the build line.
    It is the same kind of failure as Unreal Tournament's round 1.
  - **F1 Racing Championship (E):** the game calls its heap set-up before
    the SDK hardware set-up. The reader binds its music route at the heap
    call, before the vector table exists, and stops on PHASE 0xA,
    DETAIL 7.
  - Full write-ups, with every claim labelled:
    `docs/evidence/cdda-bd-round/diagnoses/`.
- **Ms. Pac-Man's music stayed silent until the owner changed the
  volume.** It is the second time (E1's run: a silence mid-play). The
  counters show no break. This is roadmap round 5's measurement.

**Soundtrack discs heard:** 35 [console]. That is the roadmap's 29 plus
the 6 above. The roadmap's tables are not yet updated. *12 December:
they are; 41 heard and 14 copies expected by evidence
([roadmap](cdda-finish-roadmap.md#every-soundtrack-disc-by-lever-count)).*

## Open work, in the order I recommend

| # | Step | Reach (soundtrack discs) | Model, effort | Waiting on | Start from |
|---|---|---|---|---|---|
| 0 | **If the session is new or the scratchpad is empty:** the owner uploads the ten CD-audio archives of 20 November again. Every host check over the 426 programs needs them | — | — | The owner | Check them against `docs/evidence/cd-audio-corpus-2026-11-20` |
| 1 | Update the roadmap's counts for round 3: 35 heard; the copies now expected (Sega Extreme Sports J, Xtreme Sports U, Kao U, Soul Fighter U); MagForce's and F1 Racing Championship's rows. **Done 12 December** ([roadmap](cdda-finish-roadmap.md), its "Update, 12 December 2026" notes): counted with every result to 12 December. 41 heard, 14 copies expected by evidence, 5 ask for no track, 76 within reach by a shared lever, 23 by work for each title, 24 out of reach; about 10 to 27 console rounds left | — | Opus, medium | — | `cdda-bd-round.md` |
| 2a | **MagForce's stack:** the reader accepts a stack in the game's own RAM, with bounds from K-UI's record. A spec, then a build, then one console run. Reader only | 1 (2 with the US disc, if it is ever admitted) | Spec: Opus, max (it follows UT's `TOY_TOP_STACK` fix). Build: Opus, high | The owner's go-ahead (asked 9 December, not answered) | `diagnoses/magforce.md`; [cdda-unreal-stack.md](cdda-unreal-stack.md). The hook has 4 bytes free. **Built and run 11 December** (`4cb9553b3834`, [record](cdda-magforce-stack-round-1-delivery.md)): MagForce starts and plays music; it goes to its demo at the menu (also on the US disc with CD music Off). The Sega Extreme Sports control stopped once on the 0x100 page and passed twice on repeat (shelved). **Accepted by the owner 11 December.** MagForce's demo at the menu: K-UI's leftover TMU2 reload makes the game's clock jump ([study](cdda-magforce-title-demo-study.md)); a stage fix was built and delivered 11 December (`5e4a7842d3c6`, [record](cdda-tmu2-reset-round-1-delivery.md)); on the console 11-12 December MagForce, KOF and EOS ran without a fault. **Accepted 12 December; MagForce (E) playable** |
| 2b | **F1 Racing Championship's start order**, either:<br>- Design A: K-UI proves the order and otherwise refuses the CD music reader ("Set CD music Off"); or<br>- the stop-gap: withdraw D4 | 0 (it stops the stop page) | Design A: Opus, high. Stop-gap: Opus, medium | The owner's choice (asked 9 December) | `diagnoses/f1-racing-championship.md` |
| 3 | **F-1: the study is written (11 December).** Its finding: K-UI gets a reviewed table of start-up pools, and nothing is learned while the game runs. Round 1 is a K-UI-only build of six rows; the reader stays `2169b7ca8619` | 5 in round 1; 13 more after reader work (a late route bind, the zero tail and top stack, restart rows) | Round 1's build: Opus, high | The owner's go-ahead for the build | [cdda-f1-pool-table.md](cdda-f1-pool-table.md), section 7<br>**Built and delivered with F-2 in K-UI `70cec325e38a`, 11 December:** [cdda-f1-f2-round-1-delivery.md](cdda-f1-f2-round-1-delivery.md)<br>**Console, 11 December:** both PenPen rows play with music; Monaco Grand Prix (US) starts with no music (streams not begun); Hydro Thunder (PAL) stops at the reader's disc dispatch (0x100); with CD music Off the Standard and standalone readers both refuse its DMA read into `00830040`, so no reader takes it today. NFL Blitz 2001 stops at the disc dispatch too (cause not shown). Monaco GP RS2 (PAL) not run<br>**Monaco's silence, 11 December:** the serial route re-bind is specified and built in CD music reader `e6a7c70c3103` ([delivery](cdda-sci-route-rebind-round-1-delivery.md)). **Console, 11 December:** Monaco GP (US) plays music, the route bound again 3 times, no refusal; accepted |
| 4 | **F-2: the study is written (11 December).** Its finding: the reader cannot follow a hand-over or stand down while a game runs. For a disc with a launcher, K-UI starts the game's own program in place of the launcher (a direct start). Round 1 is a K-UI-only build of one row, Unreal Tournament (US); the reader stays `2169b7ca8619` | 1 in round 1; 2 more after file reviews (Looney Tunes, Rogue Spear); the 9 menu and demo discs keep CD music Off | Round 1's build: Opus, high | The owner's go-ahead for the build | [cdda-f2-handover-spec.md](cdda-f2-handover-spec.md), section 5<br>**Built and delivered with F-1 in K-UI `70cec325e38a`, 11 December:** [cdda-f1-f2-round-1-delivery.md](cdda-f1-f2-round-1-delivery.md)<br>**Console, 11 December:** Unreal Tournament (US) plays with music twice, 0 rings dry. The direct start works |
| 5 | Room round 2: the build. Its spec is written. **Built, run and accepted 12 December** (`99d6c6eb6b93`, [record](cdda-room-round-2-delivery.md)): 4,612 bytes free in the worker. Needed before any new worker row or port rule (rounds 4 and 5); round 3 did not need it | — | Opus, high | — | [cdda-room-round-2-spec.md](cdda-room-round-2-spec.md) |
| 6 | Roadmap rounds 4 (stream ports), 5 (Ms. Pac-Man's silence, Heisei's dry ring), 7 (the early SDK) and 11 (small items) | 8, 2 to clean, up to 23, 3 | An Opus study first, then Opus high | — | Roadmap, Phase 3 |
| 7 | The everyday module: the test report out, a stop page of its own, the reason in Diagnostics. Last | — | Spec: Opus, max. Build: Opus, high | — | Roadmap, Phase 4 |
| — | Small: the TV 60 Hz test's literal filter, which wrongly fails on `2169b7ca8619` | — | Opus, medium | The owner's go-ahead (asked 9 December) | `docs/evidence/cdda-bd-round/tv60-check.txt` |
| — | F1 Racing Championship's music (Design B: bind the route late, and again after each table refill; the second half is built as the serial route re-bind, [delivery](cdda-sci-route-rebind-round-1-delivery.md), console pending). Speed Devils' F1 was the same idea. F-1's study found the same start order in Suzuki Alstare ×2 and Dave Mirra ×2 | 5 (was 1): F1 Racing Championship, Suzuki Alstare ×2, Dave Mirra ×2 (the last two also need the zero tail) | A study first: Fable, max | The owner's go-ahead | `diagnoses/f1-racing-championship.md`; [cdda-f1-pool-table.md](cdda-f1-pool-table.md), sections 6 and 8 |

**Combining.** 2a (a reader change), 2b (a K-UI change) and 5 (a reader
change) can share one console round. Each stays its own commit. Ask the
owner first.

F-1's round 1 and F-2's round 1 are both K-UI only and touch different
discs. They can share one K-UI build and one console round, each as its
own commit. Ask the owner first.

**Can native CD music finish in one reset?** [estimate]
- The roadmap estimates 15 to 33 console rounds in all. Rounds 1 and 3
  are done.
- The Fable part is small: F-1, F-2, perhaps F-3, and 0 to 2 diagnoses.
  It fits in a reset.
- The long pole is console rounds, each of which needs the owner at the
  console.
- A realistic target for this reset:
  - the F-1 and F-2 specs written (done 11 December);
  - 2a, 2b and 5 built and run;
  - F-1's first build round run.

## How the work is done here

- **The CD music reader's recipe:** `docs/evidence/cdda-bd-round/README.md`,
  "Recipe of the reader". The switches are in
  `docs/evidence/cdda-edc-study-2026-12-05/switches.txt`.
- **K-UI:** [gui-lines.md](gui-lines.md), "Building the owner's K-UI".
  Run `python3 tools/check_gui_lines.py` from the clean checkout first.
- **Packages:**
  - K-UI plus reader, with a blank `STREAM.TXT` and `CONTROL/`:
    `docs/evidence/cdda-bd-round/package.py`;
  - reader only: `docs/evidence/freestyle-low-keep-2026-12-09/package.py`.
- **Reports:** `python3 -I tools/toy_cdda_report.py STREAM.TXT`.
- **Checks for a changed reader:**
  - `make test-game-vga` and `check_native_test_vga.py`;
  - `stack_depth.py`;
  - every untouched reader byte-identical;
  - production admission against the packaged bytes.
  - `tests/test_stage_tv60.py` fails falsely on `2169b7ca8619`
    (`tv60-check.txt`).
- **The SH toolchain** was at `.deps/sh-elf/bin` in this container. A new
  container may need it set up again; how was not checked here.
- **Private files:**
  - Read game files with `python3 -I`.
  - Program bytes, disassembly and photos stay out of the repository.
  - Scratch copies of game executables exist in this session's
    scratchpad only.

## The owner, briefly

- They won't test every game. Expected outcomes come from evidence, and a
  launch is asked for only where it settles a class or a known risk.
- Plain, short sentences.
- Any approval question goes alone in the last paragraph, naming the
  action and its target.
- Times in America/Chicago (CST).

## Not established

- **MagForce's stack routine** also appears in The Nomad Soul (833) and
  five Ready 2 Rumble programs. Those were not followed.
- **Unrun on a console:** rule i's install path (family 20); D4's binding
  and the game's second controller initializer; F1 Racing Championship on
  the standalone reader with CD music Off.
- **Ms. Pac-Man's silence:** its cause in the level path is not measured.
