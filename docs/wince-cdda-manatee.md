<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music for games without DirectSound (25 Dec 2026)

**Status: built and checked on the host only. Console: not run.** Seven new CD music modules: Super Runabout (two
kernels), Resident Evil 2, Biohazard 2, Undercover A.D. 2025 Kei and Hundred Swords (two kernels). No accepted module
changes. Three faults of the first form, found by reading it, are [corrected](#corrections).

## Why these games had no CD music

K-UI's Windows CE player puts its music into a DirectSound buffer. These games play all their sound through Sega's own
sound driver, `MANATEE.DRV`, and never open DirectSound. Their kernels do not even contain `dsound.dll`, so there is
nothing for the player to put its music into.

| Game | Kernel | Driver on the disc | Free sound memory | Music tracks |
|---|---|---|---|---|
| Super Runabout (US, T-12509N); San Francisco Edition (JPN, T22102M) | `b4bb0c6a5ca3` | 2.01.02, 36,480 bytes, `fecdab296c8b` | 0x16000 to 0x17FFF | 19 |
| Super Runabout (JPN, T22101M) | `c5424ab1c12c` | the same | the same | 19 |
| Resident Evil 2 (US, T-1205N), both discs | `65807058c3fb` | 2.00.0b, 36,192 bytes, `3c76d1dc9177` | the same | 2 |
| Biohazard 2 (JPN, T1214M), both discs | `27f83ff9c9cf` | the same as Resident Evil 2 | the same | 2 |
| Undercover A.D. 2025 Kei (JPN, T39001M) | `de8965255018` | 1.01.40, 33,568 bytes, `64c38a8d253c` | 0x15000 to 0x17FFF | 1 |
| Hundred Swords (JPN, HDR-0124) | `b15c6fac7ad8` | 2.02.02, 36,704 bytes, `416cbb4f5624` | 0x16000 to 0x17FFF | 1 |
| Hundred Swords (JPN, HDR-0127) | `7a97c174199d` | the same | the same | 1 |

- The music tracks are the audio tracks of each `disc.gdi` without the warning track (track 2).
- The library's scope record lists Resident Evil 2 (PAL, T7004D 50) with the same kernel as the US discs, so the same
  module serves it. Its driver file was not seen here.
- `tools/manatee_read.py` ran every one of these driver files in its ARM model and passed. The free memory is the same
  that the native background reader uses with the same driver families (docs/cdda-background-test-86.md and later).
- Sega's sound library loads the driver, maps the sound chip and sends its data by the G2 DMA. It is part of the game's
  program, except in Hundred Swords, whose kernel has it in `mcrimiddlewarelibrary.dll`. The library turns its DMA
  channel's enable bit off at the end of every transfer: the same routine was found in every program of the table and in
  Hundred Swords' DLL. The output below needs this, because it never touches the bus while a channel is enabled.
- Super Runabout, Resident Evil 2 and Biohazard 2 have kernels of Bust-A-Move 4's group, Undercover one of Worms
  Armageddon's and Hundred Swords two of World Party's: the same `nk.exe`, `coredll.dll` and `wsegacd.dll` at other
  addresses. The groups' three tools check that and derive the records
  ([evidence](evidence/wince-cdda-manatee-kernels-2026-12-25.json)).

## The design

Everything up to the sound stays as it is: the hooks on the game's CD commands, the worker thread, the stream model and
the music by runs. Only the output is new.

- **The music's own ring** (277,440 bytes, 1.57 seconds) lies in the stream pool, in the place of the head cache. The game
  loses no memory. A track starts after five batches (1.07 seconds of sound); a track that was played before is read from
  the card again.
- **The ring in sound memory** is 8,128 frames a side, 184 ms (12,224 frames, 277 ms, in Undercover), as 4-bit ADPCM. The
  driver's records must prove that its two top channels are unused (62 and 63; 61 and 62 in Undercover). The worker codes
  the music and fills this ring at every visit: about 2% of the processor and up to 1% of the sound bus, by calculation.
- **The card goes first.** A read of the sound chip keeps the bus longer than a card byte lasts. The output therefore
  waits for the rest of a block that is coming in (two thirds of a millisecond at most, with interrupts off), and leaves
  a longer run of the card's alone while the ring still has 120 ms. It looks once a step, before the worker asks the card
  for its next run.
- **The clock** is the driver's own counter, with Windows CE's tick count as the witness.
- **The worker comes more often.** Windows CE's clock step is 25 ms. While the music plays the worker sleeps for one step
  at most, not two. No interrupt and no second thread is used.
- **Volume and sides** follow the sound chip's two CD inputs, which the game sets through its driver.
- **When the ring runs dry** (a visit came more than about 175 ms after the one before), the music goes on from the frame
  that was at the speaker. Nothing is lost for good. When the card could not keep up, the ring ends in silence and the
  music goes on once three quarters of a second are waiting.
- **When the game loads its driver again**, or uses one of the two channels, or loads data over the ring, the output stops
  storing at once and begins again when the driver's records allow it.
- **Every stop** (pause, stop, another track, the end, a fault) keys both channels off before anything else. If the sound
  bus is taken at that moment, the ring keeps being filled and the next visit stops it. The report at a game's end does
  the same, after it has noted its numbers.
- **Which process is the game** is read from `mapledev.dll` (the controller library): the games load it, and no system
  program or driver of these kernels does. Super Runabout's discs carry a second copy of it, which is accepted too.
- **Hundred Swords' two discs** run the play-history recorder that uses the stream pool as scratch before the game starts.
  Their modules carry the repair that Virtua Cop 2's module has (`KUI_CE_CDDA_BOOT2_SCRATCH`), each for its own IP.BIN.

Files: `src/loader/armada_ce_stream_manatee.c` (the output), `include/kui/armada_ce_manatee_bind.h` (the process and
`coredll.dll`), `src/loader/armada_ce_stream_player.c` (the worker).

**The switch.** `KUI_CE_CDDA_OUTPUT` is `dsound` or `manatee`. It is `manatee` for these seven kernels and refused for
every other; it needs `KUI_CE_CDDA_RUNS=1`. It is recorded in `reader-config` as `OUTPUT=manatee`, and
`tools/check_armada_ce_excerpt.py` refuses a build whose record, kernel and code disagree. That check also proves that no
DirectSound call is left and that no other part of the controller names the sound chip.

## Corrections

Build `0119c52c0d89` and the ones before it had three faults in the output. None was seen on a console.

1. **The sound chip was read beside the card's reception**, up to three times a step, twice right after the worker had
   asked for its next run. Test 86 measured about 3 µs for one such read, and the card sends a byte every 0.64 µs. Nearly
   every run of the music would have lost bytes and come again at half speed. Now none of 1,144 runs is cut in the
   worker's model (`ff10c7f4`).
2. **A ring left sounding.** When a game gives its two top stream ports back to the driver while the ring sounds, the
   driver's records no longer prove the channels. The output stopped looking after them, and the last 184 ms would have
   repeated. It now keys off a channel that still names the ring, and no other (`dc106a21`).
3. **Music under the report.** At a game's end the worker comes no more, and the ring repeated for as long as the report
   stood (`9dea104f`, `3745ff51`).

## The modules

The first form was build `1cde58447a8a`; the current files are in [the list of all
modules](wince-cdda-all-games-test.md#modules). With SCI3, the music by runs and reads into video memory (`KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1
KUI_CE_CDDA_VRAM_DMA=1 KUI_CE_CDDA_VRAM_READ=1`). The first form's files:

| Module | Game | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|---|
| `ce-cdda-b4bb0c6a5ca3.kui` | Super Runabout (US), San Francisco Edition (JPN) | 133,080 | `3c851c23` | `85fc9bb32a5fc34ffaa4e7add1a97a911c89b6737dffa30080afb159c5eb8468` |
| `ce-cdda-c5424ab1c12c.kui` | Super Runabout (JPN) | 133,080 | `9e388d95` | `fbe05c48d7cea13b450dcd71f5bbbe132c7265b00e4931693c2b751ce010ae5e` |
| `ce-cdda-65807058c3fb.kui` | Resident Evil 2 (US; PAL has the same kernel) | 133,080 | `9a8b6696` | `e1e088b8c6feba42af0107c97e7aa0470d86965ee5bfb00d649d7a828d64067d` |
| `ce-cdda-27f83ff9c9cf.kui` | Biohazard 2 (JPN) | 133,080 | `26c4d27f` | `23302fe81f7d56782af09c7b4928d1f456d1eb4e64e3a3cae86581bcc9f19343` |
| `ce-cdda-de8965255018.kui` | Undercover A.D. 2025 Kei (JPN) | 133,080 | `60e4fc35` | `ebdf9e1d6b9729202e7c822475d9913a1584d7185f0a5ff8bf9a9c11ff730ca2` |
| `ce-cdda-b15c6fac7ad8.kui` | Hundred Swords (JPN, HDR-0124) | 133,556 | `dda2c5ef` | `c6b02c0f24da4a8f9e3cf1c33c3847da97dd434eaaa6f07c64f8d7f44769d0bf` |
| `ce-cdda-7a97c174199d.kui` | Hundred Swords (JPN, HDR-0127) | 133,556 | `3f6f08b4` | `674e5fa2de13465b7892722544b48f4f95a8bb4cdb68f315b7dc8dbe1e7c7027` |

## What was checked

| Check | Result |
|---|---|
| `make test-wince-cdda-manatee`, the output on a model of the sound chip | PASS with the four driver builds, over 4.2 million frames each heard in place, with the card receiving beside it. Visits up to 160 ms (253 ms for 1.01.40) apart leave no gap. No store outside the ring and the two channels. Without the card's wait the longest stretch with interrupts off is 29 µs by the model's bus; by Test 86's 3 µs for one read it is about 0.2 ms |
| The same command, the whole worker between a loaded card and that model, on a 25 ms clock, for two kernel groups | PASS, 144 scenes each: a repeating track, late visits, track change, pause and resume, driver reload, three seconds without the card, stop, a track's end, forty commands in quick succession, a stop while the bus is taken, a fault, the report while the music plays. World Party's group was run once by hand with the same result |
| `make test-wince-cdda-bam4-group test-wince-cdda-worms-group test-wince-cdda-wwp-group` | PASS, 12, 8 and 28 kernels, with the new process search on authored kernel lists |
| `make test-armada-ce-stream test-worms-ce-stream test-wwp-ce-stream`, the DirectSound player from the changed shared files | PASS |
| `tools/check_armada_ce_excerpt.py` on each module, and `--self-test` | PASS, 529,450 checks |
| `build/test-wince-packaged-prepare` with each real kernel and its module, from this source and from the installed K-UI's | PASS, 904,353 to 908,077 checks each |
| The 24 accepted modules and the 44 of build `4273cae13c8c`, built again from this source | Byte-identical, 24 of 24 and 44 of 44 |

## Limits

- **184 ms is short, and whether it is enough is not known.** With the other games the console showed 56 to 73 ms between
  two visits on average (they slept for two clock steps, this worker sleeps for one). The longest single visit seen was
  173 ms, while a track was being loaded before it started. The longest gap while music plays was never measured. The
  report now shows it. If it shows dry rings, the next step is a copy of coded music in the pool that Windows CE's own
  25 ms timer interrupt feeds. Its table entry can be chained in the way the reader already chains two.
- The first start of a track takes a little over a second of card reading. The other modules start a repeated track from
  memory; these do not.
- If the game's process ended without a reset, the ring would repeat its last 184 ms until the next reset. The games known
  here leave by a reset.
- If a game keeps its own sound data in the free memory, the output sees its marks overwritten, stops and tries again, with
  a rest of a second after eight tries. No such data is known.
- The exact moments at which each game loads its driver, and which CD volume it sets, were not read from the programs.
- The process search reads at most 64 loaded modules, as the DirectSound one does. Hundred Swords has 44 DLLs in its
  kernel and more on the disc; how many it loads at once was not counted.
- Whether a game leaves the driver's two top channels alone is read from the driver's records while it runs. If a game
  takes them, the music waits until they are free. That was not checked in the games' code.

## Questions for the console

1. Super Runabout: does the music start in the menu and in a race, and does it follow pause, retry and a new track?
2. Are the game's own sounds complete while music plays?
3. A photo of the report's first page. Its row `DRIVER PHASE GAP EVENTS MORE` reads:
   - DRIVER: the driver's version word (`00020102` is 2.01.02), 0 if none was found.
   - PHASE: first digit 0 off, 1 waiting, 2 filling, 3 playing; second digit the driver family; the rest the key-ons.
   - GAP: left half the longest time between two visits in ms, right half the least number of frames that were ahead.
   - EVENTS, two digits each: dry rings, overwritten marks, channels taken by the game, keys found off.
   - MORE: left half the visits skipped for a sound DMA, then bus time-outs, then visits without a usable driver clock.
