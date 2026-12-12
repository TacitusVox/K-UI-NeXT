<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Which programs a leftover TMU2 reload can break (host count)

One host count, 11 December 2026, 23:24 CST. Documentation only: no
build, no source change, no console run. The cause and the fix are in the
[MagForce title study](cdda-magforce-title-demo-study.md) and the
[TMU2 reset spec](cdda-tmu2-reset-spec.md). The script and its output are
in [evidence/cdda-tmu2-reload-count-2026-12-12](evidence/cdda-tmu2-reload-count-2026-12-12/README.md).

Tags: [program] read from the game programs; [code] read from repository
sources; [record] from the repository's records; [inference] reasoned,
not observed.

## Result

The question: which programs read TMU2's count (TCNT2) and start TMU2 in
live code, but never write its reload (TCOR2) in live code, like
MagForce? Those are the clocks K-UI's leftover reload `00BE41F0` can
break, and the ones the reset fix changes.

| Class | Meaning | All 426 | CD music discs (183) |
|---|---|---:|---:|
| A | no live TCNT2 read | 340 | 160 |
| B | live TCNT2 read, sets TCOR2 itself | 41 | 8 |
| **C** | **live TCNT2 read, starts TMU2, never sets TCOR2 (like MagForce)** | **23** | **14** |
| D | live TCNT2 read, no live start seen, never sets TCOR2 | 15 | 0 |
| W | Windows CE | 0 | 0 |
| U | not settled | 7 | 1 |

- **23 programs are like MagForce; 14 of them are CD music discs.**
  [program]
  - Each of the 23 comes out C under both liveness rules (below).
- **The 7 in U could add at most 2 to C**, both not CD music discs
  (Grand Theft Auto 2 US, Mat Hoffman's Pro BMX). The CD music disc in U
  (SpecOps Omega Squad) is B or A, never C. So 14 is firm for the CD
  music discs as far as the method sees. [program]
- **No program in the 426 is Windows CE.** `windows_ce` is false for all
  426 in `library.json`; `docs/cdda-coverage-plan.md:161` already records
  that the Windows CE CD music games are not in the 426. [record]
- **How firm.** Firm for what the method can see: literal register
  addresses, straight-line use, and references the method finds. See
  Limits. [inference]

## Class C: like MagForce (23)

| CD music | Region | Product | Title | Library id |
|---|---|---|---|---|
| yes | E | T22903D 50 | EOS | 422 |
| yes | E | T40207D 50 | MagForce Racing | 697 |
| yes | U | T40208N | MagForce Racing | 698 |
| yes | J | T-8101M | Re-Volt | 963 |
| yes | U | T-8109N | Re-Volt | 964 |
| yes | E | T8107D 50 | Re-Volt | 962 |
| yes | E | T22901D 50 | Roadsters | 1018 |
| yes | U | T22901N | Roadsters | 1019 |
| yes | E | MK-5109505 | UEFA Dream Soccer | 1370 |
| yes | E | T-8110D-50 | Vanishing Point | 1395 |
| yes | U | T-8110N | Vanishing Point | 1396 |
| yes | E | T-45003D50 | Viva Rock Vegas | 457 |
| yes | U | T36804N | Walt Disney World Quest Magical Racing Tour | 1433 |
| yes | UE | T36809D 50 | Walt Disney World Quest Magical Racing Tour | 1432 |
| no | E | T9708D 50 | Army Men Sarge's Heroes | 054 |
| no | U | T-9715N | Army Men Sarge's Heroes | 055 |
| no | U | T-9715N | Army Men Sarge's Heroes | 056 |
| no | E | 6100003 50 | Re-Volt demo | 961 |
| no | E | 51031-50 | Sega Worldwide Soccer 2000 | 1092 |
| no | E | 51031-50 | Sega Worldwide Soccer 2000 | 1093 |
| no | E | MK51083 50 | SWWS 2000 Euro Edition | 1094 |
| no | E | T13008N | Spider-Man | 1223 |
| no | U | T13008N | Spider-Man | 1224 |

Regions and products are as `games.json` records them. [record]

## Class D: reads TMU2 but no live start seen (15)

None is a CD music disc. [program]

| Region | Product | Title | Library id |
|---|---|---|---|
| E | T46604D | Conflict Zone | 167 |
| U | T17721N | Conflict Zone | 168 |
| U | T36808N | Sydney 2000 | 1296 |
| E | T36808D 03 | Sydney 2000 | 1289 |
| E | T36808D 05 | Sydney 2000 | 1290 |
| E | T36808D 06 | Sydney 2000 | 1295 |
| E | T36808D 09 | Sydney 2000 | 1291 |
| E | T36808D 13 | Sydney 2000 | 1293 |
| E | T36808D 18 | Sydney 2000 | 1292 |
| J | T1237M | Sydney 2000 | 1294 |
| U | T40205N | Tony Hawk's Pro Skater | 1347 |
| E | T13008D 05 | Tony Hawk's Pro Skater 2 | 1348 |
| E | T13008D 18 | Tony Hawk's Pro Skater 2 | 1349 |
| U | T13006N | Tony Hawk's Pro Skater 2 | 1350 |
| E | T40204D 50 | Tony Hawk's Skateboarding | 1351 |

- In each, the SDK's TMU2 start routine is present but dead, and no
  other live TSTR write sets bit 2. [program]
- The fix sets TCOR2 and TCNT2 only. It does not start TMU2, so it
  changes how these clocks wrap only if something else starts TMU2.
  [inference]

## Class U: not settled (7)

Each comes out differently under the two liveness rules: the timer
routines are referenced, but only from routines the backward search
cannot reach. [program]

| CD music | Region | Product | Title | Referenced | Reachable |
|---|---|---|---|---|---|
| yes | U | T41704N | SpecOps Omega Squad | B | A |
| no | U | T42102N | Grand Theft Auto 2 | C | A |
| no | U | T13005N | Mat Hoffman's Pro BMX | C | A |
| no | J | HDR-0028 | JLeague Pro Soccer Club Maker | B | A |
| no | J | 6107383 | Sakatsuku File Download | B | A |
| no | J | HDR-0126 | Sakatukutokudaigo | B | A |
| no | J | HDR-0183 | Sakatukutokudaigo 2 | B | A |

The B list (41) is in the output file.

## Method

The script's docstring has the exact rules. In short: [program]

1. **Accesses.** Every aligned word naming a TMU register (`FFD800xx`,
   or the `1FD800xx` alias), loaded by a `mov.l @(disp,PC),Rn`, and
   every `mov #-40,Rn; shll16 Rn`. From each, Rn is followed for up to
   32 straight-line instructions, base-plus-displacement included. Kept:
   TCNT2 reads, TCOR2 writes, and TSTR byte writes with bit 2 set (a
   constant, or TSTR read back and changed by `or #imm`).
2. **Routine.** From the access back to the instruction after the
   previous rts/rte/jmp delay slot, and forward to the next one.
3. **References into a routine.** A word (aligned or at a 2-byte offset;
   `8C`/`AC`/`0C` alias) equal to an address in it, or a
   bsr/bra/bt/bf from outside it. A branch decoded from a literal pool
   is not a reference.
4. **Two liveness rules.**
   - *Referenced*: the routine has a reference, or holds `8C010000`.
   - *Reachable*: a backward search reaches a root: the entry
     `8C010000`, or a word no `mov.l` loads (a data pointer, such as a
     function table). A word that a `mov.l` loads counts only if its
     loading routine is reachable.
   - A program whose class differs between the two goes to U.
5. **CD music disc:** four or more high-density audio tracks in
   `games.json`, as in the coverage plan (183). [record]

The first pass had no pool rule. It made the PAL Jedi Power Battles
TCNT2 read live through a pool word decoded as `bt/s`, while the US copy
of the same code came out dead. With the rule, 18 programs moved, 17 of
them to A. The evidence README lists the moves. [program]

## Controls

- **MagForce.** Both programs come out C under both rules, at the
  study's addresses: TCNT2 read E `8C078918` / US `8C078394` (the
  routine at `8C078914` / `8C078390`); start E `8C0787FE` / US
  `8C07827A`; TCOR2 write E `8C078908` / US `8C078384`, dead. [program]
