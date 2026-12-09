<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Round H1: the console result (Heisei Mahjong J and Spec Ops US, 8 December 2026)

Status: **diagnosis, 8 December 2026. Documentation only: nothing was built
and nothing new was run on a console.** It reads the owner's first run of
the CD music reader `c542d3eebd59`
([spec](cdda-d1-spec-s-h1.md#3-fix-h1-round-h1-after-ss-console-result),
[delivery](cdda-h1-delivery.md)).

**How it was read:**
- Seven agents on the session model, with ultracode on:
  - three readers, one for each question: Spec Ops' ring, Spec Ops'
    silence, and Heisei's dry ring;
  - three verifiers, each trying to refute one reader;
  - one critic over all six.
- I then checked the main claims myself ([section 5](#5-how-it-was-read)).
- The strongest model (Fable) was not used: that needs the owner's
  go-ahead.

Evidence:
- `docs/evidence/cdda-h1/console-2026-12-08/`: the report file and the
  owner's words;
- `.../study/`: the findings, the scripts and the model logs. It holds no
  game bytes and no disassembly.

Tags:
- [console]: the owner's words and the report file;
- [code]: this repository's source;
- [program]: the games' and drivers' machine code, read privately on the
  computer;
- [model]: a run on a model (the ARM7 model of `tools/manatee_read.py`,
  or the dry-rings study's stream model);
- [record]: earlier docs;
- [inference] and [estimate].

## The result

The owner, 8 December 2026 [console]:
- "Alright so both games were playable - Mahjong the audio was pretty
  choppy. Spec Ops the music was completely absent, which I didn't notice
  until I adjusted the music volume and suddenly it popped in. That, too,
  was choppy. I noticed sound effects sometimes killed the music."
- "I wouldn't say this run failed, but it didn't *fully* succeed".

What came with it:
- **No reader page** [console].
- **The report file** (`STREAM.TXT`):
  - slot 005: Heisei Mahjong J (T2202M), reader `c542d3eebd59`;
  - slot 006: Spec Ops Omega Squad US (T41704N), reader `c542d3eebd59`;
  - slots 000 to 004 are earlier rounds' launches.
- **K-UI** `945f4e0a836c`, the installed one. The owner checks the
  Diagnostics first line before every run. AGENTS.md now records that
  check as the record of which K-UI ran, and the owner is no longer asked
  for a photo of it (commit `15a74bf3`).
- **Not sent:** the HEAP RESTARTS count. The README asked for it only if a
  page appeared.

## In short

- **H1 did its job.** Both games got past the second start of their heap
  and played, with no page [console].
  - Heisei used to stop in its first frame [record].
  - Spec Ops calls the routine at every movie [program].
  - The count that would show the routine ran is on the page only, so this
    part is [inference].
- **Spec Ops' music: AUDIO64's own command history overwrote the reader's
  guard word** [program, model, code].
  - The game's movie library fills all sound memory with one word, then
    loads AUDIO64 again.
  - The driver never sets its history index. Over that fill, it starts 4
    bytes off its 16-byte grid.
  - So every 128 driver commands, the history writes 0xFFFFFFFF and then 0
    at 0xD000. That is the first word of the reader's ring.
  - Each loss restarts the ring, which is the choppy music. The ninth in a
    play silences it.
  - **Corrected by the owner's answers ([section 7](#7-the-owners-answers-8-december-2026)):**
    the music that was absent from the start came back with the volume
    change, not with leaving the menu. That part is not this mechanism.
  - 61 losses, 56 restarts and the silence at the save fit this exactly
    [console].
- **The fix for Spec Ops (fix A, not built): start the AUDIO64 ring past
  the history.**
  - The history reaches at most 0xD00B.
  - This result proposed 0xD010. The written spec puts the ring at 0xD040,
    so that both planes stay on 32 bytes
    ([spec](cdda-fix-a-spec.md#why-0xd040-and-not-0xd010)). Built and
    delivered as `1d54e56020a9` ([delivery](cdda-fix-a-delivery.md)). On
    the console: 1 guard lost in 295 s against 61, the music clean
    ([result](cdda-fix-a-result.md)).
  - The compiled change is one constant.
  - It reaches every admitted AUDIO64 game.
- **Heisei's music: its ring ran dry 37 times in 71 s** [console].
  - Its card stream read blocks again 9.5 times a second, against at most
    0.67 for any MANATEE game since Test 101.
  - The likely holder of the bus is Heisei's own sound code [program]:
    every game tick it reads all 32 sound slots' status from sound memory,
    256 reads.
  - A model with such a burst after each heartbeat reproduces the counts
    [model]. But nothing on the console has measured where the cuts fall,
    and the model's fit is not unique.
  - **The next step is a measurement, not a fix.**
- **What is left to decide** is in [section 6](#6-what-can-be-done-the-owner-decides).

## 1. H1's own question

H1 spec 3.9 asked whether each game gets past the second start of its heap
with CD music On [record].

**Heisei Mahjong J:** yes [console]. It played a hand with music and
controls.
- Under D-1 it stopped in its first frame. The page showed FAULT 0x100,
  HEAP RESTARTS 0 and GAME PR `8C0101D6`, the return from the routine's
  first-frame call [record: [D-1 round](cdda-d1-round.md)].
- Under H1 it passed that call. So the routine's row was selected and the
  routine ran [inference].

**Spec Ops US:** yes [console]. It went into missions, with no page.
- [program] Its one call to the routine is at `8C02270E`, `jsr` to
  `8C024A56`. That call is in the game's movie function (`8C0225CE`), a few
  instructions before the movie library starts (`bsr 8C0221FE` at
  `8C022722`).
- So the routine runs at the intro movie and at the movie before each
  mission.
- The owner reached missions, so it ran at least once and passed
  [inference].

**Not measured:** HEAP RESTARTS. It is on the page only (A+B+X+Y+Start),
and the README asked for it only if a page appeared.

The music problems are not H1's, as far as the code shows [code]. Neither
touches the routine's path:
- Spec Ops' ring has been at 0xD000 since Test 93.
- Heisei's stream, card, output and player sources are byte-identical to
  `1d6ac3d0ead4`'s (Unreal round 3), the newest build whose stream counts
  were normal. The git blobs:
  - `toy_wire_stream.c` `fa2f60dd`;
  - `toy_wire_stream.h` `ea222e75`;
  - `toy_cdda_aux_card.inc` `34f0b180`;
  - `toy_cdda_output.c` `b9d71209`;
  - `toy_cdda_player.c` `2a6a0e92`.
- Between the two builds, `vmu_native_passive.c` changed only in fix S
  (`8e900dc4`) and in the row drop (`402fe7df`).
- No quiet MANATEE 2 game has run on `c542d3eebd59`, so a build effect on
  Heisei is not excluded by measurement
  ([section 3](#what-is-not-established)).

Neither game had played with CD music before this run:
- Heisei stopped in its first frame under D-1, and its launch on
  `1d6ac3d0ead4` saved no report.
- Spec Ops left only a launch record in the 4 December sweep
  [record: [Test 102](cdda-background-test-102.md)].

So there is no earlier baseline for either game's music.

## 2. Spec Ops: why the music was absent, choppy and cut

### The report [console]

Slot 006, `c542d3eebd59`, 238.3 s of music:
- **At the save:** silent, reason RING with detail GUARD, family AUDIO64
  (driver 1.90b, version word `00625A01`), ring at 0xD000 with 12,224
  frames a plane. O ST is `39553`: phase 3, why 5, rearms 9, detail 3.
- **The ring:** 61 rings lost to a guard; 56 begun again, none of them for
  a dry ring, the clock or a moved register; 53 key-ons.
- **Nothing else counted:** 0 underruns, 0 clock faults, 0 dropped keys,
  0 takes.
- **The game's CD requests:** 4 PLAY, 11 PAUSE, 7 RELEASE, generation 5,
  one play ended by a data read of the game's. The drive was playing track
  7 at the save.
- **Heartbeats:** 7,292 of 21,170 had no card visit, mostly looks of a
  silent play while the drive played. That is about 122 s at 60 a second.
- **The CD mixers as last read:** `0E0F` and `0E1F`, level 14.
- **The card stream was healthy:** 7.7% rebuilt, 205 blocks read again,
  0 dry rings.

### The writer: AUDIO64's own command history [program, model]

1. **The movie library fills sound memory.** [program]
   - Spec Ops plays Sofdec movies: `intro.sfd` at boot, and five mission
     movies (`antarctica`, `nkorea`, `pakistan`, `thailand`, `germany`).
   - At its start (`8C08C87C`) and finish (`8C08CA10`, called at
     `8C0227A0`), the movie library calls `8C0A17B0`. That routine holds
     the sound CPU in reset (`8C0A113C`) and fills all 2 MiB of sound
     memory with the word 0x44504D44 (helper `8C0AB5D4`; source word at
     `8C0D68AC`, never stored to).
2. **AUDIO64 is loaded over the fill.** [program]
   - After a movie the game loads AUDIO64 again: sound init `8C022EF8`,
     called at `8C020B24` and `8C020B42`.
   - The load writes only 0..0x5160 and 0x30040. So the driver's history
     index at 0xB40C, its command ring at 0xB200 and its notify byte at
     0xB400 keep the fill.
3. **The driver starts off its grid.** [program, model]
   - AUDIO64 1.90b.1 (SHA-256 `af8f9044…`) never sets its history index.
     The routine that would clear it (0x340) has no caller.
   - At start it takes the 32 filled ring entries. They are code 0x44 and
     do nothing.
   - The index ends at 0x744, 4 bytes off the 16-byte grid. It only ever
     moves by 16 (mod 0x800), so it stays off the grid.
4. **Every 128 commands, the history crosses into the ring.** [program, model]
   - For each command, the history writer stores a 16-byte record at
     0xC800 + index, then four 0xFFFFFFFF words after it (driver
     0x3A48-0x3AB0).
   - Off the grid, the end marker reaches 0xD000 once every 128 commands,
     and the next command's record then stores 0 there. That 0 is a copy
     of [0xB410], which only an uncalled routine adds to.
   - On the model, over the fill: 16 stores at 0xD000 in 1,000 commands
     (commands 11, 12, 139, 140, …), and none elsewhere in 0xD000..0xFFFF.
   - Over cleared memory, or over an on-grid fill (index 0x740): none.
   - Every command code over the fill, three parameter sets each: stores
     only at 0xD000, all by the history writer. Nothing anywhere in
     0xD010..0xFFFF. Two of code 0x9B's sets stopped early on a wild
     access; the parameters are made up, not the game's.
5. **How far it reaches.** [program, inference]
   - ARM7 word stores ignore address bits 0-1, so only index bits 2-3
     matter. The history reaches at most 0xD00B, and with Spec Ops' index
     (4 mod 16) only 0xD000..0xD003.
   - The model, which stores unaligned, reaches 0xD00E.
6. **Nothing else writes there while AUDIO64 runs.** [program]
   - The host writes the driver's status block only through its slot
     writer (`8C063790`), and no literal names 0xB40C or 0xB410.
   - The driver's DSP ring is at 0x10000 and up.
   - The game has no AICA DMA.
   - After a movie, AUDIO64 skips its own DSP ring set-up, because the
     fill makes it look done. The setting stays MANATEE 2's, which is at
     0x18000 or above: both of MANATEE 2's writers of it refuse a work area
     below 0x18000.

Why it never showed before [program, record]:
- Toy Commander (both builds) and Toy Racer, the AUDIO64 games measured
  so far, link no movie library and no fill. Their driver starts on the
  grid, and they lost no guard at 0xD000.
- Test 93's proof that 0xD000..0xFFFF is untouched started the driver over
  cleared memory only.

### How the reader takes it [code]

- `guards()` (`toy_cdda_output.c:728`) reads words 0 and 28 of the ring's
  first and last guard lines, single reads, at each look. With the ring at
  0xD000, that is 0xD000, 0xD01C, 0xFFE0 and 0xFFFC.
- A changed word is a lost ring. Losses 1 to 8 in a play restart the ring
  (`:1530`): key off, place, wipe and prime again at the same place, and key
  on at the next heartbeat.
- The ninth goes SILENT with reason RING and detail GUARD. It stays silent
  until the play ends: a PAUSE then RELEASE, a new PLAY, or a stop (the
  count resets at `:1476`).
- A volume change alone revives nothing.

### How it fits the owner's account

- **The counts** [console, code].
  - 61 losses = (56 − k) guard restarts + (5 + k) silences, with k ≤ 1. A
    restart for a broken fill is the only other kind, and it spends no
    rearm.
  - So at least 55 restarts came from lost guards, and 5 or 6 plays were
    silenced.
  - Silent heartbeats while the drive played add up to at least about
    117 s, about a third of the drive's playing time.
- **"Choppy"** [code, inference]. Each restart keys the music off, primes
  about 0.1 s, and keys on again. The player holds the drive during the
  prime, so it is a gap more than a skip.
- **"Completely absent"** [console, inference].
  - At least 8 placements were lost before their key-on: 53 key-ons
    against at least 61 primes.
  - If the game sends a burst of commands as a mission starts, about
    1,000 of them make 8 crossings. That is enough to silence a play
    before it is ever heard. The timing of the game's commands is not
    measured.
- **"Popped in" when the volume was adjusted** [program, code]. *Refuted
  by the owner's answer 4: see [section 7](#7-the-owners-answers-8-december-2026).
  The account as first written:*
  - The in-game pause menu sends PAUSE on entry, the volume at every
    step, and RELEASE on exit (or a re-PLAY of the saved range). PAUSE
    then RELEASE starts a new play with its losses at 0, so the music
    comes back when the menu is left.
  - The title-screen Options slider sends only the volume, and would not
    revive it.
  - The level also rose: Music Volume 50, the default, is mixer level 6,
    and the save read level 14 (volume 112-119) [model, console].
- **"Sound effects sometimes killed the music"** [inference].
  - The game's sounds are driver commands. More sounds means more
    commands, so the crossings come sooner.
  - A burst of losses keys the music off again and again, and a ninth
    silences it until the next pause-menu exit.
  - The rate: 61 losses in about 238 s of checked music need 16 to 34
    commands a second. The console has not measured it.
- **The requests** [program, inference].
  - Two session passes give 2 PAUSE and 2 PLAY each: the session's stop
    and the transition's stop; track 5 at the front end, then the
    mission's track.
  - Seven pause-menu visits add a PAUSE and a RELEASE each.
  - Together: exactly 4 PLAY, 11 PAUSE and 7 RELEASE.
- **Movies** [program, code].
  - The game pauses the CD before each movie (`8C020A52`, `8C020ACC`). The
    output stops with its place kept, and the first look after the movie
    finds the fill at the guard.
  - That costs one loss per movie. It stays after fix A, because the fill
    covers every place.

### The other account: a low saved Music Volume

The idea: AUDIO64's start writes 0 to both CD mixers [model]. If the saved
Music Volume were below 8, the music would play at level 0 after every
start, with nothing in the report to show it.

Against it [program, console]:
- the game sends its Music Volume after every AUDIO64 start and before
  every PLAY;
- the save read level 14;
- no earlier AUDIO64 report ever read 0.

The report keeps only the last mixer reading, so this account is not
excluded for the start of the session. Fix A would not change it. Four
questions to the owner settle it ([section 6](#6-what-can-be-done-the-owner-decides)).

### Ruled out [console, code, program]

- **The game taking channels 62/63:** TK 0 and RT 0, and the reason at
  the save is RING, not TAKE.
- **The card stream starving the ring:** 0 underruns, 0 dry rings.
- **Clock faults, dropped keys, a STOP, a track end:** each 0.
- **The reader's own fill or wipe:** its stores reach only the placed ring
  and its two channels. Toy Commander at the same place lost none.
- **Other writers while AUDIO64 runs:** G2 DMA by the game (0 heartbeats
  skipped for one), AICA DMA (no literal), the DSP ring, and the host's
  uploads, which all go to 0..0x5160, 0xB200..0xB3FF or the heap from
  0x30040.
- **Route C**, an agent's claim that a mission in the same theatre sends
  no PLAY: refuted. Every session pass plays track 5 at the front end
  before the mission's track.

### Fix A: start the ring 16 bytes later (not built)

**The written spec changes the place** ([spec](cdda-fix-a-spec.md), 8
December): 0xD040, not 0xD010, with 12,160 frames a plane. At 0xD010 the
two planes would start on 16 and 8 bytes; every ADPCM ring so far has had
both on 32. The figures below are for 0xD010, as first proposed.

- **The compiled change:** `SPARE_AUDIO64` from 0xd000 to 0xd010
  (`toy_cdda_output.c:267`).
  - `place()` (`:759`) sizes the ring from it: 0x10000 − 0xD010 = 12,272
    bytes, less 64 of guards. That gives two planes of 6,104 bytes,
    12,208 frames a plane (16 fewer, 0.36 ms).
  - Guard lines at 0xD010 and 0xFFE0.
  - No growth in code is expected [inference]; a linked size check must
    confirm it against the 8 bytes left.
- **What changes with it:**
  - comments at `toy_cdda_output.c:106-108`, `:261-266` and `:762`, and
    `toy_suite_report_save.inc:316`;
  - the decoder's place table (`tools/toy_cdda_report.py:34`), which
    should take the place from the reported frames (12,224 or 12,208), so
    that older reports still decode;
  - eight host-test files tied to 0xD000 or 12,224:
    - `tests/test_toy_cdda_output_audio64.py`, `_audio64_pitch.py`,
      `_audio64_take.py`;
    - `test_toy_cdda_output_mutations.py`;
    - `test_toy_cdda_report.py`;
    - `test_toy_cdda_output.c`, `test_toy_cdda_report_slots.c`,
      `test_toy_cdda_output_audio64.c`.
- **Reach:** every admitted AUDIO64 game.
  - The 18 standalone builds share the history's layout [record:
    `docs/evidence/cdda-background-test-95/study/driver.md`]; only
    Spec Ops' build was read this time.
  - The MIDI/DA hybrids are refused.
- **Prediction for the console:**
  - no RING_GUARD silence;
  - rearms 0 or 1 at the save;
  - LOST about one per mission start, not 61;
  - the music otherwise continuous;
  - but the music may still be missing until the volume is changed. Fix A
    does not touch that ([section 7](#7-the-owners-answers-8-december-2026)).

  If losses still come at a steady rate, the history account is wrong or
  incomplete. The run itself tests the mechanism, so no diagnostic round
  is needed first.
- **Preservation:** Toy Commander PAL against its Tests 101-105 baseline.

### Other options, and why not now

- **Put the driver's index back on the grid.**
  - It breaks the reader's rule of never writing driver memory.
  - It races the sound CPU's update of the index.
  - It would have to run at every placement, since the reader keeps the
    family across the game's reloads.
- **Count a history-shaped loss as no loss.** It can hide a real
  overwrite, and the guard stays shared with the driver.
- **A ring above the game's heap limit (0x1F4000).**
  - It needs a proof for each program.
  - It is title-specific.
  - Only part of the AUDIO64 programs have that limit.
- **A diagnostic first** (the failing guard word, the index). There is no
  room for it, and fix A's run answers the same question.
- **Place afresh after a driver stop.** That would remove the one loss
  per movie, but it is a separate change in every family and wipes the
  ring after every pause.
- **Superseded:** one agent proposed reserving room in the game's
  allocator, spending no rearm on late losses, and a route C remedy. All
  three rest on the refuted claim that something other than the driver
  writes there.

## 3. Heisei: why the music was choppy

### The report [console]

Slot 005, `c542d3eebd59`, 71.3 s of music in 4,549 heartbeats (about 75.8 s):
- **The output:** family MANATEE 2 (driver 2.02.07), ring at 0x16000,
  8,128 frames a plane (184 ms). It was playing at the save. The CD
  mixers read `0D1F`/`0D0F`.
- **Restarts:** 37 rings run dry, 31.2 a minute of music. All 37
  restarts were for a dry ring: no clock fault, no guard lost, no key
  dropped. Rearms 0.
- **The card stream:**
  - 4,043 overruns inside a run;
  - 723 blocks read again (720 for lost bytes the CRC16 cannot mend);
  - 1,061 runs not started for want of room;
  - 2,021 of 23,818 blocks rebuilt (8.5%).
- **The same per wall second:** 9.5 re-reads, 53.3 overruns (0.89 a
  heartbeat) and 14.0 full-ring stops.
- **Timing:** 3.38 card visits a heartbeat; the longest heartbeat 2.94 ms.
- **The timer and the disc:** 1,570 streams began with the game's spare
  timer and none without. No stream ended for a read of the game's.

### Against the earlier runs [record]

- **MANATEE runs since Test 101 (Tests 102-105):**
  - eight MANATEE 2 titles, on the same 8,128-frame ring: 0.18 to 0.51
    re-reads a second and no dry ring;
  - JAH-MONG (T-43401M): 0.26 re-reads, 1.0 overrun and 21.8 full-ring
    stops a second over 78 s;
  - MANATEE 1: the most was 0.67 re-reads a second (T-17713N).
- **Toy Commander PAL (AUDIO64):**
  - without the wait (Test 100): 7.3-7.6 re-reads and 53-54 overruns a
    second, 5.4-9.7 dry rings a minute;
  - with it (Test 101): 3.5-3.7 re-reads and 23-24 overruns.
- **Heisei:** 9.5 re-reads a second, 14 times the highest MANATEE rate
  since Test 101. It is cut as often as Toy Commander was before the wait,
  and the wait does not help it.
- **KOF Dream Match (MANATEE 1)** ran at about 10 re-reads a second in
  Tests 89-92 with no dry ring. So the count alone does not empty a ring;
  re-reads in rows do.

### What holds the bus [program]

- **The sweep.** Every game tick, Heisei's sound code (`8C0162B4`, from
  the tick's call `8C015FEC`) runs `8C0E6734` for all 32 slots of its
  sound table (`8C362BC4`, 44 bytes a slot). It does so whether or not a
  sound plays, for the whole session.
- **Each status call** reads sound memory 8 times through `8C1071C4`. Each
  read:
  - suspends the four G2 DMA channels;
  - polls the G2 FIFO empty;
  - masks interrupts when a library flag is set.
- **Per tick:** that is 256 sound-memory reads. A sound start's search for
  a free slot (`8C016480`) can add 256 more.
- **A sound-chip read holds the bus** [record: [dry-rings study](cdda-dry-rings-study.md)].
  A hold longer than one SCI byte (0.64 µs) while a run is receiving
  loses a byte.
- **Interrupts are not the issue** [code]. Reception runs on DMA, so the
  conditional interrupt mask only delays the stream's service, not the
  bytes.
- **The quiet MANATEE 2 games** JAH-MONG and Mr. Driller carry the same
  status routine. Each calls it from one site only: a free-slot search
  that stops at the first free slot, or a walk over live sounds. Neither
  sweeps 32 slots every tick.

### How it empties the ring [code, model]

1. **After a lost byte, the reader waits.** Under Test 101 it waits 2,048
   TMU ticks, 2.62 ms (`toy_wire_stream.h:43`), and then resumes.
2. **Lost bytes decide the block.**
   - A block with one lost byte is rebuilt from its CRC16.
   - With two lost bytes the block is read again. The halt drops every
     block the stream had ready (`toy_cdda_aux_card.inc:92-98`).
   - A seek and a programmed block (about 1.23 ms) follow.
   - A new run starts only with 8,192 bytes of room.
3. **A burst that outlasts the wait hurts.** The resumed run is cut again
   inside the same block, and rows of these leave the card's supply
   behind the music.
4. **The ring is small.** It holds 177 ms ahead of the chip. When the
   lead falls below the margin, the output restarts the ring (`:1811-1815`),
   spending no rearm.
5. **The gaps** are about 0.1 s each, roughly every 2 s [estimate: 105 to
   130 ms each].

The model fit (`study/heisei-model/fit3.txt`) [model]:
- **The load:** a train of 256 reads 6 µs apart, starting 0.5 to 1.5 ms
  after each heartbeat, run on by 256 more reads in 45% of frames. A start
  1.5 to 2.5 ms after it fits less well.
- **The result:** 52.7 cuts and 9.2 re-reads a second, 8.8% rebuilt, and
  35 dry rings a minute. The console had 31.
- **Placement matters:**
  - trains that end inside the wait give no dry ring;
  - so do trains 5 ms or more after the heartbeat;
  - at 3 ms, about 2 a minute remain.
- **The ring size only scales it:** the same load on 224 ms and 270 ms
  leads still runs dry 23 and 14 times a minute.

### Ruled out [console, record]

- **Missing heartbeats:** none skipped, 42 without a visit.
- **The game's own disc reads:** no stream ended for one.
- **The time budget:** the longest heartbeat was 2.94 ms.
- **The clock:** no clock restart.
- **Test 104's timer not running:** 1,570 streams had it.
- **Driver 2.02.07:** the same facts as 2.00.09 and JAH-MONG's 2.02.05.
- **MANATEE 2 in general, or the small ring alone:** eight titles ran
  clean on it.

### What is not established

- How long one read through `8C1071C4` holds the bus on the console.
- Where the sweep falls behind K-UI's heartbeat. The frame wait polls the
  end of rendering, not vblank, and two calls run between it and the
  sweep.
- The tick rate in a hand. The tick takes a vblank count, clamped to 6.
- What supplies the run-on in 45% of frames:
  - a sound start's search;
  - other users of the routine (12 call sites in all);
  - the vblank sound server (`8C0E6F4C`);
  - slower reads.

  The fit is not unique: 10 µs reads with 32 more in 45% of frames fit as
  well (34.8 a minute).
- Whether interrupts are masked during play: the flag is not read.
- How often JAH-MONG's and Mr. Driller's status calls run, and what one
  read costs in those games.
- Whether H1's build changed anything. No quiet MANATEE 2 game ran on it.

### Options (model only; none is ready to build)

| Option | In the model, at Heisei's load | Against it |
|---|---|---|
| Keep the whole blocks behind a bad one; read only that block again | 0 dry rings | The model hands kept blocks on too freely, so it is optimistic. It changes the most delicate path in every family. Medium-high cost |
| A 4,096-tick wait (5.24 ms), or a wait that grows | 0 dry rings | Works only if the bursts end within it, which is not measured. It changes Toy Commander's accepted Test 101 behaviour |
| A larger MANATEE 2 ring | 23 or 14 a minute, not 0 | Title-specific; the driver's spare memory is already full |
| No run in a window after each heartbeat | 0 dry rings | Assumes a tick locked to the heartbeat, which the program does not show |

### The next step: measure where the cuts fall

The cheapest step that tells these apart is a diagnostic run [inference].
It would record, for each cut:
- the TMU ticks since the heartbeat;
- the gap to the next cut in the same block.

It needs:
- a room trade: the worker has 8 bytes of code and 32 of data left, so a
  report row must go to free room;
- one build and one console run;
- Heisei and Toy Commander PAL with the same options, and a few minutes of
  a quiet MANATEE 2 game (Mr. Driller T1402N or JAH-MONG) as a control.

It should not go in the same build as fix A.

## 4. What this corrects

- **The decoder's labels** (`tools/toy_cdda_report.py`):
  - "keys dropped in the play N" prints the play's rearms (`O.rearms`).
    Any lost ring, dropped key, moved register or clock fault raises it,
    not only dropped keys.
  - "ADPCM in a place of the table's" in slot 006 only means the ring had
    just been lost (a loss clears `O.spare`). The ring was in the driver's
    spare memory.
- **What spends rearms** [code]:
  - a lost ring (`:1530`);
  - dropped keys (`:1677`, `:1679`);
  - moved registers (`:1741`);
  - the clock (`:1794`).
  
  Only a dry ring (`:1811-1815`) spends none. One agent said only clock
  faults do.
- **Test 93's proof** that AUDIO64 never writes 0xD000..0xFFFF holds over
  cleared memory only. The reader's comments at `toy_cdda_output.c:106-108`
  and `:261-266` say the history ends at 0xCFFF. Over a fill it reaches
  0xD00B. Fix A should change the comments with the constant.
- **The scratch history table** (`study/history/`) labels MANATEE 2 as
  `MANATEE` and MANATEE 1 as `-`. One agent read that as "JAH-MONG is the
  only MANATEE 2 game measured". There were eight.
- **The specops-silence agent's writer claim** ("the driver never writes
  there") rested on Test 93's cleared-memory premise. It is refuted, with
  its route C and its fixes 1 to 3.
- **Citations:**
  - the wait constant is at `toy_wire_stream.h:43`, not 41;
  - `placed`/`spare` are cleared at `toy_cdda_output.c:1535`/`1537`.
- **Estimates given as bounds:**
  - "at most 122 ms" a dry gap is an estimate, about 105-130 ms;
  - "115-121 s" of silent Spec Ops play is a lower bound of about 117 s.

## 5. How it was read

**The agents** [record: `study/findings/`]:
- three readers;
- three verifiers, each trying to refute one reader;
- one critic, which closed the verifiers' open holes:
  - no host path writes the index;
  - every command code over the fill;
  - MANATEE 2's DSP ring;
  - JAH-MONG's and Mr. Driller's status sites.

All seven ran on the session model.

**Checked myself:**
- AUDIO64's history writer (0x3A48-0x3AB0), read in the driver.
- The fill chain in Spec Ops' program: the movie function, the library's
  start and finish, the reset and fill routine, and the reload of AUDIO64.
- The driver model: cleared memory, the fill and an on-grid fill, 1,000
  commands each, and the critic's run over every code
  (`study/audio64-history/`).
- `place()`'s arithmetic at 0xD010, and the reader's rearm sites.
- The source diff between `1d6ac3d0ead4` and `c542d3eebd59`.
- Heisei's sweep loop (`8C0162E4`-`8C016362`) and its status calls.
- Spec Ops' routine call inside the movie function (section 1).

**Contradictions resolved:** the writer, which guard failed, what spends
rearms, the MANATEE 2 comparison base, route C and the bounds above. The
critic's list is in `study/findings/critic.json`.

## 6. What can be done (the owner decides)

1. **Four questions about Spec Ops' volume** (no build). Answered the same
   day ([section 7](#7-the-owners-answers-8-december-2026)):
   1. Did you change the volume in the in-game pause menu or in the title
      Options?
   2. Did the music come back while you moved the slider, or when you
      left the menu?
   3. Had you lowered Spec Ops' Music Volume before? It is saved with the
      options; the default is 50.
   4. Next run: does leaving the pause menu without touching the volume
      bring the music back?
2. **Fix A for Spec Ops** ([section 2](#fix-a-start-the-ring-16-bytes-later-not-built);
   written spec: [cdda-fix-a-spec.md](cdda-fix-a-spec.md), ring at 0xD040;
   delivered as `1d54e56020a9`: [cdda-fix-a-delivery.md](cdda-fix-a-delivery.md);
   on the console, Spec Ops' music plays through:
   [cdda-fix-a-result.md](cdda-fix-a-result.md)).
   - One behaviour change: one constant compiled, with the decoder,
     comments and tests.
   - One console run: Spec Ops US through two mission starts, and Toy
     Commander PAL.
3. **The decoder's labels** (tool only, no console effect). A commit of
   its own beside fix A, since fix A changes the decoder anyway.
4. **Heisei's cut-phase diagnostic** ([section 3](#the-next-step-measure-where-the-cuts-fall)).
   - Its design is a study where a wrong conclusion costs console rounds.
   - After it: one build and one run, separate from fix A.
5. **A read-only sweep** of the 426 programs for AUDIO64 programs that
   also link the movie library's fill.
   - Minutes of compute.
   - It sizes the problem and names console candidates.
   - It shows whether Toy Commander alone is enough as a control.
   - Not needed for fix A, which covers them all.

### Model and effort for each step

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| 1. The four questions | — | — | — |
| 2. Fix A: spec and build | session model | high | off |
| 2. Fix A: package and record | session model | medium | off |
| 2. Reading fix A's result, if as predicted | session model | medium | off |
| 2. Diagnosing fix A's result, if not | the strongest model (Fable), only with the owner's go-ahead | max | off |
| 3. Decoder labels | session model | medium | off |
| 4. Heisei diagnostic: design | the strongest model (Fable), on the owner's Fable usage, only with the owner's go-ahead; otherwise the session model | max | off |
| 4. Heisei diagnostic: build, package | session model | high, then medium | off |
| 5. The sweep | session model | low | off |

## 7. The owner's answers (8 December 2026)

The owner [console]:
1. "I changed the volume in the in-game pause menu"
2. "The music came back when I left the menu"
3. "Never lowered the music volume. It starts at 38 i think and I raised
   it to 80"
4. "It does not. I exited the menu accidentally before and nothing
   changed."

What they change:
- **Answer 4 refutes section 2's account of "popped in".**
  - A play silenced by its ninth lost guard comes back at any menu exit
    [code]. An exit that did not change the volume brought nothing back
    [console].
  - So the music that was absent at that time was not silenced by lost
    guards, or not only. The volume change itself brought it back
    [inference].
  - Answer 2 fits: the new volume is sent at each step while the CD is
    paused, and the music is heard when the menu is left [program].
- **This points to the CD mixers sitting at 0 (or very low) after an
  AUDIO64 start, until the game sends a new volume** [inference].
  - AUDIO64's start writes 0 to both mixers [model].
  - The study read that the game sends its Music Volume after every
    AUDIO64 start and before every PLAY ([program], the specops-silence
    agent's F11). On the console that send does not seem to raise the
    level.
  - Not established why. Two candidates:
    - the library skips a volume equal to the last one it sent;
    - the send comes before the driver's start clears the mixers.
- **Answer 3 rules out a low saved volume.** The screen read about 38 at
  first and 80 after. The study read a default of 50, mixer level =
  volume >> 3, and the save's level 14 (volume 112 to 119). The screen's
  numbers do not match those directly. Either the screen uses another
  scale than the value sent, or the study's reading of the default is
  wrong. Not established.
- **Unchanged:**
  - the 61 lost guards, the 56 restarts and the silence at the save
    [console];
  - the history spill that causes them [program, model];
  - the choppiness and the effects cutting the music.

  Fix A still applies to those.
- **Not shown by the report:** it keeps only the last mixer reading, so
  how long the level sat at 0 cannot be read from it.

**Answered by the owner, 9 December 2026, after fix A's run** [console]:
"It appears the music was playing the entire time, it just sets super low
by default. I think Spec Ops is okay". The music was not missing, only
quiet at the game's default volume; this section's mixers-at-0 account is
not needed. The reading below is dropped
([fix A's result](cdda-fix-a-result.md)).

**Was next (dropped):** a read-only reading of the game's volume path at an
AUDIO64 start:
- `acCdSetVolume` and its callers;
- any record of the last level sent;
- the order of the send against the driver's start;
- the screen's scale.

It decides whether Spec Ops needs a second fix, and what fix A's run should
show.

## Not measured

- **H1's count:** whether the routine ran is [inference] for both games.
- **Spec Ops on the console:**
  - which guard word failed and what it held;
  - the history index;
  - the game's command rate.
- **Whether and how long the CD mixers sat at 0,** and why the game's
  volume send after an AUDIO64 start did not raise them (section 7).
- **Heisei:**
  - the bus hold per read;
  - the sweep's phase;
  - the tick rate;
  - what supplies the run-on;
  - every fix option's effect, which is model-only.
- **A quiet MANATEE 2 game on `c542d3eebd59`.**
- **How many AUDIO64 programs link the movie library's fill.** The sweep
  was not run, by the owner's rule to ask first.
- **The other 17 AUDIO64 builds' history writers.** Their shared layout
  is from the record; only Spec Ops' build was read.

## Related

- [cdda-h1-delivery.md](cdda-h1-delivery.md): the round.
- [cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md): H1's spec.
- [cdda-dry-rings-study.md](cdda-dry-rings-study.md): the card stream's
  cuts and Test 101's wait.
- [cdda-background-test-93.md](cdda-background-test-93.md): AUDIO64 in the
  reader.
- [cdda-coverage-plan.md](cdda-coverage-plan.md): where each game stands.
- [cdda-h2-spec.md](cdda-h2-spec.md): H2, which waited for this result.
