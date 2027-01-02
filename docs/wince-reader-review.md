<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Review of the Windows CE reader against SCI2, SCI3, SCI4 and the run reader

**29 December 2026: [the performance study](wince-performance-study.md#4-the-designs) replaces steps 4 and 5 of section 6.** Runs that stop
at each lost byte give way to the regular games' card stream, which goes on and repairs it.

24 December 2026 (CST). A review and a recommended design. **Nothing here is built, and nothing here has run on a
console.** Asked for by the owner the same day: review the reader before adding more games, apply what SCI2 to SCI4
and the run reader taught, and use the RAM Windows CE leaves free.

Tags: [console] seen on the owner's console; [code] read in this tree; [count] counted on a build; [estimate];
[design]; [inference]. Files named as `wnfca3:` are on `claude/project-thread-wnfca3`.

## 1. In short

- **Worth doing: runs.** One DMA takes many card blocks instead of one. Two gains:
  - reads that lose bytes, mostly movies: 64 KiB in about 52 to 75 ms against 65 to 82 in three of the five measured
    games; the two worst games could gain or lose nothing [estimate];
  - the music's interrupt work: 5.4% of play in Armada [console; arithmetic] to about 1.6 to 3.4% [estimate].
- **Not a gain:** reads that lose no bytes. They already run at about 93% of the wire [console; arithmetic].
- **The first step needs no more RAM.** 60 KiB of the music reader's own 512 KiB pool is never used in the modules
  without a virtual VMU [code]. It can hold the run buffer.
- **SCI3 has to come first.** The music reader's low program has 28 bytes free [count].
- **The memory figure holds** for all 17 games measured: 3,508 KiB free at the least, music off [console]. Rainbow Six
  is the exception to plan for: 3,840 KiB for Windows CE in total, never measured.

## 2. What the reader does today [code; console]

| | Today | Source |
|---|---|---|
| Receive | One 512-byte block per DMA, one interrupt per block | `sci_stream.c`, `retail_async.c` |
| After a lost byte | Card stopped and started (1.1 to 1.4 ms), then 16 to 64 blocks at half clock, 0.33 ms more each | [timing session 1](wince-timing-session-1.md), [adaptive window](wince-adaptive-window-test.md) |
| Clean 64 KiB read | 52.3 ms; the wire's own time is 48.5 | the same |
| Music | 16 sectors at a time (74 blocks); 8 blocks a turn while the game reads | `armada_ce_stream_transport.c` |
| Music reserve | At least 566 ms fresh in Armada over 244 s | [chain test](wince-cdda-chain-test.md) |
| K-UI's share of play, Armada with music | Interrupts 6.7%, worker 1.8% | the same |

## 3. The lessons, one by one

| Lesson | From | In the CE reader? | Verdict |
|---|---|---|---|
| Many blocks per DMA, sorted afterwards | SCI2, run reader | No | **Take.** The main gain |
| Smaller driver, one restart per lost byte | SCI3 | No; still the old driver | **Take first**, for the room |
| Card's bit order asked for (SDIR), no turning of bytes | SCI2, SCI3 runs, SCI4 | No | **Take**, inside runs |
| CRC while programmed bytes arrive | SCI4 | No | **Later**: only the fallback after a second failure uses programmed bytes |
| A call never waits on a run | Run reader | In effect: calls took 267 ms of 244.5 s of play | Keep it as a rule for runs |
| Music never takes the card from a game's read | CD music readers | Partly: the music takes 8-block turns, longer when low | **Change**, once the reserve is longer |
| Code outside the low program | CD music runs | Yes: the controller lives in the pool, 46,000 bytes free | **Use it** for the run code |
| Every block's CRC kept; a rebuilt byte never published | all | Yes | Keep |
| Longest call and still frames as the gate | DOA2 rounds | Partly | **Take** for each test |

Two warnings from the same work:
- Runs alone made Dead or Alive 2's reads only 2.6% faster (`wnfca3:docs/bgtime-result.md`), because that game loses few
  bytes: 0.86% of blocks. The CE games measured lose 2 to 5.5%, and lose time to the half clock on top. That is why
  the gain is expected here and was not there.
- Read-ahead into spare RAM was tried on 21 November: no visible difference, and one crash on that build in 4x4
  Evolution ([record](wince-pool-readahead-test.md)). This design does not bring it back.

## 4. What runs should give [estimate]

[`estimate.py`](evidence/wince-reader-review/estimate.py). Its model of today's reader gives the five measured medians
within 5%. "Best" counts the lost bytes as measured; "worst" doubles their rate, since they come in clusters, and adds the
29% of runs that lost a byte at once on Dead or Alive 2.

| 64 KiB read, median | Today [console] | Runs, best | Runs, worst |
|---|---|---|---|
| Super Producers movie | 64.8 ms | 52 | 58 |
| Resident Evil 2 | 72.9 | 55 | 64 |
| Maximum Pool | 81.7 | 58 | 75 |
| Armada intro | 89.7 | 65 | 93 |
| Super Runabout | 97.2 | 70 | 107 |

So the half clock stays as the fallback: after two short runs, the next is taken at 6.25 MHz. Resident Evil 2's halts and
Sno-Cross's movie freeze did not follow read speed on 20 and 21 November; runs are not expected to cure them.

## 5. Memory, per game

The free figure is CE's own count of free pages at the end of a launch, music off, 19 November
([record](wince-data-session-1.md)). It is one moment, not the lowest of the session. The music reader takes 512 KiB, and
its sound buffer another 345 KiB of the game's memory; the last column takes both off [arithmetic].

| Game | Free, music off | Left with music |
|---|---|---|
| Urban Chaos | 3,508 KiB | about 2,650 |
| Wild Metal | 3,656 | no CD music route |
| KISS Psycho Circus | 3,688 | about 2,830 |
| NFL QB Club 2000 | 3,796 | about 2,940 |
| Virtua Cop 2 (JPN) | 3,896 | about 3,040 |
| The other 12 | 4,908 to 12,216 | about 4,050 or more |

Never measured: Q\*bert, Tomb Raider Chronicles, Rainbow Six, Greatest Arcade Hits 2, QB Club 2001, Spirit of Speed 1937 and
the other kernels. For those only CE's total is known [count, 35 US kernels]:

| CE's total RAM | Games |
|---|---|
| 3,840 KiB | Rainbow Six |
| 9,696 KiB | Q\*bert |
| 12,800 to 15,040 KiB | the other 33 |

So: no extra RAM in the first steps; up to 512 KiB more is reasonable on the 12,800 KiB and larger kernels; Q\*bert and
Rainbow Six keep the small layout until a launch has measured them.

## 6. Recommended design [design]

1. **Low program: SCI3's driver**, with the CE reader's own additions kept: the half-clock refetch and the token search in
   slices. It frees roughly 1 KB (native readers: 832 to 1,476 bytes; CE not counted yet). No change in behaviour intended.
2. **Run buffer: private, in the pool**, `+0x70000` to `+0x7f000` (60 KiB, 119 blocks). The native readers receive into the
   game's own buffer because they have no RAM to spare. CE's destinations can be virtual, scattered or in video memory;
   a private buffer avoids all three, and the existing copy routine stays.
3. **Music by runs first.** One run fetches up to a whole 74-block job. The interrupt only ends a run and starts the next.
   The worker thread checks and copies, with interrupts on.
4. **Then the game's reads by runs**, from the same buffer: up to 8 blocks sorted in an interrupt and 64 in a call, no call
   waiting on a run. A game's read ends a music run at once; blocks already received are kept.
5. **Then the same for `ce-boot.kui`** (CD music Off), with a 64 to 128 KiB pool. A 64 KiB pool passed on seven kernels.
6. **Extra RAM last, where the kernel has it:** a longer music reserve (384 KiB is 2.2 s) so that the music can leave
   most loads alone, and a map of more than 64 entries, which Nightmare Creatures II needs.

Left out of the first step: the combined Armada music and VMU module, which uses that 60 KiB. The installed K-UI should
not need a change before step 6 [inference: the pool's place and the module record do not move; to be checked in the build].

## 7. Tests

**Step 1 to 3:** Armada (US), against its 21 November numbers: interrupt share 6.7%, reserve 566 ms, no gaps. Then Worms
World Party by ear. **Step 4:** Super Producers' movie and Maximum Pool's opening, with a timing build: median read time.
**Pass:** nothing slower, no CRC fault reaching a game, no call over 8 ms, music without a gap.

**The seven new test files.** Four launches are enough as a baseline:

| Launch | Stands for |
|---|---|
| Sega Rally 2 | the Worms-type kernel |
| Q\*bert | the moved pool; Tomb Raider Chronicles uses the same change. Tightest memory of the seven |
| Greatest Arcade Hits 2 | its sound build; QB Club 2001 has the same one |
| Urban Chaos | its sound build; Spirit of Speed 1937 has the same one. Least free memory measured |

Urban Chaos lurched on 19 and 20 November with music off, so a lurch there is not a fault of the music. The other three
games still need one launch each before they count as working.

## 8. Not known

- How often a run is cut in a CE game. Steps 3 and 4 count it; if runs average under about 4 blocks, step 4 stops there.
- What holds the bus and costs the bytes.
- The size of SCI3 in the CE reader.
- The lowest free memory during play of any game.
