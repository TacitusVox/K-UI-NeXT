<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Why Windows CE games run worse than regular ones, and what to build (29 December 2026)

**Status: a study. Nothing was built and nothing was run for it.** The owner asked for the best way forward after the
[shorter slowdown](evidence/wince-slow-window-2/README.md) changed nothing they could see. It answers four questions and
proposes one design and one measuring run.

Tags: [console] measured on the owner's console, record linked; [code] read in K-UI or in a game's own files;
[computed] arithmetic on those; [estimate]; [inference].

## In short

1. **Lost bytes.** Windows CE games do not lose more bytes than a regular game's movies do. Their reader reacts far worse:
   it stops the card, starts it again and reads on at half speed. The regular games' reader goes on in about 14 us.
2. **Maximum Pool.** What it waits for has never been measured. Its slow openings are its title movies, and the card
   already delivered more than the highest rate the program asks its movie player for. The processor is the first suspect.
3. **KISS.** Solved on 1 January 2027 ([evidence](evidence/wince-movie-freezes/kiss/README.md)). Europe asks for a 50 Hz picture that a
   US console does not have. The US disc runs out of memory with CD music On.
4. **Build the regular games' card stream into the Windows CE readers**, `ce-boot.kui` first. It removes the restarts, the half
   speed and about half of the reader's processor time, and it works the same for every game.
5. **Measure first.** Read-ahead (21 November) and the shorter slowdown (28 December) both came from estimates, and the owner saw no
   difference. One launch each of three games would show what they wait for.

## 1. Lost bytes

### Regular games lose as many

