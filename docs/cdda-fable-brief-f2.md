<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fable brief F-2: the reader through a program hand-over

Status: **a brief, 9 December 2026 (CST). Documentation only.** Written on
Opus at medium effort so that a Fable session starts on the question. It
is step F-2 of the [roadmap](cdda-finish-roadmap.md). **Running it uses the
owner's Fable usage: ask the owner first.** One session, max effort,
ultracode off.

## The question

When a game hands over to another program, can the CD music reader keep
going, or at least stand down cleanly so the game runs on without music?

Two cases:
1. **A launcher that loads the game over itself.** The boot file is a
   small launcher; it stages the real game high in RAM and a transfer
   program copies it into place over the launcher's memory, where the
   reader's lease and helper sit.
2. **A disc menu that starts programs.** The menu loads a loader or a
   game to a fixed address and jumps to it; that program reads disc files
   over the lease.

## Why it matters

12 soundtrack discs [count]: Unreal Tournament (US), Looney Tunes, Rogue
Spear (also over the track map), Sengoku Turb F.I.D, DreamOn 1, and
group B's 7 magazine, demo and launcher discs. Today every one of them
stops or restarts with CD music On. A clean stand-down alone would turn
those stops into silent play [inference].

Not in scope: Dorimaga GD 1, DreamOn 4 and Dreamcast Generator (US) also
fail with CD music Off, so they are not CD music faults [console].

## What is known [code, record, console]

- **Case 1, Unreal Tournament** ([diagnosis](cdda-unreal-diagnosis.md)):
  `1ST_READ.BIN` (170,208 bytes) runs at `8C010000`, reads `GINXFER.BIN`
  to `8CFD0000`, stages `UTDC.BIN` (2,609,020 bytes) at `8CD60000`, and
  the transfer copies it to `8C010000..8C28CF7C`. That overwrites the
  reader's helper; the game's next disc read jumps into it and the
  console restarts. Quake III Arena uses the same transfer code (Test 89).
  The launcher passes every K-UI check, so the checks cannot see this.
- **K-UI already has a route for this shape:** the low foreground control
  avoids that overlap for Quake III
  ([native-foreground-control.md](native-foreground-control.md)) [record].
  It has no CD music.
- **Case 2, Sengoku Turb F.I.D** ([H2-A result](cdda-h2a-result.md), §1
  and §2): choosing a menu entry stops the system, reads a
  `LOADER_*.BIN` (149,472 bytes) to `8CE00000` and jumps there. The loader
  read `ZERO.BIN` (4,795,300 bytes) over the lease, and the low resident
  refused the read with page `0x100` (the overlap test of
  `native_background_map`).
- **By design today,** a reader with a worker stops when a game loads
  another program over its memory ([coverage plan](cdda-coverage-plan.md)).
- Le Mans ×2 and Soldier of Fortune may be loaders too; they have one to
  three tracks ([E1 spec](cdda-e1-allocator-spec.md), 8.2) [record].

## Ruled out

- **Proving the launcher harder.** UT's launcher passed rounds 1 to 3's
  checks and still restarted; the fault is in what happens after it
  [record].
- **Moving the reader off the low area:** not worth it for CD music
  ([roadmap](cdda-finish-roadmap.md), Phase 2).

## The questions to settle, in order

1. **Detect.** What can the reader see that marks a hand-over in time: a
   read whose span meets the lease (as Sengoku's page shows), a write over
   the helper, the shutdown with caches off, a jump to a staged address?
2. **Stand down.** Can it then release the lease, put back every hook and
   vector it changed, and leave the new program a machine it can run on,
   with no page? This alone is worth a spec.
3. **Follow (optional).** Can it re-prove the new program and lease again,
   so the music goes on? Only if 2 is safe.

## Start from

- [UT diagnosis](cdda-unreal-diagnosis.md) and its evidence
  (`ut_transfer.py`, `ut-transfer.txt`); the UT round 1 to 3 records.
- [H2-A result](cdda-h2a-result.md) §1 and §2 and its evidence
  (`stop-page.txt`, `owner-notes.txt`).
- [native-foreground-control.md](native-foreground-control.md) and the
  Quake III audit in `evidence/quake3-runtime-audit-2026-10-15.md`.
- `src/loader/` for `native_background_map`, the low resident's guest and
  overlap tests, and the worker's terminal path.
- [E1 spec](cdda-e1-allocator-spec.md) 8.2 (the loaders).
- The [group B exit study](cdda-group-b-exit-study.md) for the magazine,
  demo and launcher discs.

## Output wanted

One of:
- **A written spec** for Opus to build at high effort, at least for the
  stand-down: what is detected, what is put back, the commits with one
  behaviour change each, host and linked checks, the console round
  (controls that already play, plus UT US and Sengoku Turb), the reach,
  and the worker bytes needed (the worker is full:
  [room round 2](cdda-room-round-2-spec.md)).
- **Or a finding** that neither can be done safely, with the reason.

Either way, a "Not established" section.
