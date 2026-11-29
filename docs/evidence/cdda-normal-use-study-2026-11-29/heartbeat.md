# Study `heartbeat`: Where a music-only heartbeat would come from

Returned by workflow run `wf_e261697d-029` (29 November 2026). The reviewer's report, its numbered claims, and an independent sceptic's verdict on each claim, as returned. Paths under `build/review7/` were the agents' working folders and are not committed. Nothing here is a console run unless it says [console].

## The report

# Heartbeat for a music-only lease (review7, key: heartbeat)

**What I worked from.** The branch at `67aae330`; its source is unchanged from `43d9c8be` (Test 90). I also read the delivered Test 90 build in `build/m90/`, read only: `retail-toy-test-90.kui` has SHA-256 `e33fec99…4760`, the same as the evidence copy. I edited, staged and committed nothing in the repository (`git status` is clean). My scripts and outputs are in `/home/user/K-UI-NeXT/build/review7/heartbeat/`.

**How each statement was checked.** Every statement carries one label:
- **[console]**: the owner's reports, decoded by my scripts.
- **[build]**: a host build reading, either a `make -n` dry run or `nm`/`objdump` of the delivered ELFs.
- **[model]**: arithmetic over the report rows.
- **[code]**: reading the source.
- **[inference]**: my own reasoning, not checked against anything.

**Short answer.** No report measures how often the games make disc calls while their music plays.
- By command count alone, the disc calls are far too sparse in Mr. Driller, ChuChu Rocket and Sega GT.
- Every native GD call and SCI interrupt visit runs with SR.BL set. The sound output refuses to run in that state.
- So "a heartbeat from the game's own disc calls" is unproven, and today's code could not run it.
- I recommend two sources:
  - disc calls where they come often enough;
  - Test 81's borrowed spare timer (TMU1) as the guaranteed cadence.
- One cheap read-only console round should come first, to measure the disc-call cadence.

---

## (a) What one heartbeat does, what it costs, and how long a gap the ring takes

### What it does [code; key constants confirmed in the delivered worker by objdump, build]

**Where it is called.** From the worker's controller completion:
- the fast path, `vmu_native_passive.c:2588-2594`, after `controller_complete`;
- the mixed batch, `:2653-2656`, when the batch has a port-A GETCOND.

**The steps:**
1. **Stack check.** `kui_toy_cdda_consumer_heartbeat` (`toy_cdda_output.c:1452`) skips if the worker's 3,072-byte private stack has less than 768 bytes free.
2. **Clock check.** `kui_toy_cdda_output_heartbeat` (`:1413`) reads FRQCR, TCOR0, TCR0 and TSTR. Without the Toy profile (TMU0 free-running at Pφ/64) no play is followed, any channel still keyed is keyed off, and `why` is set to CLOCK.
3. **Due rule.** A heartbeat looks if:
   - at least CADENCE (13,021 ticks, 16.7 ms) has passed since the last look; or
   - at least SPACING (1,628 ticks, 2.08 ms) has passed and the ring is priming or has at least 256 frames of room.

   (`:154-155`, `:1427-1441`.) The delivered `_kui_toy_cdda_output_heartbeat` carries 0x32DC, 0x2C80, 0x231 and 0x3D09 for this rule.
4. **Bus entry.** `bus_begin` (`:1384`):
   - skips if SR.BL is set;
   - otherwise sets IMASK to 15 for the whole heartbeat;
   - skips if any of the 4 G2 DMA channels is enabled or running.
5. **The work.** `work()` (`:1116`) does, in order:
   - reads the driver's identity: ARM reset, version, 3 date words and the state word, each read until two reads agree;
   - reads the two channels' records and the levels and mixers;
   - per channel, re-reads `held()` and 5 registers, and writes back any that changed;
   - reads the driver's 4 ms count against TMU0;
   - updates the lead and wait bookkeeping, and tests for underrun: below 241 frames the ring begins again;
   - in Test 90 only, the timer study's reads;
   - calls `fill()`, which writes at most FILL_FRAMES = 2,048 frames (`:1013`).
6. **The card part.** `fill()` calls `kui_toy_cdda_card_heartbeat` (`toy_cdda_card.c:83`), which makes TICK visits into the auxiliary.
   - Each visit goes through the aux gate: SR.BL plus IMASK 15, on the aux's own 1,792-byte stack.
   - Each visit hands on at most 1 KiB.
   - Another visit is made only while the stream keeps handing bytes on, and only if elapsed time plus the longest reading visit stays within 2,344 ticks (3 ms).
   - At most one programmed (PIO) block read is made per heartbeat.
   - Each `take()` ADPCM-encodes the bytes and writes them into the ring over G2.
7. **Bus exit.** `bus_end` drains the FIFO, accounts the time and restores SR.

### Cost [console, Tests 87–90, 20 reports]

| | Range |
|---|---|
| Masked window a heartbeat (bus_begin to bus_end), average | 1.06–1.60 ms |
| Masked window, longest | 3.14–3.41 ms |
| Card visits a heartbeat | 2.85–3.55 |
| Time a visit (bytes into the ring included) | 0.28–0.38 ms |
| Longest card part | 2.72–3.00 ms |
| Longest single reading visit | 0.43–0.48 ms |
| One PIO block read | 1.20–1.34 ms |
| Audio a heartbeat | about 2,950 bytes, one field (POD 2,484–2,516) |
| Heartbeats a second of music | 59.5–59.9 |
| Fixed part a heartbeat [model] | 0.25–0.37 ms |
| Card part, per byte [model] | 0.31–0.38 µs (KOF adds about 0.2 ms a heartbeat of PIO) |

Masked time adds up to about 61–83 ms of every second [model].

**Skips.** Tests 85–90 have 28 output reports. All their SKIP and LOST fields are 0, and no report gives the clock as the reason [console]. That is: no skip for SR.BL, G2 DMA, a bus timeout, a refused store or the stack. These conditions are only known to hold at the Maple completion.

### How long a gap the ring takes

**The ring's limits [code]:**
- planes of 8,128 frames under MANATEE 2 and 12,224 under MANATEE 1;
- the fill target is frames − 305, i.e. 7,823 or 11,919 frames (177 or 270 ms);
- a look that finds fewer than 241 frames begins the ring again;
- one heartbeat adds at most 2,048 frames, 46.4 ms of music;
- between heartbeats the card stream keeps reading by SCI DMA into a 32 KiB ring (`toy_wire_stream.h:29`).

**One late heartbeat, the others regular [model on console rows].** The tolerance is the usual wait plus (least lead − 241) / 44.1 ms.

