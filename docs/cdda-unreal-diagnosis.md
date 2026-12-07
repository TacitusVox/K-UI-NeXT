<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament restarts with CD music On (diagnosis)

Diagnosed 7 December 2026, by reading. No build and no console test.
Console result: round 2, 6 December 2026, slot 010
([record](evidence/cdda-data-word-round-2/console-2026-12-06/reading.txt)).
K-UI `f7ed1419c4bc` and CD music reader `b3fd7835b486`. The launch record
was followed by a restart after the bootstrap screen, with no report. With
CD music Off the game works (the owner, 6 December).

## In short

UT's boot file is not the game. It is a small launcher that loads the game
over itself. The CD music reader proved and leased the launcher, so its
helper code sits inside the launcher's memory. When the launcher copies the
game into place, the game's bytes overwrite that helper. The next disc read
the game makes jumps into it, and the console restarts.

This is the same failure as Quake III Arena's restart in Test 89
([record](cdda-background-test-89.md)), already explained in October
([Quake III audit](evidence/quake3-runtime-audit-2026-10-15.md),
[foreground control](native-foreground-control.md)). The two discs use the
same transfer code. The checks that admitted UT's launcher in round 2 could
not see it, because the launcher itself passes all of them.

## The hand-over

Read in the launcher (private, not committed) and in the disc's file list.
[Script](evidence/cdda-unreal-diagnosis/ut_transfer.py) and its
[output](evidence/cdda-unreal-diagnosis/ut-transfer.txt).

| Step | Memory written |
|---|---|
| The launcher, `1ST_READ.BIN` (170,208 bytes), runs | `8C010000..8C0398E0` |
| It reads `GINXFER.BIN` (8,436 bytes), the transfer program | `8CFD0000..8CFD2800` |
| It reads the game, `UTDC.BIN` (2,609,020 bytes) | `8CD60000..8CFDD000` (staged) |
| The transfer copies the game into place, then starts it | `8C010000..8C28CF7C` |

- The staging rule is the one the Quake III audit read: top `8CFE0000`,
  minus the file's size, rounded down to 64 KiB. UT's launcher holds the
  same constant, `8CFE0000`, and loads it at `8C01064E`. It also holds the
  restart stack `8C00F400`, as Quake III's does.
- The routine that loads that constant masks interrupts first.
- The transfer resets the vector base and the stack, then starts the game
  at `AC010000`. (This is from the Quake III audit. UT's `GINXFER.BIN`,
  supplied by the owner later on 7 December, is byte for byte Quake III's:
  [inventory](evidence/cdda-unreal-diagnosis/README.md).)

## What breaks

- **The lease is inside the copy.** The sweep places the launcher's pool at
  `8C0965A0..8D000000`. The reader takes its lease at the bottom of the
  pool, so the lease runs from `8C0965A0` to `8C0DD5E0`. That is inside
  the copy, which runs from `8C010000` to `8C28CF7C`.
- **The low reader keeps calling into it.**
  - On every disc call, the low reader calls the auxiliary's visit entry,
    whose address is held in `vector600`
    (`native_readahead_visit` in `src/loader/retail_async.c`).
  - It calls it at the demand GD entry and exit, and at delivery.
  - The auxiliary lives in the lease.
  - After the copy, that address points into the game's own bytes.
- **The worker's other hooks go too.** They are patched into the launcher's
  code, including its Maple completion, which gives the heartbeat. The copy
  overwrites that code, so the heartbeat stops. No stop runs, so no report
  is written.
- **Why CD music Off works.** The sweep's `new` record refuses the
  launcher, so K-UI starts the standalone New reader instead. It has no
  lease and no auxiliary, so it holds nothing in the memory the copy
  writes. Quake III ran the same way, under the low foreground control,
  on 2 November.

Not established, and not needed for the fix:

- the exact instruction that faults (it depends on `UTDC.BIN`'s bytes,
  which are not on hand);
- whether the first fault comes at the game's first disc read or earlier.

## The game itself would not be admitted either

PAL Unreal Tournament (T15113D 50) boots its game directly: one 2,611,836-byte
`1ST_READ.BIN`, close to US `UTDC.BIN`. Today's checks refuse that program
first for its allocator: "SDK heap family not resolved"
([gates](evidence/cd-audio-corpus-2026-11-20/gates.json)). It is likely
[inference] that US `UTDC.BIN` has the same allocator. If so, CD music in
UT needs a new allocator family as well as a way to follow the transfer.
That is not a small fix.

**Settled by the [study](cdda-unreal-study.md), 7 December:** `UTDC.BIN`
uses the TAIL32 family K-UI already supports. Its pool proves; K-UI's proof
refuses it for a data word that reads as a second load, and for a second
initializer call at engine shutdown. No new family is needed.

## Other discs with this transfer

These discs carry `GINXFER.BIN`, and the sweep admits their boot program to
the CD music reader:

- Quake III Arena (both), Striker Pro 2000, ESPN NBA2Night;
- Smash Pack, which has its own exact route;
- Super Euro Soccer 2000, Buzz 2000 (four), NBA 2K, NFL 2K;
- DreamOn 4, Fur Fighters/DOA 2 demo, Dreamcast Generator.

Some may be full games that keep the transfer only to start another disc's
program. Which of them copy a second program over the first is not
established. Quake III does. Whether each has CD music to offer was not
checked here.

## Fix options

1. **K-UI does not offer CD music for a launcher that hands over to another
   program (recommended).**
   - K-UI only. No reader change.
   - UT then starts as with CD music Off, which works today, and the menu
     shows why there is no music. This is the authorized "show the reason
     where it cannot".
   - Quake III gets the same protection, and Background New with it (Test 89).
   - The design question is the rule. It could be:
     - a short list of known launchers (UT U, Quake III ×2);
     - or a test on the boot program: it carries the transfer code, and the
       disc's `GINSU.INI` names another program first.
   - The list is exact and cheap. The test also covers discs not yet seen,
     but it must not catch full games that keep the transfer only for
     leaving the game.
   - Before choosing, the test's reach over the 426 programs would need
     one sweep.
   - Cost: a spec, then one K-UI round.
2. **Follow the transfer (not recommended now).**
   - The reader would rebind to `UTDC.BIN`:
     - lease in the game's pool;
     - hooks in the game;
     - its helper moved before the copy.
   - The low readers have 12 and 24 bytes free.
   - It probably needs a new allocator family as well (above).
   - It needs `UTDC.BIN` from the owner to study.
   - It would give one game, plus Quake III if its allocator also fits.
3. **The reader drops its helper when the transfer is read (not
   recommended).**
   - The low reader would see the read of `GINXFER.BIN`, unbind the
     auxiliary, silence the music and stop its timer, and go on as CD
     music Off.
   - The result is the same as option 1, but it costs low-reader room,
     which is not there, and a reader round.

## Model and effort

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Option 1's rule choice and spec | Strongest | Max (a design decision) | Off |
| The sweep for the test-based rule, if chosen | Opus | Medium | Off |
| The K-UI round from the spec | Opus | High | Off |

## Not measured

The following were left unmeasured to keep to this step:

- the reach of a transfer test over the corpus;
- which other transfer discs hand over to a second program;
- UT with Background loading Off.
