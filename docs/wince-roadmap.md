# WinCE roadmap: boot, CD music and VMU for every WinCE game (17 Nov 2026)

The goal is one maintained K-UI that boots every Windows CE game in the
owner's library (127 images, 94 kernels) with CD music and a virtual VMU.
[The scope](wince-universal-scope.md) holds the evidence and the unit counts.
This page orders that work as a dependency graph and names what the data
session ([data probe](wince-data-probe.md)) answers. It changes no plan in the
scope; it adds the order and the prerequisites.

## Rules that shape the order

- **One behaviour change per step**, each with its own console comparison
  against a named baseline (GUI, module path, build, payload CRC). Data steps
  (D) change no game behaviour.
- **Gate G0.** Nothing that changes game behaviour stacks before GUI
  `069d612cadea`'s four console tests and the pending `7b216f2e1136` reports
  (BAM4, WWP, both Armada modules) are in.
- **Accepted bytes stay:** `ce-boot` `7b216f2e1136`, the CD music set
  `1ba2fa7e7040` (`ce-cdda-*` and `ce-armada-all-on`, accepted 21 Nov 2026 in
  place of `7b216f2e1136`), the Smash set, the native `f8807cb16561` cohort.
- **Separate requirements:** VMU-only, CD-music-only and combined modules are
  separate steps, and so are physical and virtual cards.

## Gates and data