| Game (family) | Worst look, at least 1 s into a ring (L2) | One gap tolerated | Including a play's start (LD) |
|---|---|---|---|
| Mr. Driller (M2) | 4,851 frames | about 121 ms | 4,695 → about 118 ms |
| Sega GT (M2, 9 s run) | 6,816 | about 166 ms | 4,719 |
| KOF (M1) | 5,709 (Test 89) / 8,724 (Test 90) | about 141 / 209 ms | 1,614 → about 48 ms |
| Tetsuman (M1) | 5,448 / 9,136 | about 140 / 218 ms | 3,903 → about 105 ms |
| ChuChu (M2), POD (M1) | 0: already ran dry | — | — |

- With the ring full, the bounds are 172 ms (M2) and 265 ms (M1).
- Longest waits between looks under the controller heartbeat [console]: 16.6–16.7 ms, but 22.4–33.3 ms in ChuChu, POD and Tetsuman (Test 90).
- ChuChu and POD ran dry with waits of at most 33 ms. The cause was the card: the game's reads were holding it.

**A regular gap G [model fitted to the rows]:**

| G | Bytes a heartbeat | Visits | Masked window | Supply |
|---|---|---|---|---|
| 16.7 ms | 2,946 | ~3.2 | 1.2–1.6 ms | 100% |
| 25 ms | 4,410 | ~4.8 | 1.7–2.2 ms | 100% |
| 33 ms | 5,874 | ~6.4 | 2.1–2.7 ms | 100% |
| 40 ms | 7,056 | ~7.7 | 2.5–3.2 ms | 100% |
| 46 ms | 8,185 | ~8, cap | ~2.9–3.3 ms | 89–100% |
| 60 ms | 10,584 | cap | ~3.3 ms, cap | 69–77% |
| 100 ms | 17,640 | cap | ~3.3 ms, cap | 41–46% |

- The observed 3.4 ms maximum is exactly this cap.
- A longer gap brings proportionally more bytes, visits and masked time, until the 3 ms card window and FILL_FRAMES saturate at a gap of about 40–46 ms.
- Beyond that the ring loses ground. To go further, both caps would have to grow. At a gap of 100 ms that means 6–8 ms of masked time per heartbeat, twice the reader's 3 ms rule for optional work. MANATEE 2's 177 ms target, minus a 100 ms gap, minus Driller's observed dip of about 68 ms, leaves almost no margin.

**Further effects [code / model]:**
- **Broken streams.** A stream that breaks can only be restarted by a heartbeat, because no card command is sent from an interrupt visit. KOF breaks about 8.6 times a second (835 rereads in 97 s), so a sparser heartbeat leaves its stream stopped longer.
- **Very frequent sources.** With calls every few milliseconds, the due rule would allow about 170 heartbeats a second. The fixed part would then cost roughly three times its 60 Hz share (45–65 ms against 15–22 ms of each second). A disc-call source must be rate-limited by TMU0 to about 60 Hz.
- **CADENCE versus the field [inference].** On this console one 59.94 Hz field is about 13,001.6 TMU0 ticks (TMU0 runs −2,475 ppm). CADENCE is 13,021. So in a phase with no room rule, a source at field rate would be due only every other field, if the video clock does not share TMU0's offset. Whether it does is not established.

## (b) Disc calls

### What the rows count [code]

| Field | What it counts |
|---|---|
| PIPE B, I | Windows opened inside the movie files of Toy Commander only, by the movie each belongs to |
| PIPE CALLS | `stage_result[NONE][4]`, `++trace[in_irq?5:4]` at `toy_wire_ahead.inc:938` (see below) |
| PIPE IRQ | The same pumps from interrupt visits: SCI (in_irq=1), or Toy's demand wake (in_irq=2) |
| PIPE STAY, PT | Waited requests that kept their window; PT = 0x1FBD, the parts compiled in |
| AHEAD B, I | Sectors served from Toy Commander's movie windows, by movie |
| AHEAD HIT | Requests served from windows |
| AHEAD EDC | Blocks the window streams verified |
| AHEAD STOP | Windows abandoned |
| AHEAD OS | Sectors from windows opened by other reads |
| X OW | Windows opened by other reads |
| X E, I, C, W, O | Why windows were given up: error, idle, foreign command, waited read, other |
| CD O HB | Output heartbeats that used the bus |
| CD O LONG | The longest masked window |
| CD O TICK | All masked ticks |
| CD O KB | Card audio taken, in KiB |
| CD O SKIP | SR.BL<<24, G2 DMA<<16, bus timeouts<<8, refused stores |
| CD O LV | The last levels written |
| CD O LD | Least lead, any look (low half); longest wait between looks, ÷64 (high half) |
| CD O L2 | Least lead, at least 1 s into a ring |
| CD O AT, TM | Driver counts (4 ms each) and TMU0 ticks since the first look |
| CD C VIS | Visits made for the audio |
| CD C TICK | Their total ticks |
| CD C HB | Heartbeats that made at least one visit |
| CD C LONG | The longest card part |
| CD C RND | The longest visit that only read |
| CD C SEEK | Ticks spent in PIO reads |

**What CALLS counts exactly.** CALLS is the number of foreground (game-call) DELIVER visits that pumped a read-ahead window. It is reached only through `toy_movie_ahead`, and only while a window is open or one has just opened for a sequential read. An idle call pumps only under Test 73's rule (`toy_movie_ahead.inc:838`): a stream to start, or one overdue, or 4 ms since the last pump.

It is not a count of GD calls. It stays at 0 while the audio holds the card: `toy_cdda_claim` returns first, at `native_readahead_aux.c:1669-1672`. Mr. Driller's CALLS is 1,311–1,325 in sessions with 74, 112 and 134 s of music [console]. The count does not grow with the music, so it all comes from boot.

### Why no row gives a disc-call rate during music [code/build]

- **Tests 85–90.** The V, VMAX and D N T rows are compiled out under CARD (`toy_suite_report_save.inc:362-392`).
  - Test 90's auxiliary still counts `deliver_calls` (`native_readahead_aux.c:1957-1965`). It was built with TOY_WIRE_STREAM=1 and TOY_WIRE_IDLE=1 (`build/m90.log`).
  - But the count is not printed.
  - It also misses every visit the audio claims, which is nearly every call while music streams.
  - The only correct place to count is the player, which sees every visit first.
- **Test 84** has D N but no session length:

| Game | D N (GD-call delivery visits) | Mean visit | Longest | Drive-play surveys (≤ 60/s) | Spare timer (TMR) |
|---|---|---|---|---|---|
| ChuChu | 19,760 | 224 µs | 7.65 ms | 2,640 | TMU1 |
| Toy Commander | 46,125 / 66,576 | 89 / 118 µs | 7.7 ms | 0 / 196 | TMU1 |
| KOF | 236,566 | 85 µs | 8.10 ms | 10,084 | TMU1 |
| Evolution 2 | 13,784 | 444 µs | 8.98 ms | 0 | TMU1 |
| Bangai-O | 45,201 | 86 µs | 7.65 ms | 0 | TMU1 |
| MDK2 | 17,942 | 469 µs | 7.64 ms | 1,384 | TMU1 |
| Omikron | 24,256 | 427 µs | 9.44 ms | 0 | TMU1 |
| POD | 82,643 | 74 µs | 7.64 ms | 3,684 | none |

