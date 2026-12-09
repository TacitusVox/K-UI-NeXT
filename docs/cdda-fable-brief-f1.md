<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fable brief F-1: the game's pool, learned while it runs

Status: **a brief, 9 December 2026 (CST). Documentation only.** Written on
Opus at medium effort so that a Fable session starts on the question. It
is step F-1 of the [roadmap](cdda-finish-roadmap.md). **Running it uses the
owner's Fable usage: ask the owner first.** One session, max effort,
ultracode off.

## The question

Can K-UI launch a game whose memory pool it cannot prove before launch,
and the CD music reader learn the pool at the game's own start-up call,
then either take its lease safely or step aside with no page and no music?

The full statement is in the
[sizing study](cdda-ef-sizing-study.md), "For Fable: the design question".
Read it first.

## Why it matters

- **18 soundtrack discs lack only the pool** [count]: Roadsters ×2, Suzuki
  Alstare ×2, Vigilante 8 Second Offense ×2, Dave Mirra ×2, Hydro Thunder
  (PAL), Monaco ×2, PenPen ×2, Rippin' Riders, Snow Surfers, Spec Ops II
  (PAL), Star Wars Demolition ×2.
- **14 more** need the pool and another rule (the B and D rules, being
  studied separately) [count].
- It is the largest single reach left for CD music.

## What is known [code, record]

- At launch the reader puts its heap hook in the game's slot word. When
  the game calls its start-up, the stage sees the game's real pool (R4,
  R5). Today it only compares them with the pool K-UI proved, then takes
  the lease from the fresh heap.
- K-UI makes three refusals before launch from the proved pool: the pool
  overlaps the program; the pool is under four leases (the quarter rule);
  the pool meets a reader's stage. At run time these would need to move
  into the stage, with the lease's place.
- All 21 such programs (18 with soundtracks) have a slot, so the hook can
  sit in it.
- In the sizing study's classes 1 and 2 the start-up is reached through a
  tail jump, so the hook's caller check sees the wrapper's caller.
- E4's one-pool case (two calls, the same pool) and class 2 (one call
  proved) are smaller, separable pieces.

## Ruled out, or known to fail

- **A looser local proof.** The sizing study's trial 2 lets unknown values
  flow; it proves 6 of 45 and none reaches group A [count].
- **Asking the game's allocator later without the hook.** The stage
  already takes the lease through the game's allocator right after the
  start-up. Without the hook the reader would not know when that is
  [code].
- **Reusing the stage's memory for the lease** (B1): it hung Sakatsuku 2
  and was reverted ([delivery](cdda-sakatsuku-b1-delivery.md) and the
  B1 result in the Sakatsuku records).

## The risks a design must meet

- **The lease can starve the game.** A pool the game fills gradually
  hangs later with no page, even when the quarter rule passed
  ([lease-starves-pool.md](lease-starves-pool.md)). Sakatsuku 2 and Speed
  Devils did this [console]. Speed Devils Online stopped too, cause not
  located (shelved 9 December, [result](cdda-class-launch-result.md)). A
  pool learned at run time is checked by nobody before launch: the
  stage's checks must be at least as strict as K-UI's.
- **Stepping aside late.** The start-up has already run on the whole pool
  when the hook learns it. Whether the reader can then take no lease,
  leave its hooks harmless, and let the game run silent, after its stage
  is placed, is the first thing to settle.
- **The worker is full** ([room round 2](cdda-room-round-2-spec.md), being
  specced). State any worker bytes the design needs.

## Start from

- [Sizing study](cdda-ef-sizing-study.md): "E3, E4 and E1's last" and "For
  Fable"; its evidence `why.json`, `tally.txt` §5 to §7, `e4-calls.json`.
- `src/core/vmu_native_heap.c` (`call_discover`, `call_expression`),
  `src/core/vmu_native_heap_budget.c`.
- `src/loader/vmu_native_heap_probe_stage.c`
  (`kui_vmu_observe_stage_install`, reports 4 and 5),
  `src/loader/vmu_native_passive_stage.inc` (the lease, the initializer and
  release patches).
- [Stops study](cdda-d1-stops-study.md), H1 and
  [H2-A](cdda-h2a-result.md) for second starts of the heap.
- [E1 spec](cdda-e1-allocator-spec.md) for how a widening round is
  specced and checked.

## Output wanted

One of:
- **A written spec** for Opus to build at high effort: the K-UI side (what
  it admits without a proved pool, and what it still refuses), the stage
  side (the run-time checks, the lease's place, the step-aside path), the
  commits with one behaviour change each, host and linked checks, the
  console round's controls and new discs, the reach in soundtrack discs,
  and the worker and stage bytes needed.
- **Or a finding** that it cannot be done safely, with the reason, so the
  18 move to "out of reach".

Either way, a "Not established" section.