| ID | Step | Depends on | Status |
|---|---|---|---|
| D1 | **Data session.** The owner swaps in the probe `ce-boot.kui` and runs as many WinCE games as possible with CD music Off, ending each with A+B+X+Y+Start. One file, `KUI/WCEDATA/WCEDATA.BIN`, collects a slot per launch. | nothing | done 19 Nov 2026: 17 games ([session 1](wince-data-session-1.md)) |
| D2 | **Mine the data.** `tools/wce_probe_data.py` and `tools/wce_probe_mine.py` turn the file into a per-game table: boot, disc use, CD audio commands, ports and saves, modules and DirectSound attachment, memory. Results go into the scope evidence. | D1 | done for session 1 (miner corrected: 8-bit CE names, no false saves or low-water mark) |
| D3 | **Timing session.** The probe with a request ring (`KUI_WCE_PROBE=2`, [data probe](wince-data-probe.md)): the latest 190 reads' begin and end to TMU0's tick and the reader's own time, for the movie freezes (Resident Evil 2, Sno-Cross, Super Producers), Maximum Pool's lag, Urban Chaos's lurches and Wild Metal's load. | D2 | done 20 Nov 2026: 8 launches ([timing session 1](wince-timing-session-1.md)) |
| D4 | **Shorter slow window.** The timing build with the 6.25 MHz window after an overrun cut from 64 receptions to 16 (`KUI_CE_SLOW_WINDOW=16`), for the reader-limited streams the timing session found (Super Producers, Maximum Pool, RE2's catch-ups). One change, compared with D3's rings. | D3 | done 21 Nov 2026: Super Producers fixed, reads 12-17% faster, no read slower ([results](wince-slow-window-test.md)); the everyday candidate's Armada launches ran `ce-probe.kui`, not the candidate (Armada's legacy module takes CD music Off when installed), so 16 has no Armada result |
| D5 | **Adaptive slow window.** The timing build with a window that starts at 16 receptions and doubles, up to 64, while overruns recur within 8 receptions of its end (`KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2`), for Armada's intro echo under the 16-reception window ([record](wince-adaptive-window-test.md)). One change, compared with D3's and D4's rings. | D4 | done 21 Nov 2026: Armada on the generic reader for the first time (with `ce-probe.kui` aside), at most a trace of echo and gameplay "great"; Super Producers and RE2 ran near 16, Super Runabout near 64; Maximum Pool still read-limited ([results](wince-adaptive-window-test.md#result-21-nov-2026)); everyday candidate `91b0540103f0` (with the PVR pieces) delivered |
| D6 | **The RAM pool alone.** The adaptive timing build with 64 KiB taken below CE's RAM end on every kernel whose ROM header has CE's layout (`KUI_WCE_PROBE=2 KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2 KUI_CE_POOL_KIB=64`), unused: whether any game minds 64 KiB less, and the reads unchanged from D5 ([design](wince-unified-runtime.md), [tests](wince-pool-readahead-test.md)). | D5 | done 21 Nov 2026: 7 launches on 7 kernels (CE 2 and CE 3, one not surveyed before); reserved on all, untouched by CE, reads unchanged ([result](wince-pool-readahead-test.md#result-of-test-1-21-nov-2026)) |
| D7 | **Read-ahead.** The candidate `91b0540103f0`'s reader with the pool and read-ahead (`KUI_CE_POOL_KIB=64 KUI_CE_READAHEAD=1`): after two sequential reads the card streams into the pool while no request is active, for the read-limited streams (Maximum Pool, Armada's intro, Worms' intro, Super Producers, RE2). Owner's report, no timings (the probe has no room for it). | D6 | done 21 Nov 2026: Maximum Pool and RE2 the same, Super Producers about the same; not adopted, stays off by default ([result](wince-pool-readahead-test.md#result-of-test-2-21-nov-2026)) |
| D8 | **Performance study.** Why Windows CE games lose bytes and run worse than regular ones, and which design to build ([study](wince-performance-study.md)). | D3 to D7 | done 29 Dec 2026, on paper only |
| D9 | **Measuring run**: today's `ce-boot.kui` with counters for idle time, pictures per second and what runs at each lost byte ([record](wince-measuring-run.md)). Then the regular games' card stream in `ce-boot.kui`. | D8 | done 29 Dec 2026 ([results](evidence/wince-measuring-run/console-results.md)): Maximum Pool's movies are short of processor time, the reader takes 16.5% of it, and the sound driver's reads lose the bytes. Next, by [the spec](wince-card-stream-spec.md): a faster block check ([built](evidence/wince-fast-check-run/README.md), console-run: a third less processor time, no visible difference). The card stream is on hold. A [test that played one game's movies from RAM](wince-ram-movie-test.md) crashed and was dropped: the owner wants no per-game fixes |
| G0 | **Thursday's console tests:** GUI `069d612cadea` (four tests) and the `7b216f2e1136` reports. Restore the accepted `ce-boot.kui` first. | D1 finished (the probe is swapped out) | ready |
| B2 | **CHD to GDI import** for the PAL and JPN CHD images (43 images, 19 kernels exist only as CHD). Owner-side, on a PC. | nothing | no longer needed for the checks: all 43 were read from the CHDs on 1 Jan 2027 and pass the launch check ([record](wince-pal-jpn-discs.md)). A GDI is needed only for the games of a console test, [three of them](wince-pal-jpn-discs.md#console-test-which-games-to-convert-to-gdi) |

## Shared foundations (each one change)

| ID | Step | Depends on | Unlocks |
|---|---|---|---|
| F0 | Repository recipe matches the installed `ce-boot.kui`: 96 slots with the `KUICEM01` record, staged as `ce-boot.kui` (the repository still stages a 64-slot module as `ce-probe.kui`). Build hygiene; installed bytes unchanged. | nothing | full packages that admit NC2 |
| F1 | GUI: a WinCE VMU-only route, per-game cards, launch timing for CD-music-Off launches (`last-launch-a/b.txt` already names the module path, build and CRC), and the complete extent map for card preparation. | G0 | every VMU step |
| F2 | Per-kernel placement records (stage ROM placements, the helper's owner profile, interrupt words) instead of Armada's compile-time constants. | D2 (which kernels to cover first) | every VMU and CD music step on a new kernel |
| F3 | VMU-only layout that fits with the steady poll, and the two console-proven reader fixes in the VMU-only recipe. | G0 | S1 and every later VMU-only module |
| F4 | WinCE map larger than 64 slots in the VMU and CD music readers and their stage admission. CD music: done on the host 25 Dec 2026 (`KUI_CE_CDDA_MAP_SLOTS=96` and K-UI's reading of the module's record), console not run ([record](wince-cdda-four-us-games-test.md)) | G0 | NC2 US/PAL VMU and CD music |
| F5 | Memory layout measured from RAM end: CE2 (RAM end 0x8cef0000) and the 9 kernels with other ends. | D2 (heap room) | S16, S18 |
| F6 | Relocated `maple.dll` text bridge on the standalone stage (as Swirl's helper does), and a pool plan with 32 KiB for it. | S1 | S17, WWP x family 2 |
| F7 | Optional: one CD music module per sound group carrying several exact-kernel records, instead of one module per kernel. S4 keeps one module per kernel: the pinned startup bodies embed each kernel's addresses as literal words, and the GUI finds a kernel's module by its SHA-256 with no table to update. | S3 or S4 | fewer modules for S3, S4, S11 |
| F8 | One RAM pool for every WinCE service, found by the ROM header's structure instead of one exact header per kernel (`include/kui/ce_ram_pool.h`; 19 surveyed kernels, three RAM ends). Built for the generic module (`c6745ab2`); the CD music and VMU parts move into it one module per change ([design](wince-unified-runtime.md)). | D6 | F5, S18v, S18c without per-kernel pool records |

## Boot (generic reader)

| ID | Step | Depends on | Unlocks (images) | Console test |
|---|---|---|---|---|
| B0 | Boot evidence on the generic reader for CD-driver lines 1, 3, 5 and 6, which have no generic-route result. | D1, D2 | lines 1, 3, 5, 6 (scope step 0) | done in session 1: every line reached a running game (line 3's KISS then stopped, B3) |
| B1 | Reader fix for any refused command the data shows a game issuing (command 26 open tray is the known one; a refused command stops the reader). | D2 | per finding | none seen in session 1 |
| B3 | DMA stream pieces into PVR video memory ([record](wince-vram-stream.md)): KISS Psycho Circus and Virtua Cop 2 stopped on them. The generic module takes them since test build `a660354d804c` (delivered 20 Nov 2026). Virtua Cop 2's CD music module takes them since test build `949be40865cf` (delivered 22 Nov 2026), after a space audit, with the all-on reader's 1 KiB stack ([record](wince-cdda-bam4-group-test.md#test-build-949be40865cf-virtua-cop-2-stream-pieces-into-video-memory)). The other CD music modules keep the refusal. | D2 | KISS, Virtua Cop 2 (CD music Off); Virtua Cop 2 (CD music On) | CD music Off: passed 20 Nov 2026, both get past where they stopped (owner). CD music On: Virtua Cop 2 passed 22 Nov 2026, runs perfectly (owner) |
| B4 | SCI3 in the generic reader (`KUI_CE_SCI3=1`, [record](wince-loader-sci3.md)): a block that lost a byte is fetched again, not continued. The launch of every GDI image was audited on a PC with it and with the delivered module ([audit](wince-boot-audit.md)): 84 of 84 discs pass and no game sends a refused command. | SCI3 in the CD music reader (passed 24 Dec 2026) | every image, CD music Off | built (`166d782cb06c`), not run yet: Sega Rally 2 (US) first |

## Virtual VMU (one family or helper per step)

| ID | Step | Depends on | Unlocks | Console test |
|---|---|---|---|---|
| S1 | Family 7 VMU-only route on Wild Metal's kernel | F1, F2, F3, D2 (slot Wild Metal opens) | 2 | Wild Metal US, VMU On: save, power off, cold boot, load; intro and FMV |
| S2 | Admit HK Lovely Fruit Park, then Biohazard 2 VP (one kernel per change) | S1 | 3 | each: save, power cycle, load |
| S5 | Family 2 profile | S1, D2 (slot, saves) | 17 | Railroad Tycoon II US, Championship Surfer US |
| S6 | Family 6 profile | S1, D2 | 17 | BAM4 US, Caesars Palace 2000 US |
| S7 | Family 1 profile | S1, D2 | 12 | Bang! Gunship Elite US |
| S8 | Family 3 profile | S1, D2 | 7 | Urban Chaos US, Spirit of Speed 1937 US |
| S9 | Swirl's helper on the standalone stage (family 4) | S1, D2 | 5 | GAH 2 US or NFL QBC 2001 US; check the slot |
| S10 | NC2 US with VMU (larger map) | S9, F4 | 1 (+1 PAL after S8, B2) | NC2 US, VMU On |
| S16 | CE2 VMU layout with family 11, then families 10 and 8 | F5, S1, D2 | 11 + 9 + 2 | Worms Armageddon or QBC 2000 US; Super Producers |
| S17 | Relocated-text bridge: Maximum Pool, Starlancer, Virtua Cop 2 JPN, then families 9 and 12 | F6 | 22 | per kernel |
| S18v | Other RAM ends for VMU, one kernel per change | F5 | 18 | per kernel |

## CD music (one sound group or contract per step)

| ID | Step | Depends on | Unlocks | Console test |
|---|---|---|---|---|
| S0 | **The adaptive slow window in the five CD music modules** (`KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2`, source `52a94612`), the reader half of CD music On matching CD music Off ([record](wince-cdda-adaptive-test.md)) | D5 | the five CD music routes | Armada (VMU Off and On), BAM4, Worms, WWP with CD music On: console-tested 21 Nov 2026, gameplay still a tiny bit worse than CD music Off; not at parity ([result](wince-cdda-adaptive-test.md#result-21-nov-2026)) |
| S0t | **Where CD music On costs gameplay**: Armada's gameplay timing diagnostic, run with the music and with the music never queued (source `32b3bbb3`, [record](wince-cdda-play-timing-test.md)) | S0 | the fix for CD music On's gameplay lag, then CD music On for every CD music game | Armada (US), CD music On, VMU Off, two runs: console-tested 21 Nov 2026, the lag is the worker's programmed receptions while the music is urgent ([result](wince-cdda-play-timing-test.md#result-21-nov-2026)) |
| S0f | **The fix, part 1**: the worker's programmed receptions as an emergency only (`KUI_CE_CDDA_EMERGENCY_PIO`, source `06341c5a`, [record](wince-cdda-emergency-pio-test.md)) | S0t | S0c | console-tested 21 Nov 2026: smooth gameplay; Armada's music repeated, Worms fine ([result](wince-cdda-emergency-pio-test.md#result-21-nov-2026)) |
| S0c | **The fix, part 2**: the music's card stream restarts where it stops (`KUI_CE_CDDA_CHAIN`, source `1ba2fa7e`, [record](wince-cdda-chain-test.md)) | S0f | CD music On by default, game by game; S3, S4, S11 on the accepted recipe | accepted 21 Nov 2026: smooth gameplay in every CD music game, the music's reserve at least 566 ms; the makefiles' default ([result](wince-cdda-chain-test.md#measured-run-21-nov-2026)) |
| S3 | BAM4 adapter on its other kernels: records derived from each kernel (`tools/wince_cdda_bam4_kernels.py`, `include/kui/wince_cdda_bam4_kernels.h`), one module per kernel with a `KUICDK01` record of sound profile 2, admitted by GUI `1c71ba3afa17` unchanged ([record](wince-cdda-bam4-group-test.md)) | G0, F2, D2 | 7 kernels: Puzzle Bobble 4, Virtua Cop 2 JPN, Caesars Palace 2000 US and PAL, Get!! Colonies, Marionette Company 2, Hello Kitty: Magical Block. Super Runabout plays its sound through `MANATEE.DRV` without DirectSound, so it moves to the MANATEE class | Test build `9e89e778370f` delivered 21 Nov 2026. Puzzle Bobble 4: passed 21 Nov 2026 (owner). Virtua Cop 2 JPN stopped in its bootstrap 2, whose play-history recorder uses the pool's top as scratch: fix test build `1ac7e667c0d3` passed that point 21 Nov 2026 (owner) and stops after the memory-card check on a stream piece into video memory; test build `949be40865cf` takes it (B3 in Virtua Cop 2's CD music module, with the all-on reader's 1 KiB stack) and passed 22 Nov 2026: Virtua Cop 2 runs perfectly with CD music On (owner). The other five: untested |
| S4 | WWP adapter on its other kernels with the usual RAM end: per-kernel records derived from each kernel (`tools/wince_cdda_wwp_kernels.py`, `include/kui/wince_cdda_wwp_kernels.h`), one module per kernel with a `KUICDK01` record, and a GUI route that admits any such module by its record ([record](wince-cdda-wwp-group-test.md)) | G0, F2, D2 (CD audio commands and polling) | 11 kernels (Net de Para's `sndcore` differs: later) | Railroad Tycoon II US plays and 4x4 Evolution US runs with CD music On (`1c71ba3afa17`, 21 Nov 2026). Ducati World US plays its first race with `d7fd810eb837`, which saturates its repeat count of 1,000 ([record](wince-cdda-ducati-repeat-test.md)). Its later races, each a new process, would need a player rebind, not pursued for now |
| S11 | Worms adapter, then Armada adapter, on their other kernels | G0, F2, D2 (does Wild Metal attach DirectSound?) | 4 + 3 | Sega Rally 2 US: test build `52210230fbb2` of 24 Dec 2026, console not run ([record](wince-cdda-worms-group-test.md)). Armada's half: Wild Metal US had no `dsound.dll` loaded in data session 1, so a DirectSound reader has nothing to bind there: its program plays MIDI ports of `SNDCORE.DLL` and needs another player. Hello Kitty Lovely Fruit Park JPN: module built and host checked 25 Dec 2026, console not run ([record](wince-cdda-armada-group-test.md)) |
| S13 | NC2-PAL contract, then Sno-Cross (both WWP variants) | S4, F4 (NC2), B2 (NC2 PAL) | 7 + 2 | Spirit of Speed 1937 US, Urban Chaos US; NC2 PAL. Both US games: test build `c8991ff114b6` of 24 Dec 2026, console not run ([record](wince-cdda-wwp-sound-builds-test.md)) |
| S14 | NC2-US contract | F4, D2 | 5 | GAH 2 US, NC2 US. GAH 2 and NFL QBC 2001 US: test build `c8991ff114b6` of 24 Dec 2026, console not run ([record](wince-cdda-wwp-sound-builds-test.md)). NC2 US and Rainbow Six US: host checked 25 Dec 2026, console not run ([record](wince-cdda-four-us-games-test.md)) |
| S15 | Giant Killers, QBC 2000, WebTV/CE2-B, KISS, Sega Rally 2 JPN contracts (one per change; KISS also needs F5) | D2 (DirectSound attachment) | 5 + 2 + 3 + 2 + 1 | one representative each. QBC 2000 and KISS US: host checked 25 Dec 2026, console not run ([record](wince-cdda-four-us-games-test.md)). WebTV/CE2-B (Kitahei Gold, Eisei Meijin III, Super Producers) is an older link of Worms Armageddon's system: three modules of its group built and host checked 25 Dec 2026, console not run ([record](wince-cdda-worms-group-test.md#three-games-with-an-older-build-of-the-system-25-dec-2026)). Sega Rally 2 JPN: its DirectSound keeps a stopped buffer's voices, so the player got a change for that build; module built and host checked 25 Dec 2026, console not run ([record](wince-cdda-worms-group-test.md#sega-rally-2-japan-25-dec-2026)). Giant Killers' group: Bang! and Miss Moonlight, and five Japanese discs with short tracks, of which only Yukigatari's program plays CD audio ([record](wince-cdda-wwp-sound-builds-test.md#five-japanese-games-with-short-cd-audio-25-dec-2026)) |
| S18c | Other RAM ends for the CD music pool | F5 | 8 | per kernel. Q*bert and Tomb Raider Chronicles US: test build `1e8348ff85d5` of 24 Dec 2026, console not run ([record](wince-cdda-wwp-ram-end-test.md)) |

## Combined CD music and VMU (one pair per step)

| ID | Step | Depends on | Unlocks | Console test |
|---|---|---|---|---|
| C1 | Wild Metal combined (Armada's layout). Its music needs a player for `SNDCORE.DLL`'s ports, which does not exist ([finding](wince-cdda-armada-group-test.md#wild-metal-does-not-play-through-directsound)) | S1, S11 | 3 | as Armada's acceptance: intro, music, save, power cycle, load |
| C2 | BAM4 x family 6 | S3, S6 | up to 13 | as above, against the VMU-Off CD music module |
| C3 | NC2-US x family 4 | S10, S14 | 5 | NC2 US |
| C4 | NC2-PAL x family 3 | S8, S13 | 7 | NC2 PAL |
| C5 | WWP x family 2 (the largest pair) | S4, S5, F6 (new pool plan) | 19 | Railroad Tycoon II US |
| C6 | Remaining pairs, one per change | their CD music and VMU steps | up to 70 in all | one per pair |

## Research before any build

| ID | Question | Depends on |
|---|---|---|
| R1 | CD music without DirectSound (`MANATEE.DRV`: Super Runabout, Resident Evil 2, Biohazard 2 VP, Hundred Swords, Undercover AD2025 Kei). Answered 25 Dec 2026: the music plays through the game's own driver, in sound memory that driver leaves free; seven modules built and host checked, console not run ([record](wince-cdda-manatee.md)) | D2 (their dumps show the sound driver's state) |
| R2 | In-game disc swaps (6 multi-disc images) | D2, G0 |
| R3 | PAL and 50 Hz (38 PAL images, all CHD). Launch, CD music requests and kernels: answered on a PC 1 Jan 2027 ([record](wince-pal-jpn-discs.md)). 50 Hz on a console is open | B2, D1 on PAL images |
| R4 | Disc bootstraps that use the top of RAM as scratch before the game entry. Virtua Cop 2 (JPN)'s writes `0x8cfbfd08..0x8cfc003c` and `0x8cfd0000..0x8cff6360` ([record](wince-cdda-bam4-group-test.md#virtua-cop-2s-bootstrap-2-uses-the-pools-top-as-scratch)). On its kernel (RAM end `0x8cfd0000`), F8's pool of 64 KiB or more and the CD music and VMU spill at `0x8cfc0000` would contain it, and its buffers cover the VMU worker area at `0x8cfd0000`. Its CD music module repairs only the map and work pages. A per-disc scratch policy is unresolved. The same recorder is on 15 more Japanese disc images at hand ([list](wince-cdda-armada-group-test.md#its-bootstrap-2-writes-into-the-stream-pool)); the accepted CD music modules of Get!! Colonies and Hello Kitty: Magical Block have no repair for it; the ones built since `6cf1ee1`, and Waku Waku Cookies', have. | D2 (the discs' IP.BIN files) |

## Critical paths

- **First new VMU game (Wild Metal):** D1 → D2 → G0 → F1 + F2 + F3 → S1.
  Every later VMU step reuses S1's route, cards and layout.
- **Second combined game (Wild Metal):** S1 and S11 → C1. D2 found no
  `dsound.dll` loaded in Wild Metal at the session's end, so C1
  moves to BAM4 x family 6 (S3 + S6 → C2).
- **The largest pair (WWP x family 2, 19 images):** G0 → S4, and S1 → S5,
  then F6's pool plan → C5.
- **Nightmare Creatures II:** D1 boots NC2 US on the 96-slot reader (B0);
  then F4 → S9 → S10 (VMU) and F4 + D2 → S14 (CD music) → C3. NC2 PAL needs
  B2 first.

## What the data session answers

| Question | Where it comes from | Feeds |
|---|---|---|
| Does each CD-driver line boot to a game on the generic reader? | stage report + end-of-game record per launch | B0, the baseline of every later step |
| Does any game issue a command K-UI refuses? | refused-command counters; a refusal ends the launch with a dump | B1 |
| Which slot does each game poll and open (A1, A2), and does it save? | Maple frames by port, slot and command (block reads and writes) | S1, S5-S9, S16 |
| Which CD audio commands, track ranges and status polling does each game use? | CD audio log and command counters | S3, S4, S11, S13-S15 |
| Which process attaches DirectSound (`dsound.dll`, `sndcore.dll`)? | RAM dump: the kernel's module list and its per-process use bits | S3, S11, S15, R1 |
| Where does VMU traffic's driver live on the 17 kernels without a ROM `mapledev.dll`? | RAM dump: module list | S16, S17 |
| How much memory is left for a 352,768-byte CD buffer or a VMU pool? | RAM dump: pages in use, the kernel's heap bounds | S3-S4, S11-S15, F5 |

Limits: the session covers CD music Off on the background reader only. It
records no timings. Kernel-structure reads (modules, processes, heap) rely on
offsets reviewed for three kernel builds and matched by template on the other
three; free-page counters are unreviewed.