[console]

### Commands per second of music (AT), lower bounds on calls

Each command costs at least 2 calls (REQUEST and EXEC), and each KEEP is one call [console/model].

| Game | Commands during music | Calls/s, at least |
|---|---|---|
| KOF | 18–51 position queries/s | 37–102 |
| POD | 5.0–5.2 reads/s and 13.2–13.6 KEEP visits/s | ~24 |
| Tetsuman | 9.0–10.1/s | 18–20 |
| ChuChu | 0.15–0.82/s | ≤ 2 |
| Sega GT | 0.87/s (9 s run) | ~1.7 |
| Mr. Driller | 0.12–0.16/s | ~0.3 |

- Bangai-O and Jet Coaster Dream 2 have no music time (their output was silent). They sent 9–15 and 10 position queries per session.
- Maken X and Omikron sent no CD command.
- Nasubi no Heya had only 1.2 s of music, so its rate means nothing.

**The hard case exists.** Mr. Driller sends 3–6 PLAY and 3–6 PAUSE, and 4–9 position queries. It makes 0 reads during a play, 0 KEEP, and 0 game reads that ended the audio, over 74–134 s of music. Its whole session reads 203 card blocks [console]. ChuChu and Sega GT are close behind.

**Other evidence on cadence:**
- In Test 84, POD had no spare timer. Its 952 stream waits totalled 14.18 s, 14.9 ms each on average. Without a timer a wait ends at the game's next call, so while POD reads, its calls come about once a frame [console + code].
- Evolution and Evolution 2 waited 10 and 15 ms in Tests 79 and 80 [docs, console].
- DOA2 made 99% of its EXECs from its vertical-blank handler, but those were counted only during reads (`games-background-reader.md`).
- None of this says whether the library calls the drive when nothing is pending.

**Verdict on disc calls alone [inference].**
- **Needed:** a mean gap under about 40 ms, and no single gap over about 120 ms (M2), about 140 ms (M1), or about 45 ms right after a play starts.
- **By commands alone:** KOF meets this on average; POD is marginal; Tetsuman, ChuChu, Driller and Sega GT do not.
- **What would decide it:** idle calls (EXEC or DRIVE with nothing pending) at about frame rate would be enough. That is unmeasured.

## (c) Sources a reader sees, or could see, without the controller hook [build dry runs, code]

| Source | Hook | Standard VMU Off (`retail-physical`) | Standard VMU On (`retail-boot`) | standalone New | compact Background | Context and interactions |
|---|---|---|---|---|---|---|
| GD syscall entry | Already present | yes | yes | yes | yes | See note 1 |
| SDK SCI route | Already present where built | no (synchronous reads) | no | yes | yes | See note 2 |
| G1/GD DMA completion | — | — | — | — | — | Never raised by native readers; see note 3 |
| Borrowed TMU | Test 81 `TOY_WIRE_TIMER` | no | no | no | no: Toy modules only, Tests 81–90 | See note 4 |
| Game's vblank or ASIC callback | New discovery, like the Maple hook | no | Maple completion only | no | Maple completion only | The game's IML6 context; needs gates that cost what the controller hook costs |
| Game's sound-library updater | Exact-address hook | — | — | — | — | Only the Toy/MDK2 native CDDA adapters on Standard have one (`toy_pilot_worker.S:51`, the 60 Hz updater). Structural use would need new discovery |

**Note 1, the GD syscall entry.** `install_hook` (`retail_resident.c:626-655`) redirects 0x8C0000BC, 0xC0, 0x1000 and 0x10F0 into one entry.
- SR becomes the caller's SR | 0x100000F0, so SR.BL is set. This is confirmed in the delivered `resident-sci.elf` [build].
- One lock, `kui_retail_hook_active`; a 336-byte stack.
- The player then runs in the aux gate. That gate also sets BL and IMASK 15, and rejects nesting (`native_readahead_aux_entry.S:192`).
- **Consequences:**
  - the output would refuse at every call (`skipped_bl`);
  - the output needs a BL-clear point outside the aux, with at least 768 bytes of stack;
  - while a read is in any state the card belongs to the game, so only idle calls can fill;
  - the heartbeat would lengthen the game's masked call, from about tens of µs to 1.2–1.6 ms.

**Note 2, the SDK SCI route.** ERI and RXI callbacks in the SDK table, at priority 1. It too runs with BL and IMASK 15, on the same lock and stack (`:846`).
- It fires only while a card stream runs.
- It stops when the 32 KiB ring is full, and cannot restart a broken stream.
- It is the audio stream's supply in the background, not a clock.

**Note 3, G1/GD DMA completion.** `retail_gd.c:1155-1159` accepts only the removal of a DMA callback. SYSINTR21 is raised only in the CE profile.

**Note 4, the borrowed TMU.**
- **How it is taken.** The stream publishes a callback in the SDK table entry, at +0x244 for TMU1 or +0x248 for TMU2. It takes a channel only if it is stopped, has no underflow interrupt and no priority, and its entry holds the SDK's default. It then sets priority 1 and arms the timer one-shot, giving it back by `timer_release` (`toy_wire_stream.c:190-560`).
- **Which games had one [console]:**
  - TMU1 was free in 7 of the 8 Test 84 titles;
  - POD had none;
  - TMU2 was never free;
  - Evolution, Evolution 2 and Toy Commander took TMU1 in Tests 78–81.
- **Context.** The callback is entered from the SDK dispatcher "by JSR with interrupts masked". Today it goes into the BL-setting aux gate. That it runs with BL clear, like the Maple completion, is an inference.
- **Conflicts:**
  - TMU1 is the stream's only waiting timer, so a heartbeat would have to share it;
  - a title that starts TMU1 later takes it back, and the heartbeat needs a fallback;
  - the worker's own check of the SDK's TMU1/TMU2 callback cells is a different word, and passed throughout Test 84 [code + console];
  - no game's own use of TMU1 during play has been established.

## (d) Recommendation and what to measure

**Recommendation [inference from the above]:**
- **Disc calls.** Run the heartbeat at the GD entry for idle calls only, rate-limited by TMU0 to about 60 Hz. Every reader already has this entry. At calls with a read pending, do only the bookkeeping.
- **Borrowed timer.** Re-arm TMU1 one-shot at each heartbeat as the guaranteed cadence: it fires only if no disc-call heartbeat came within about 25–33 ms. It needs a BL-clear trampoline to the lease's own stack, and must share TMU1 with the stream's waits.
- **SCI route.** Keep it as the background supply.
- **Titles with no spare timer** (POD-like) would rely on disc calls alone. Admit them only where measurement shows that is enough; otherwise keep them silent and show the reason.

