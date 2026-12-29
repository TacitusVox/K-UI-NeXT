<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Guilty Gear X sample disc: why the music has nine short gaps

Study of 27 December 2026, asked for by the owner ("Study the gaps on the Taikenban"). Reader `ed9fb52cc180`, K-UI `486945561b22`,
product `6107937` V1.001, `1ST_READ.BIN` CRC-32 `3D6E0E02`. No reader or K-UI was built or changed.

## In short

- **The reader works without a spare timer in this game, although timers 1 and 2 are free** [console, program]. It takes a timer
  only if the timer's entry in the game's interrupt table holds the SDK's default. This game's library writes zero there.
- **Zero means "no handler", not "in use"** [program]. The reader's test is stricter than it has to be here.
- **Without a timer, a lost byte stops the card stream until the next heartbeat** (up to 16.7 ms) instead of 2.62 ms [code].
- **The likely cause of the gaps** [inference, model]: for about 18 frames in a row or more the game reads the sound chip 1 to 1.5 ms
  behind each heartbeat. Each frame then brings fewer than the 5.74 card blocks the music needs, and the buffer empties.
- **Proposed fix:** the sample disc's reader also accepts an entry of zero, takes timer 1, and puts the zero back. [Built on 27 December](../cdda-ggs-timer-build/README.md), not run on a console yet.

## What the program does

`8C078E20`, the library's start, calls `8C078FD0` (set handler) for its events 0 to 12 with handler 0. Events 5 to 11 are the
interrupt codes 400, 420, 440 (timers 0 to 2) and 700, 720, 740, 760; `8C078FA4` writes the entry. The start has one caller, `8C0101E0`.

- In the start-up model the entries of timers 1 and 2 are written twice: the SDK's default, then zero. **No later write** in
  seven scenes of 100 million steps each ([table_writes.txt](table_writes.txt)). The model runs no real fight.
- No call, stored address or branch in the sample leads to the SDK's routines for timers 1 and 2 (`8C0B6AD4` to `8C0B6D18`,
  timer 0's excepted).
- The game's timer 0 routine `8C07AA40` changes the start register by read, change and write with interrupts masked. It keeps
  timer 1's bit.
- Every other condition of the reader's is met [console]: start bits 01, priorities 0000, timer 1's control 0000.
- The full game shows the same marks on the console and has the same library. It was not run in this check.

## What the console showed

| | Sample disc | Full game |
|---|---|---|
| Music | 204.7 s | 230.7 s |
| Buffer run dry | **9** | 0 |
| Card streams with a timer / without | 0 / 1,053 | 0 / 1,165 |
| Bytes lost inside a run, a second | 28.4 | 29.1 |
| Blocks read again, a second | 5.0 | 4.9 |

- The heartbeats went on through the gaps: 12,328 leave about 0.17 s of silence a gap [arithmetic]. So the game did not lock the
  reader out; the card's data came short.
- The averages are equal in both games. The report has no times, so the bad moments do not show in them.

## The model

[timer_model.py](timer_model.py) is Fire Pro Wrestling D's model with this reader's rules, with and without a timer
([results](timer_model.txt)). The loads are assumed.

| Sound reads in every frame | No timer: dry a minute | Timer |
|---|---|---|
| 0.3 ms behind the heartbeat | 386 | 0 |
| 1.0 ms | 309 | 0 |
| 1.5 ms | 139 | 0 |
| 2.0 ms and later | 0 | 0 |
| At random times, up to 350 bursts a second | 0 | 0 |

- At 1.0 ms and 60% of the frames it loses 27.4 bytes a second, as the console does, with no gap. Only an unbroken run of such
  frames empties the buffer. That fits few, separate gaps beside normal averages.
- **What does not fit:** the console reads 5.0 blocks a second again, the model at most 2 in the loads near 28 bytes a second.
  The real pattern of reads is not matched.

## Corrections to the first record

- **The buffer** gives at most 12,943 frames, **293 ms**, not 347 ms: the writer keeps 2,353 of its 15,296 frames back.
- **Timer 0** stays ruled out, for another reason. Under this sound driver a jump of timer 0 is counted as "run dry", never as a
  clock fault, so "no clock fault" proved nothing. But a jump also makes the emulated drive count dozens of false laps (98 in
  the full game's failed run). The sample shows 1.

## The change, if the owner wants it

- In `timer_choose` (`src/loader/toy_wire_stream.c`), only in the sample disc's build (`TOY_GGX=2`): an entry of zero counts as
  untouched, and `timer_default` keeps what was found, so that zero is put back.
- The full game's accepted reader and every other reader keep their bytes, to be proved by rebuilding.
- K-UI needs a new build for the new file's identity.
- One launch answers it: the report should show streams begun with timer 1, and no buffer run dry. If streams have the timer
  and the buffer still runs dry, the cause is another one.

## Not established

- When in the fight the gaps came, and what the game was doing. No console measurement places the reads behind the heartbeat.
- Why the full game had none in 231 s. It has the same weakness; it may have been luck or lighter scenes.
- That timer 1 works in this game on the console.