| Game | Lost bytes per 1,000 card blocks [console] | What its reader does |
|---|---|---|
| Dead or Alive 2 (regular), older reader | [5 to 25](games-background-reader.md) | goes on in place at the game's next call |
| Toy Commander's movies (regular), card stream | [166](#4-the-designs) to [349](toy-wire-stream-test-68.md) | goes on in place at once, repairs the byte |
| Windows CE games, November and December | 13 to [152](evidence/wince-slow-window-2/README.md#console-results) | stops, starts again, half speed |
| Armada's movie (Windows CE), October | [about 220](evidence/ce-token-slicing-2026-10-04.md) | went on in place when it could |

What one lost byte costs:

| | Windows CE reader today | Regular games' stream |
|---|---|---|
| The card | stopped and started: 1.1 to 1.4 ms [console] | paused: about 14 us [console] |
| Afterwards | 16 to 64 blocks at half speed (2 to 16 in the last test), 0.33 ms more each [console] | full speed |
| Game's interrupts held off | the whole restart | one short visit |
| The block | read again | repaired; about 3 losses in 100 [still restart the card](toy-wire-stream-test-77.md) [console] |

### Why Windows CE does not go on in place

It did, on 3 and 4 October. On 6 November a repaired block in Virtua Cop 2 passed the card's check and was wrong
([record](sci-damaged-block-reread.md)). Every repaired block has been refused since, and the SCI3 driver of December leaves the repair out.

The weak part was the check, not going on. The card's CRC has 16 bits. Finding the lost byte uses up 8 of them, which leaves
1 chance in 256 of missing a mistake. A raw disc sector has a check of its own with 32 bits, and the CE reader does not use it.
The regular games' stream uses both: 17,140 bytes repaired, 11 not explained by the CRC and handled otherwise, no failed game
read ([Test 68](toy-wire-stream-test-68.md)) [console].

### What holds the bus

A byte is lost when something keeps the card's DMA off the memory bus for more than 0.64 us, or 1.28 us at half speed.

| When in a block the byte was lost, Armada's movie [[console](evidence/ce-token-slicing-2026-10-04.md)] | Receptions |
|---|---|
| First 82 us: mostly the reader's own interrupt, the game stands still | 53 |
| 82 to 246 us: the game runs again | 15,746 |
| Last 82 us | 2,998 |
| At the very end | 12 |

- **The game's own program causes the holds** [inference]. Almost nothing is lost while it stands still.
- **More than one thing does it** [inference]. In Armada, 22% of receptions lost a byte at full speed and 2.6% at half: its
  holds are mostly shorter than 1.28 us. A 4 KiB piece of the graphics driver's DMA takes at least 5 us [computed], so that is not
  Armada's cause. Nightmare Creatures II and Super Runabout still lose 60 to 69 per 1,000 at half speed, so they have longer holds.
- **Candidates** [code]: the graphics driver's DMA, polygons written straight to the graphics chip, reads of the sound chip.
  Which one it is in which game has not been measured.
- **So no fix for a single cause is enough.** Going on in place costs one byte for a hold of any length.

## 2. Maximum Pool

**What is known**

- **The slow "animations" are its title movies.** The two files timed on 20 November took 7.5 and 7.7 s. `INTRO.SFD` and
  `BEFOREMAX.SFD`, the first two of its four title movies, have sizes in the same ratio [console; code].
- **The card was not shown to be too slow.** The program opens its movie player for at most 4 Mbit/s, which is 512 KiB/s, and gives
  it about 1 MB of buffers [code]. The reader delivered about 568 KiB/s in the slowest session and 603 to 635 later [computed].
  The program always asked for the next piece at once, but with buffers that large a movie at full speed does the same.
- **The menus are a separate complaint.** They stayed slow in every session. The reader had been
  [idle for 0.64 s](wince-timing-session-1.md) when the timed launch was ended [console], so part of the slowness is the game's own.

**Why the processor is the first suspect** [inference]

- The reader takes the game's processor for every block. On 20 November that was [14.9% of the recorded time](wince-timing-session-1.md)
  [console], and I estimate 15 to 23% while a movie runs. The disc drive costs almost nothing.
- Armada's movie became smooth when the reader's share fell [from 49% to 19%](armada-movie-timing-test.md) [console].
- Toy Commander's movie player was ["short of processor time, not of data"](toy-wire-stream-test-74.md) [console].
- Sno-Cross's picture froze while its data [arrived on time](wince-timing-session-1.md) [console].

**What speaks against it:** the smooth Bust-A-Move 4 gave its reader 13.2%, almost as much. And no record says whether the
original disc plays Maximum Pool's openings smoothly.

**Not known:** the real data rate of the four movies, how many pictures per second are shown, and how much of the processor is idle.

## 3. KISS Psycho Circus with CD music On

**Answered since:** [both causes](evidence/wince-movie-freezes/kiss/README.md). What follows is the state before.

- **Windows CE had started.** Every stop in K-UI's own launch code draws a page of text [code].
- **Its readers are the first with an unusual end of memory to run on the console.** The others of that kind (Q\*bert, Tomb Raider
  Chronicles, Rainbow Six) are built and have not been run. KISS's Windows CE has 128 KiB more at the top of RAM than most. With
  music it gives up 640 KiB instead of 512, plus 345 KiB for the music's sound buffer [code].
- **New: the program can stop without a word.** At its start it claims one block of 8,008 KiB for its own heap and never checks the
  answer. If Windows CE refuses, it writes to address 0 and stops with no message [code]. That would look like a black screen.
- **But that claim should still fit.** At 2.6 s with music Off, 3,688 KiB were free [[console](wince-data-session-1.md)]. With music, about
  2,700 KiB would be left at that point [computed]. What the game claims later is not known.

So memory is possible and not proven. The European disc has never been started with CD music Off, and what the US disc did with
music On is not on record. **Next: the European disc with CD music Off, on the card as it is.**

| Result | Meaning |
|---|---|
| Black again | The disc or its kernel, not the music. |
| It runs | The music reader or the memory it takes. The next reader build then has to leave marks to show how far the program got. |

## 4. The designs

For one 64 KiB read of Maximum Pool, now about 82 ms [console]:

| Design | Card time [estimate] | Reader's processor time [estimate] | Covers | Verdict |
|---|---|---|---|---|
| Today | 82 ms | 17 to 25 ms | - | |
| **A. The regular games' card stream** | 50 to 55 | about 10 | every kind of hold, every game but for the exceptions below | **Build this** |
| B. Today's reader, going on in place | 53 to 58 | 11 to 18 | every hold, badly where losses come in clusters | Only if A does not fit |
| C. Card DMA before graphics DMA | not known | the same | long holds of the graphics driver only | No: a patch in every game's driver. In Toy Commander it did not help: 16.6% of blocks lost a byte before, 22.1% after [console; reports 34 and 36 of commit `41b5ad3f`] |
| D. Long runs without repair | [56 to 62](wince-loading-runs.md#the-numbers) | not known | every hold | No: each loss still stops the card |
| E. Loading whole files into free RAM | - | less while playing | movies only | Not first: takes megabytes from the game |

A's processor time is the regular games' measured cost, [66 us a block](toy-wire-stream-test-77.md) against 122 us in Armada's Windows CE
reader [console]. A also makes a second step possible: reading on in the 24 ms after each piece in which the card stands idle today.

### How A fits Windows CE

- **Reused:** the stream (`src/loader/toy_wire_stream.c`), the repair from the sector's parity (`src/core/mode1_erasure.c`) and their
  test models. Together 8.4 KB of code and a ring of 32 KiB [count].
- **Memory:** `ce-boot.kui` gets 64 KiB at the top of RAM. That was [safe on seven kernels](wince-pool-readahead-test.md) [console]. The
  [9 of 94 kernels](wince-universal-scope.md) with another end of memory, KISS's among them, keep today's reader at first. The CD
  music readers already own enough unused pool.
- **A timer:** the stream waits 82 us to 1.31 ms when losses come close together. Windows CE uses all three timer channels
  [code, `nk.exe` and `timer.dll`]. The processor's **watchdog** looks free: no module of five kernels holds its address [code]. Its fixed
  periods are exactly these waits. KOS documents it as working on the console and unused by commercial games. It can also give the
  reader short follow-up visits. This is the one part with no precedent here.
- **Rules from earlier failures:**
  - A run is never longer than one interrupt can process. In Test 68 a run brought 16 blocks and a visit read about 6, so the stream stood still.
  - No request ends inside the game's own call, and the card does not run between requests in the first build. The read-ahead build of
    21 November did both, and 4x4 Evolution crashed on it.
  - An interrupt holds the game for at most 0.5 ms. A restart today takes 1.1 to 1.4.
  - Images with 2,048-byte sectors have no sector check, so they keep today's re-read.
- **Switch:** off by default. The 24 accepted recipes stay byte-identical.

### Order

1. The measuring run below, with today's reader.
2. The stream in `ce-boot.kui`: inside requests only.
3. Reading on between requests, as its own change.
4. The CD music readers.

**Not promised by A:** a cure for Resident Evil 2's halts, Sno-Cross's freeze or Urban Chaos's lurches. They did not follow read speed.
If they are short of processor time, A helps them; the measuring run includes one of them to find out.

## 5. The measuring run

`ce-boot.kui` with today's reading unchanged, plus counters. Built and run on 29 December ([record](wince-measuring-run.md), [results](evidence/wince-measuring-run/console-results.md): the first row of the table below).
The watchdog interrupts the game about 190 times a second, and the reader notes:

- where the program was: idle, in the game, in Windows CE or in the reader;
- how many new pictures were shown each second;
- at each lost byte, what was running and how long after the last one.

The report is saved to the card when the game is ended with A+B+X+Y+Start, so no photo is needed. **Start then resets the
Dreamcast**, as the owner asked, in a commit of its own. The CD music readers get that with their next build.

| Launch, once each, CD music Off | Why |
|---|---|
| Maximum Pool (US): title movies, then half a minute of menus | The complaint |
| Sno-Cross (US): its movie | It freezes with its data on time |
| Control: Bust-A-Move 4 (US) | What a smooth game looks like in the same report |

KISS Psycho Circus (Europe) with CD music Off can be tried at the same time. It needs no counters, only whether it starts.

| What the report shows | What it means | Then |
|---|---|---|
| Almost no idle time while pictures are late | Short of processor time | A, for its lower cost |
| Idle time, and the game waits for reads | Short of data | A, and reading on between requests |
| Idle time, and the data is there | The game waits for something else | A will not fix that game. Look at what it waits for |

**Cheapest check of all:** does Maximum Pool's original disc play its openings smoothly? If not, the target for that game changes.

## 6. Corrections and open points

- Maximum Pool's "animations" in the records of 20 and 21 November are its title movies.
- The 9 to 35% expected from the shorter slowdown was wrong for what the owner sees: it counted card time only.
- Not known: what the card's byte-by-byte DMA costs a game's own memory accesses. It is the same in every design above.
- Not checked: the watchdog on the console; the stream's real size and stack in the Windows CE reader; free memory in play.

## For the study of 31 December 2026 (max effort, at the owner's request)

**Continued in [the pickup note of 31 December](wince-pickup-2026-12-31.md): the work on `codex/wince-reader-handoff` answers part of this.**

The owner, 29 December: the RAM movie test's crash was "just being frozen at the SegaNet screen". Gameplay "felt about the same, but I feel like we should have BETTER gameplay since WinCE games generally seem to be weaker titles
and we have more ram available. Arguably this should be an easier question to solve than native CDDA games". One design for the whole library; no per-game fix.

Questions to settle, before anything is built:

- What limits gameplay, not movies, in these games? The reader costs nothing while nothing is read, and spare RAM does not raise a frame rate by itself.
- Windows CE's own share: in Maximum Pool's opening its kernel took 7 to 11% of the processor and its system library 11 to 15% [console]. Can that cost be cut in code which many games share, found by its pattern and not by title?
- The same for the shared sound driver, whose reads cause most of our lost bytes.
- What the owner would see, and which result would prove each idea wrong.

**Main direction, the owner, 29 December: "we should look at WinCE itself for improvements".** First step, from the saved sessions alone: which kernel and system library routines take the time, in gameplay as well as movies, and in how many of
the surveyed games the same code is present. The game's own code took 72 to 75% in Maximum Pool's opening, so Windows CE's part is the most that can be won there.

**Also the games' own code, the owner, 29 December: "it seems like it's being wasteful"; breaking things in new ways in a test is no great worry to them.** To settle: how much of it is work, and how much is waiting in a loop or drawing the same
picture again (Maximum Pool's opening changes the picture 60 times a second whatever it has decoded); and which routines several games carry in the same form (movie decoder, memory copies, arithmetic from the same compiler and libraries).
Processor time has been sampled in three games only, two of them mostly in movies.