**What this needs (AGENTS.md scope):**
- **Shared low residents.** A GD-entry heartbeat is a change to the low residents that every native reader shares. It needs:
  - a BL-clear call site and a stack gate;
  - a Toy switch first, with the production text unchanged (`make test-toy-test-switches`);
  - later, an explicit production change.
- **New reservation.** A music-only lease is a new reservation and a fifth configuration beside the four in roadmap §2. It needs its own linker bounds, stack, allocator and lifetime proofs, and a way of accounting for its retained owners.
- **New K-UI.** It needs a new GUI route and admission, which means a K-UI subject to `check_gui_lines.py`.
- **Checkpoint rules.** One behaviour change per commit, with a console comparison before stacking the next. `f8807cb16561` stays unchanged.
- **VGA.** The builds still carry Main's VGA stage, and `make test-game-vga` still applies. The VGA path stays unverified on hardware.

**Measure first.** One read-only Toy round on Test 90's recipe, at the owner's request.
- **Make room.** Drop the CD T timer study: its question is answered, and it frees about 192 bytes in the worker, which has 64 left (`bss_end` 0xac1113c0 against `stack_limit` 0xac111400). The aux has 288 bytes left.
- **Count in the player's visit, while the drive plays:**
  - all game GD calls;
  - "idle" calls, those with no read in any state;
  - the longest gap between consecutive calls, and between idle calls;
  - a histogram of gaps over 33, 66, 133 and 266 ms;
  - calls from interrupt context, using the saved SR in `kui_toy_poll_frame[8]`;
  - calls by function: REQUEST, EXEC, CHECK and DRIVE.
- **Count at each audio stream start:** TMU1, TMU2 or none, and the releases where the title took the timer.
- **Games and options:** Mr. Driller, ChuChu, Sega GT, Tetsuman (VMU in from launch), KOF and POD. About 2 minutes of music each, with the same options as Test 90 (composite or S-video).

**Decision rule.** Disc calls alone are enough for a game whose idle calls average at least 25 a second, with no gap over about 100 ms (M2) or 130 ms (M1). Otherwise the TMU backstop is required.

**To confirm a built source,** per game against Test 90:
- heartbeats per second of music;
- the longest wait between looks;
- LD and L2;
- rings begun again and underruns: at most ChuChu's 1 and POD's 6;
- the masked window: average, and longest no more than 3.4 ms;
- the game's own GD-call time;
- TMU releases;
- smooth gameplay and the game's own sound;
- later, step 5's save, power cycle and reload.

## What I could not establish

- Any game's disc-call cadence during idle music, and whether gdFs calls the drive when nothing is pending.
- No game executable was available to me (only the drivers, which I did not need).
- The session lengths of Test 84.
- Whether the timer entry runs with BL clear.
- Timer availability in Driller, Tetsuman, Sega GT, Nasubi, Jet Coaster and Maken X.
- Why TMU2 was never free.
- Whether a periodic TMU1 disturbs a game.
- Whether the video clock shares TMU0's offset.

**Commands I ran:**
- `python3 -I build/review7/heartbeat/scripts/{pergame,output,model,t84b,skips}.py`
- `sh-elf-objdump -d build/m90/native-worker.elf` and `build/m90/resident-sci.elf`
- `make -n -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=1 BUILD_ID=f8807cb16561 BUILD=…`
- `make -n -f Makefile.native-standalone-general …`

## Its claims, as stated for the sceptic

### a1 [console]

One heartbeat is masked (IMASK 15) from bus_begin to bus_end and costs 1.06-1.60 ms on average, 3.14-3.41 ms at most, with 2.85-3.55 card visits of 0.28-0.38 ms, about 2,950 bytes of audio and 59.5-59.9 heartbeats per second of music (Tests 87-90).

Evidence: CD O HB/LONG/TICK/KB and CD C VIS/TICK/HB rows of 20 reports decoded by build/review7/heartbeat/scripts/output.py (output-rows.txt)

### a2 [host-model]

A heartbeat costs a fixed 0.25-0.37 ms plus 0.31-0.38 microseconds per card byte (PIO excluded); KOF adds about 0.2 ms of PIO per heartbeat.

Evidence: (bus ticks - visit ticks)/HB and (visit ticks - seek ticks)/bytes per report, build/review7/heartbeat/cost-model.txt

### a3 [code-reading]

Per heartbeat the output writes at most FILL_FRAMES=2,048 frames, the card part stops near 2,344 ticks (3 ms), heartbeats are due by CADENCE 13,021 ticks or after SPACING 1,628 ticks with 256 frames of room; the delivered worker carries the same rule.

Evidence: toy_cdda_output.c:154-155,188,1013,1427-1441; toy_cdda_card.h KUI_TOY_CDDA_CARD_WINDOW_TICKS; objdump of build/m90/native-worker.elf _kui_toy_cdda_output_heartbeat literals 0x32dc, 0x2c80, 0x231, 0x3d09

### a4 [code-reading]

The ring holds 8,128 frames a plane under MANATEE 2 and 12,224 under MANATEE 1; the fill target is frames-305 (7,823/11,919 frames, 177/270 ms); a look below 241 frames begins the ring again.

Evidence: toy_cdda_output.c SPARE_GEN2/GEN1, MARGIN=COUNT_FRAMES+EDGE, most=frames-margin-EDGE (line 1376), underrun test

### a5 [host-model]

At the worst observed look one late heartbeat is tolerated up to about 121 ms in Mr. Driller (M2), about 140 ms in KOF and Tetsuman (M1), about 166 ms in Sega GT, and only about 48 ms right after a KOF play starts; ChuChu and POD already ran dry with waits of at most 33 ms because of the card.

Evidence: L2/LD least leads and gap_longest from CD O MX LD L2 rows; tolerance = wait + (lead-241)/44.1 ms

### a6 [host-model]

With regular gaps the supply stays 100% up to about 40 ms, falls to 69-77% at 60 ms and 41-46% at 100 ms; the masked window grows to about 3.3 ms and is then capped, matching the observed 3.4 ms maximum.

Evidence: build/review7/heartbeat/scripts/model.py fitted per report

### a7 [console]

In all 28 output reports of Tests 85-90 no heartbeat was skipped for SR.BL, G2 DMA, a bus timeout, a refused store or the stack, and no output was silenced for the clock.

Evidence: SKIP and LOST fields, build/review7/heartbeat/skips.txt; reason none in tool decode

### b1 [code-reading]

PIPE CALLS counts foreground DELIVER visits that pumped an open read-ahead window (toy_wire_ahead.inc:938, behind toy_movie_ahead and the idle rule at toy_movie_ahead.inc:838), not GD calls; it stays 0 while the audio owns the card.

Evidence: code path native_readahead_aux.c dispatch -> suite_demand -> toy_movie_ahead -> toy_ahead_pump; toy_cdda_claim returns first (native_readahead_aux.c:1669-1672); Driller CALLS 1,311-1,325 for 74-134 s of music