- **One B by hand: 102 Dalmatians (PAL, T36813D 05).** The routine at
  `8C044DAE` stops TMU2, writes TCOR2 = FFFFFFFF, writes TCNT2 and puts
  TSTR back. It is called from the game's timer set-up at `8C06367A`,
  which also calls the prescaler and start routines. So the game sets
  the reload itself. [program]
- **SHA-256.** All 426 programs match `program_sha256` in `games.json`.
  [program]

## Limits

- **Only literal addresses.** A register reached through a pointer kept
  in memory, through GBR, or through a channel index (`@(r0,Rn)`) is not
  seen. One program has an indexed access through a TMU base (Ms.
  Pac-Man Maze Madness US, `8C04AD50`), and it is dead. [program]
- **Straight-line follow.** The walk stops at 32 instructions and drops
  r0-r7 at a call. It can miss an access; it does not invent one.
- **Liveness is static.** Data pointers count as roots even if the table
  holding them is never used, so "live" can be too generous. A call
  through a computed address (`braf`, `jsr` to an address built at run
  time, an address in another file) is not seen, so "dead" can be wrong.
  The two rules bracket this; where they disagree, the program is U.
- **Only the startup program.** Discs that load other programs, or
  overlays, are not read. A TMU2 clock in one of them is not counted.
- **Read, not traced.** The count says the clock exists and is live. It
  does not say what the game uses it for, or whether a wrong value is
  visible.

## Not established

- Whether any C program other than MagForce shows a fault with K-UI's
  reload. Not measured; the clock's use was not traced, as asked.
- Whether the D programs' TMU2 count moves at all after K-UI's hand-over.
  It depends on what TSTR K-UI leaves, and whether some unseen code starts
  TMU2. Not measured.
- The U programs' real class.
- TMU0 and TMU1 clocks: not counted.

**Lead (not studied):** the 15 D programs read a TMU2 count whose start
the method finds only in dead code; if K-UI hands over with TMU2 stopped,
their reading may be constant, which the reset fix would not change.
[inference]