### b2 [code-reading]

Tests 85-90 print no count of the game's GD calls; deliver_calls is still counted in Test 90's auxiliary but its row is compiled out under CARD, and it excludes visits the audio claims.

Evidence: toy_suite_report_save.inc:362-392 (#if !KUI_TOY_CDDA_CARD); native_readahead_aux.c:1957-1965; build/m90.log aux compile line has TOY_WIRE_STREAM=1 TOY_WIRE_IDLE=1

### b3 [console]

Test 84 counted 13,784-236,566 GD-call delivery visits per session (ChuChu 19,760, KOF 236,566, POD 82,643, MDK2 17,942, Bangai-O 45,201), but no row gives the session length, so no rate can be derived.

Evidence: D N T SEEK rows, build/review7/heartbeat/test84-deliver.txt

### b4 [console]

Per second of music the games sent KOF 18-51 position commands, Tetsuman 9-10, POD about 5 reads plus 13 KEEP visits, ChuChu 0.15-0.82, Sega GT 0.87, Mr. Driller 0.12-0.16 commands.

Evidence: CD P / CD ST rows over AT/250, build/review7/heartbeat/pergame.txt

### b5 [console]

Mr. Driller is the hard case by command count: 3-6 PLAY, 4-9 position queries, no reads, KEEP or data halts during 74-134 s of music, 203 card blocks of game data per session.

Evidence: Tests 88-90 slots 2/6/0 rows CD P, CD ST, CD C HD, SD BLK

### b6 [console]

While POD reads, its GD calls come about once a frame: without a spare timer its 952 stream waits totalled 14.18 s (14.9 ms each), and such a wait ends at the next call.

Evidence: Test 84 slot 11 W rows (WAIT 0x3B8, WTICK 0xA90DB5, TMR 0); toy_wire_stream.c wire_waited/kui_wire_service

### b7 [inference]

Whether the games make GD calls with nothing pending during music is not measured by any report and no game executable was available.

Evidence: absence of any such counter in Tests 84-90 rows; only driver files provided

### c1 [host-build]

Every native GD call and every SDK SCI interrupt visit runs with SR.BL set and IMASK 15 on one 336-byte resident stack, so today's output (which refuses SR.BL) could not run from either.

Evidence: retail_resident.S .Lirq_mask 0x100000f0 (553) and .Lsdk_sci_mask (846); objdump build/m90/resident-sci.elf at _kui_retail_resident_hook/_kui_retail_sdk_sci_entry; toy_cdda_output.c bus_begin

### c2 [code-reading]

The auxiliary gate sets SR.BL plus IMASK 15 and rejects a nested visit, so the heartbeat cannot run inside the player's visit and make TICK visits.

Evidence: native_readahead_aux_entry.S:192 .Lmask 0x100000f0 and the context-busy reject

### c3 [host-build]

Standard (retail-physical) has no SCI interrupt route; standalone New and compact Background have the SDK SCI route; only compact Background and Standard VMU (retail-boot) have a Maple completion; no production reader owns a TMU.

Evidence: make -n of Makefile.native-standalone-general and Makefile.vmu-native-background-compact (SDK_SCI_ROUTE=1, no TOY_WIRE_TIMER); Makefile.dc sci resident flags; Makefile.vmu-native-vmu-only builds vmu_native_passive.c

### c4 [code-reading]

Native readers never raise a G1/GD DMA completion; only the CE profile raises SYSINTR21.

Evidence: src/core/retail_gd.c:1155-1159; include/kui/retail_gd.h:118-130

### c5 [code-reading]

The SCI route fires only while a card stream runs, stops when the 32 KiB wire ring is full and cannot restart a broken stream, so it is supply, not a heartbeat.

Evidence: retail_async.c kui_retail_async_irq busy test; toy_wire_stream.h KUI_WIRE_RING_BYTES; toy_cdda_aux_card.inc header rule (no card command from an interrupt visit)

### c6 [console]

A borrowed spare timer was found at stream starts in 7 of 8 Test 84 titles (TMU1), none in POD, and TMU2 was never free.

Evidence: W BYTES WTICK TMR rows of Test 84 slots 1-11; toy_wire_stream.c timer_select

### c7 [inference]

The borrowed timer's callback is dispatched by the SDK table; that it runs with BL clear, like the Maple completion, is an inference.

Evidence: kui_toy_wire_timer_callback comment; output skipped_bl 0 at the Maple completion; SCI entry sets BL itself

### a8 [inference]

If the video field is 59.94 Hz of real time, it is about 13,001.6 TMU0 ticks on this console, about 20 ticks shorter than CADENCE, so a field-rate source would be due only every other field where the room rule does not apply.

Evidence: TM/AT in Test 90 (779,316 ticks per second); CADENCE 13,021

### d1 [inference]

Recommended: GD-entry heartbeat at idle calls rate-limited to about 60 Hz, plus a borrowed TMU1 one-shot backstop, with the SCI route as supply; first a read-only console round counting GD-call gaps and timer availability.

Evidence: synthesis of a1-c7

### d2 [host-build]

The worker has 64 bytes of room and the auxiliary 288 bytes in the Test 90 build.

Evidence: sh-elf-nm build/m90/native-worker.elf (__vmu_native_worker_bss_end 0xac1113c0, stack limit 0xac111400) and native-ra-aux.elf (image end 0x8c4277e0, stack bottom 0xac427900)

## The sceptic's verdicts

**Summary.** I checked each claim with my own decoder, models and dry runs in /home/user/K-UI-NeXT/build/review7/heartbeat-check/. I made no edits and no commits; git status is clean.
- The decoder (rows.py) reads STREAM.TXT directly; cost.py, leads.py, gaps.py and t84.py give the console numbers.
- model.py is the host model.
- output_heartbeat.dis is an objdump of the delivered build/m90 worker; I also disassembled resident-sci.elf.
- dry/ holds make -n runs of the Standard VMU, standalone and compact recipes.
- build/m90 was only read: its .kui SHA-256 is still e33fec99.

Result: 26 of the 28 claims hold, five of them with small corrections:
- a1: the heartbeats-per-second range.
- b1: CALLS does not grow while the audio owns the card; it is a running count, not zero.
- c6: TMR records only the last stream start, so 'TMU2 never free' covers eight samples.
- d2: the auxiliary's data page has only 32 bytes left.

b5 is refuted in one element. Driller's session reads about 4,301 sectors through read-ahead windows at boot, not 203 blocks; the hard-case point about music time holds.

b6's 'POD calls once a frame' is not established. Waits most likely begin at SCI-interrupt cuts, so the 14.9 ms mean bounds the call spacing to about 15-30 ms, which may be every other field.

a8 is stronger than the report says, because the console reports support it. In Test 87's two ChuChu sessions with ended plays, the longest wait is exactly two fields (25,984-26,047 ticks). That shows one field is under CADENCE in TMU0 ticks, so the video clock does not share TMU0's offset. In CADENCE-only phases the controller heartbeat already looks every other field.

Omissions that change the design of a music-only heartbeat:
- Any TMU0 rate limit must sit below one field.
- O.last_tick is stored before bus_begin, so calls refused for SR.BL or G2 DMA consume heartbeats.
- A play needs 2-3 heartbeats to prime, plus 2-3 to wipe a new ring, within the player's 1 s hold.
- Spare-timer availability in the Tests 85-90 games is unmeasured, the audio stream already borrows that timer, and Test 81's known limits for the borrow remain open.
- PIPE CALLS and D N show 10^5 calls per session in several games, far beyond the command counts, but idle cadence is still unmeasured.
- KOF's masked time per second of music is about 95 ms.
- The 215-game count has no heartbeat-source gate.
- On the Standard route a lease would also need its own SCI route.

Not established: any game's idle GD-call cadence during music, and timer availability in the Tests 85-90 games. No game executable is on this machine.

**Omissions the sceptic found.**

- (a)/(d) [console + code] The question the report left open is answered by the reports. Test 87's two ChuChu sessions with ended plays show a longest wait of exactly two fields (25,984-26,047 ticks); no other session does. This shows that one field is under CADENCE (13,021) in TMU0 ticks, and that in CADENCE-only phases (a finished play, a tail) the controller heartbeat already looks only every other field. Any TMU0 rate limit for a new source must sit below one field.

- (a) [code] Starting a play needs a burst of heartbeats. Priming needs about 4,064 frames (MANATEE 2) or 4,410 (MANATEE 1) at no more than 2,048 a heartbeat (about 1,840 under KOF's card cap); the first heartbeat also brings in only a PIO block. A newly placed ring first needs 2-3 heartbeats to wipe (1,024 words each). The player holds the drive for at most 1 s (KUI_TOY_CDDA_HOLD_TICKS). A source with gaps of a few hundred ms would lose the start of the music, or start it late against the game's clock.

- (c)/(d) [code] The due bookkeeping stores O.last_tick = now before bus_begin. A heartbeat refused for SR.BL or a G2 transfer therefore consumes its slot. A GD-entry or timer source that sometimes arrives with BL set would starve valid heartbeats for up to CADENCE, and skipped_bl would stop being 0.

- (b) [console] Calls far outnumber commands, at least while games read:
  - In Tests 85-90, PIPE CALLS counts pumps only, so it is a lower bound on calls made with a window open. It reaches 102,022-109,733 for KOF, 118,207 for Jet Coaster and 159,821 for Nasubi.
  - Test 84's D N reaches 236,566 calls per session.
  - Test 84's round asked for 'a few minutes' per game. If the sessions were 10 minutes or less, the session averages were at least about 23 (Evo2) to 394 (KOF) calls a second.
  
  Whether those calls continue while music idles remains unmeasured.

- (b) [console] Driller's session data are about 4,300 sectors served from read-ahead windows (AHEAD OS 4,301), plus 203 low-reader DMA blocks. They are identical in Tests 88-90, so all of them come at boot and menus. The hard case concerns music time only.

- (c) [code + console] Spare-timer availability in the Tests 85-90 games is entirely unmeasured: the W rows are compiled out under CARD. The audio's own stream already borrows the spare timer for its waits (toy_cdda_take_over passes kui_toy_wire_timer_callback, with TMU2 tried first), and its timer mode is never reported. Test 81's known limits 2-3 (a title's plain-counter timer can be armed or stopped by the borrow) and finding 5 (TMR records only the last start) remain open.

- (a) [console model] KOF's masked time per second of music is about 94-95 ms (1.58-1.60 ms x 59.3-59.5), not 61-83 ms. The AT-based figure includes paused time. ChuChu, Driller and Tetsuman are about 73-80 ms and POD about 64 ms.

- (d) [code] The 215-game music-only-lease count (gates.json) includes no gate for any heartbeat source. A TMU borrow also needs the live VBR to equal the admitted one, plus a stopped timer with no priority and a default-holding entry. A GD-call source needs an idle-call cadence. The 215 is an upper bound before the heartbeat's own conditions.

- (c) [code] The resident already has a tail that runs code after the lock is released, in the caller's own SR and context: CE's .Ldeferred_call and the native PIO-stream .Lnative_pio_return in retail_resident.S. It is a model for a BL-clear GD-exit call site, although it runs on the caller's stack, not a private one.

- (c) [host build + code] On the Standard route the resident has no SCI interrupt route. The audio could then come only from one PIO block a heartbeat: 512 B at 60 Hz is about 30 KB/s against the 176 KB/s needed. A music-only lease must therefore bring the SDK SCI route (a standalone-like resident), not only a heartbeat.

- (d) [host build] Dropping the CD T study frees more than about 192 bytes: the delivered worker's _timers alone is 244 bytes of code, plus 60 bytes of state (timer[3], first[2], timed) and the row's code.

- (d) [AGENTS.md] A measurement round is a module-only delivery. It needs check_gui_lines.py --installed-has, a README that asks the owner to confirm the Diagnostics page's first line, and a manual-copy ZIP; its instrumentation commit must stay separate from evidence commits. Main's VGA stage remains embedded, and make test-game-vga applies to a changed native reader even though VGA is not being console-tested now.

- Not analysed, inference only: the SDK interrupt table that the SCI family admits presumably also carries the Holly level-6, 4 and 2 entries (by the same +0x1C0 + INTEVT/8 formula). A chained entry there would be a vblank-rate source using the table the lease already proves, but it would wrap the game's own handler. No reader does this, and I did not verify that the SDK dispatches those interrupts through the table.

### a1: holds

[console] I decoded the reports myself with build/review7/heartbeat-check/rows.py, reading STREAM.TXT directly, and cost.py. The 20 reports of Tests 87-90 that took audio give: mean bus window 1.06-1.60 ms; longest 3.14-3.41 ms; 2.85-3.55 visits per card heartbeat; 0.277-0.379 ms a visit; about 2,950 B a heartbeat (POD 2,484-2,516, Nasubi 3,220, Sega GT 3,010). [code] bus_begin ORs 0xF0 into SR and bus_end restores it (toy_cdda_output.c:1384-1411).

Correction: Heartbeats per second of music, counted from the KiB taken, are not 59.5-59.9 throughout. They are 59.3-59.8 in KOF, ChuChu, Driller and Tetsuman; 58.6 in Sega GT; 54.8 in Nasubi; 70.1-71.0 in POD. POD's rings ran dry, so the KiB taken undercount its music time; by the driver's count (AT) POD is 59.8-59.9 a second.

### a2: holds

[host model, my model.py] Reproduced: fixed part 0.254-0.370 ms; 0.306-0.382 us a byte with PIO excluded; KOF PIO 0.198-0.209 ms a heartbeat. [code] Caveat on what the split means: in kui_toy_cdda_card_heartbeat, B.elapsed (summed into CD C TICK) is measured before each round's take(), so the last take of every heartbeat is outside TICK. That last take is an ADPCM encode and G2 store of up to 1 KiB. The 'fixed' part therefore includes one take, and the per-byte figure covers n-1 takes for n visits. This is a bias in the decomposition, not an arithmetic error.

### a3: holds

[code] toy_cdda_output.c:154-155, 188, 1013, 1427-1441. In toy_cdda_card.c the card loop breaks once elapsed plus round_longest exceeds 2,344 ticks. [host build] My objdump of build/m90/native-worker.elf _kui_toy_cdda_output_heartbeat shows these literals: 0xF9A4 (-1628); 0x2C80 (13020-1628, the compiler's folded range test); 0x32DC (13020); 0x231 (561 = 241+64+256); 0x372 and 0x3D09 (882 and 15625). Notes on the room rule: it also fires in the OFF and PRIME phases. Its 256 frames are measured below the fill target (frames-305), not the plane. It never applies to a finished play or a tail.

### a4: holds

[code] place() under SPARE: frames = 0x18000 - base - 64. That gives 8,128 at 0x16000 (MANATEE 2) and 12,224 at 0x15000 (MANATEE 1 and every non-MANATEE 2 family). most = frames - MARGIN(241) - EDGE(64), so 7,823/11,919 frames = 177/270 ms. A look with ahead < 241 counts an underrun and restarts the ring (not once the play is finished). The reports' CD O N field shows 8,128 and 12,224.

### a5: holds

[host model on console rows, my leads.py] Recomputed with wait + (lead-241)/44.1:
- Driller L2 4,851-4,864: 121 ms.
- KOF L2 5,709: 141 ms (its other reports give 162-209 ms).
- Tetsuman L2 5,448 with a 22.4 ms wait: 140 ms.
- Sega GT L2 6,816: 166 ms.
- KOF LD 1,614: 48 ms.

ChuChu had LD 0-226 and POD LD 0, with waits of 22.7-33.3 and 30.2-30.6 ms. Their dry rings follow the game's reads: ChuChu RD 2 and HD 2; POD RD 594-596 and HD 73-74; Test 87 finding 11. Caveats: the model uses the session's longest wait, not the wait before the worst look. ChuChu's 33.3 ms waits are not card-related (see a8).

### a6: holds

[host model] My own cap model (model.py) independently gives:
- 100% supply up to a 40 ms gap;
- 87-100% at 46 ms;
- 67-77% at 60 ms;
- 40-46% at 100 ms;
- a capped window of about 2.8-3.2 ms.

Caveats:
- The caps are code constants (FILL_FRAMES 2,048, the 2,344-tick card window, 1 KiB a visit), not hardware limits, so this describes today's code.
- PIO is held at its 60 Hz value per heartbeat. KOF breaks about 8.6 times a second, so longer gaps would need proportionally more PIO and leave its stream stopped longer. KOF would fall below the model.
- The 32 KiB stream ring (about 180 ms of audio) only binds above about 170 ms.

### a7: holds

[console] In all 28 output reports of Tests 85-90:
- SKIP is 0.
- LOST>>24 (stack) is 0.
- 'why' is 0, 4 (Bangai-O, Jet Coaster) or 5 (Test 85 ChuChu/KOF ring), never 8.

[code] Caveat: after a clock-loss stop, the next play's start clears O.why (work(): started 0, then rearms/why reset). So the field alone cannot exclude a transient loss. Three facts are consistent with no loss:
- CLK is 0 everywhere.
- TM/AT is 3,117.0-3,117.6 ticks a count in every report with at least 39 s of AT.
- Key-ons equal plays plus restarts in the steady games.

### a8: holds

[console + code] The console reports support this, not only inference.
- Test 87's two ChuChu sessions with ended plays (END 1 and 7): the longest wait between looks is exactly two fields, 25,984-26,047 ticks (gaps.txt).
- Every other report: at most one field (12,992-13,119) or irregular values (17,472-23,935).
- In a finished play or a tail the room rule is off (!O.finished; wanted false), so only CADENCE applies. A field-rate source is then due every other field.
- Two fields at no more than 26,047 ticks puts one field below 13,023.5 TMU0 ticks. That excludes 13,034 ticks (59.94 Hz on TMU0's own slow clock, which would be over CADENCE and never double) and fits 13,001.6.
- So the video field does not share TMU0's -2,475 ppm offset, which the report left open. One console only.

### b1: holds

[code] CALLS = stage_result[NONE][4]. It is incremented in toy_ahead_pump when engine.in_irq==0 (toy_wire_ahead.inc:938). The pump is reached in four places, each only with a window open or just opened:
- toy_movie_ahead :826, after a publish;
- toy_movie_ahead :840, under the idle rule at :838;
- the QUICK path, native_readahead_aux.c:1788-1789 (toy_ahead_plain needs A.variant);
- Toy Commander's MOVIE_AHEAD visits.

toy_cdda_claim returns before all of these (:1672). [console] Driller CALLS 1,311/1,320/1,325.

Correction: CALLS is cumulative: it does not grow while the audio owns the card, rather than 'staying 0'. Driller's identical window counts in every session support 'from boot': OS 4,301, HIT 39, OW 19.

### b2: holds

[code + host build]
- D N T SEEK sits under #if !KUI_TOY_CDDA_CARD (toy_suite_report_save.inc:361-417).
- deliver_calls is counted at native_readahead_aux.c:1956-1965. That is after the claim at :1672, and only for in_irq==0 visits with valid clocks.
- build/m90.log:217 compiles the aux with -DKUI_TOY_WIRE_STREAM=1 -DKUI_TOY_WIRE_IDLE=1.

Tests 85-90 do print counts of particular commands (CD P, PJ, RD, KEEP), but no count of calls.

### b3: holds

[console, my t84.py] D N: ChuChu 19,760; Toy 46,125/66,576; KOF 236,566; Evo2 13,784; Bangai-O 45,201; MDK2 17,942; Omikron 24,256; POD 82,643. [code] Every GD call from sources 0-3 passes kui_retail_async_call and then deliver(), which makes a DELIVER visit; Toy's movie-poll CHECKs are the exception. No row gives a session length. The survey counts (at most 60 a second while the drive plays) give only a minimum play time, so only upper bounds on the rate: KOF at most 1,408/s, ChuChu 449/s, POD 1,346/s.

### b4: holds

[console, recomputed] Per second of AT: KOF PJ 18.4-51.1; Tetsuman 9.0-10.0; POD RD 4.99-5.18 and KEEP 13.2-13.6; ChuChu 0.15-0.82; Sega GT 0.87; Driller 0.12-0.16. Caveats:
- AT spans pauses.
- CD P counts are session totals, including commands outside music.
- Only PLAY/PLAY2/PAUSE/RELEASE, positions answered from a play, reads and KEEP are counted, not the REQ/CHECK/EXEC calls around them.

### b5: refuted

[console + code] The core holds: PLAY 3-6, PJ 4-9, RD 0, KEEP 0 and HD 0 over 74-134 s of music. Driller is the hard case by command count. The block count is wrong. SD BLK counts only the low reader's DMA-received blocks; sci_stream.c counts blocks (:1000) and polled (:720) separately.

Correction: In each of Driller's three sessions the read-ahead windows also served 4,301 sectors: AHEAD OS 0x10CD, EDC 4,643-4,648 verified, X OW 19, identical in Tests 88-90. So the game reads roughly 4,300 sectors at boot and menus, plus 203 low-reader DMA blocks and some PIO blocks, and nothing during music.

### b6: unverifiable

[console] Correct: 952 waits; 0xA90DB5 ticks = 14.18 s; 14.9 ms each; TMR 0; V TMR 0. [code] Without a timer, a wait ends at the first pumping look after its 64-1,024-tick backoff (wire_waited); any GD call with a window open is such a look. [inference] A wait begins where a cut is noticed, mostly in the SCI interrupt visit that answers the overrun (wire_stopped via kui_wire_service), which is unrelated in time to the game's calls. Then the mean wait is the backoff plus the mean time to the next call, which is about half the call spacing for regular calls. That points to about 28 ms, every other field (for example a 30 fps game loop). The spacing would be about 15 ms only if cuts were noticed inside calls.

Correction: The data bound POD's call spacing during reads to roughly 15-30 ms. 'About once a frame' is not established.

### b7: holds

[code + console] No row of Tests 84-90 counts calls during music. Test 84's D N is a session total, and Tests 85-90 compile it out. I searched this machine: the owner's uploads hold only the driver ZIP and three STREAM.TXT files, and the scratchpad drivers folder holds driver images named by SHA-256. No game executable is present.

### c1: holds

[host build] My objdump of build/m90/resident-sci.elf:
- _kui_retail_gd_10f0_hook (the shared .Lgd_common path) ORs 0x100000F0 before testing kui_retail_hook_active.
- _kui_retail_sdk_sci_entry ORs 0x100000F0.
- Both run on KUI_RETAIL_HOOK_STACK-16 = 0x8c007fd0 over a bottom of 0x8c007e80: 336 bytes, one lock.
- [code] Every native layout in retail_loader_layout.h gives the same 352-16 bytes.

Scope: CE and the OCRAM/MMU-buffer profile (Smash/VC2 lines) mask without setting BL. The regular native readers do not.

### c2: holds

[code] native_readahead_aux_entry.S:45-52 ORs 0x100000F0 (.Lmask at :192) and takes .Lreject when the context word is non-zero. toy_cdda_fill also returns when engine.in_irq is set (toy_cdda_aux_card.inc).

### c3: holds

[host build] My dry runs in build/review7/heartbeat-check/dry/:
- Standard VMU (Makefile.vmu-native-vmu-lite-paced, which includes vmu-lite and vmu-only; this is the recipe tools/build_vga_sd.py and the f8807cb policy evidence name for retail-boot) builds vmu_native_passive.c and has no KUI_RETAIL_ASYNC or SDK route.
- Makefile.native-standalone-general: SDK_SCI_ROUTE=1 and no worker.
- Compact Background with MAP160: SDK_SCI_ROUTE=1, DUAL_READERS and the worker.
- TOY_WIRE_TIMER appears only in Toy builds.
- [code] retail-physical uses the synchronous resident for native Standard (native_standard_route.h).

Note: the compact module's second reader (Legacy Y, resident-legacy, built without SDK_SCI_ROUTE) uses its own VBR vectors with a release/rehook trampoline. That trampoline also raises BL.

### c4: holds

[code] In native builds retail_gd.c (around :1155-1159) accepts only the removal of a DMA or PIO callback. DMA-end and drive interrupts are raised only through ce_raise in the CE resident, or drained within the call by the native DMA-stream (OCRAM/VC2) profile.

### c5: holds

[code] The SCI event is a run's end (ERI on overrun) and fires only while a reception is busy (kui_retail_async_irq, kui_retail_sdk_sci_dispatch). wire_arm leaves the stream FULL once less than RUN_ROOM (8 KiB) of the 32 KiB ring is free. A restart needs a PIO read in a TICK visit, and toy_cdda_fill refuses when in_irq is set. Its rate is bursty, roughly one run per several heartbeats in steady play.

### c6: holds

[console] TMR is 1 in 7 titles and 0 in POD. Timer visits (V TMR) are above 0 in those 7 titles and 0 in POD across its 952 waits, so POD had no timer throughout. [code] report.timer_mode is overwritten at every window-stream start (toy_wire_ahead.inc:520), so it records the last start only; Test 81's finding 5 says the same. timer_select tries TMU2 first.

Correction: 'TMU2 was never free' is established only at each title's last window-stream start: eight samples. Whether it was free at other times is not known.

### c7: holds

[code; still an inference for the TMU entries] retail_resident.S:771-773 states that the SDK common ISR calls table entries 'with JSR, IMASK15, BLclear'. That is said of the SCI entries, which sit in the same table as TMU1 and TMU2 (+0x244 and +0x248, from the dispatch formula), so it supports the inference. Test 81's reader lists what the SDK's dispatch saves around a callback as unsettled. No measurement covers the TMU entry.

### d1: holds

[inference] A reasonable recommendation that follows from a and c. It misses four constraints that change its design:
1. A 60 Hz limiter set at CADENCE halves a field-locked source, because CADENCE (13,021) is longer than a field (13,001.6; see a8). The limit must sit below one field, or rely on the room rule.
2. O.last_tick is stored before bus_begin (C source and delivered disassembly). Calls refused for SR.BL or G2 DMA therefore consume the slot and suppress real heartbeats for up to CADENCE.
3. A play needs 2-3 heartbeats to prime, plus 2-3 to wipe a newly placed ring, within the player's 1 s hold (KUI_TOY_CDDA_HOLD_TICKS).
4. A TMU1 backstop inherits Test 81's unresolved known limits 2-3: the borrow can arm or stop a title's plain-counter timer. It also shares the timer with the audio stream's own waits.

### d2: holds

[host build] Worker: bss_end 0xac1113c0 against stack 0xac111400, so 64 bytes; the stack is 3 KiB. Aux: image end 0x8c4277e0 against stack 0x8c427900, so 288 bytes of code room; the stack is 0x700.

Correction: The aux's data page (.context and .bss, which native_readahead_aux.ld requires to end by 0xac422000) ends at 0xac421fe0. It has only 32 bytes of data room, apart from the 288 bytes of code room.
