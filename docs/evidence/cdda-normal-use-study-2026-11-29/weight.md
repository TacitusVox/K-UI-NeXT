# Study `weight`: What the music service weighs, and the room it would have

Returned by workflow run `wf_e261697d-029` (29 November 2026). The reviewer's report, its numbered claims, and an independent sceptic's verdict on each claim, as returned. Paths under `build/review7/` were the agents' working folders and are not committed. Nothing here is a console run unless it says [console].

## The report

## How I checked

I rebuilt everything into `/home/user/K-UI-NeXT/build/review7/weight/`. Sizes come from `sh-elf-size`, `sh-elf-nm --size-sort`, the link maps (my `tools/mapsum.py` and `tools/objdiff.py`), DWARF struct sizes, and the repo's own linked stack checks run on my builds. One fact is a console result, quoted from Test 90's reports. I edited nothing in the repository (`git status` is clean) and left the scratchpad worktrees alone. Each figure is labelled with how I got it: [build] = host build, [code] = code reading, [console], [inference].

**The rebuilds reproduce the delivered bytes [build]:**

| Build | Result |
|---|---|
| Test 90 recipe at HEAD 67aae330, `BUILD_ID=43d9c8be4c02` → `t90/` | `e33fec99…4760`, 348,876 bytes. Every part is byte-identical to `build/m90` (worker, auxiliary, both low residents, stage). |
| The same with `TOY_CDDA_OUTPUT/VOLUME/ADPCM/SPARE=0 TOY_CDDA_SURVEY=1` → `v-survey90/` | `05e0a519…6b5c`, the delivered no-sound module, with 5,152 bytes of worker room |
| Installed recipe at its recorded source e79da8ce (`git archive` into `src-e79da8ce/`) | `09c1480c…481a`, exactly the installed f8807cb16561 |
| Standard, standalone, physical, cdda-toy-raw, cdda-toy-cooked and MDK2 recipes at e79da8ce | `bdc9c9f9`, `8b1c64c0`, `2791f905`, `3356b8cf`, `910e7c78`, `fc0ddf11`: each exactly the installed hash |

The worker compile flags of the installed recipe and of Test 90 are the same apart from the build ID, `KUI_NATIVE_TOY_MOVIE_CAPTURE`, `KUI_NATIVE_TOY_PLAYBACK_CAPTURE` and the `KUI_TOY_*` switches [build].

## (a) Test 90 as linked

**Totals [build]:**

| Part | text | rodata | data | bss | stack | room |
|---|---:|---:|---:|---:|---:|---:|
| Worker (72 KiB span) | 46,580 | 2,516 | 12 | 21,376 | 3,072 | **64** (bss ends 0xac1113c0, stack starts 0xac111400) |
| Auxiliary | 22,468 | 12 | context 1,856 | 2,144 | 1,792 | code 288 of 22,784; context page 32 |
| New low resident | 13,544 + lease 956 + PIO 940 | 364 | 0 | 128 | 352 | 0 below its stack (0x8c007e80–0x8c007fe0); 32 above it to 0x8c008000 |
| Legacy low resident | 13,756 + lease 840 | 492 | 0 | 128 | 352 | 0 |

**Each music part [build: per-object map figures plus switch-off deltas].** I built 25 variants, turning switches off leaf first. The worker/aux/stage columns are what the part adds.

| Part | Worker text / rodata / bss | Aux | Stage | Stack |
|---|---|---|---|---|
| Drive, `toy_cdda_player.o` as linked | 1,838 / 0 / 136 (48 of the 136 are report counters) | 0 | 0 | Runs on the aux's stack, 88 bytes deepest (visit 56 + advance 32) |
| · DRIVE alone | +1,418 in the player, −12 report code / −28 / +112 (+16 fill): **1,504 bytes of room** | 0 | 0 | |
| · KEEP | +212: **224 bytes of room** | 0 | 0 | |
| · the hold, which OUTPUT adds to the player | +212 / 0 / +16 | | | |
| HOOK | +4 (a stub, replaced by the player) / +12 descriptor / 0. No room used (alignment) | **+84 text, +32 context** | +96 (the proof) | |
| ROOM | 0 | No code. Moves 2,304 bytes from the aux stack (4,096 → 1,792) to its code span (20,480 → 22,784) | 0 | |
| Card audio, worker side | `toy_cdda_card.o` 504 (heartbeat 420, track_of 84) / 0 / 32 (`beat`), plus window 64 and tick 56 in `vmu_native_passive.o` | — | +96 (proves the mail) | Card heartbeat 28 |
| Card audio, aux side (`toy_cdda_aux_card.inc`) | — | **+1,888 text, +56 bss** (fill 1,236, halt 168, claim 132, write 84, feed 84, seen 72, plus dispatch/init 112) | | `toy_cdda_fill` 92 of its own |
| CARD and YIELD together, worker | +1,104 / −92 / +1,440: **2,464 bytes of room** | | | |
| YIELD | 0 | +56 | 0 | |
| Mail and sink | bss 1,312 = 44 of protocol + **1,024 sink** + 244 of report counters (168 of them wire counters) | — | | |
| Output, `toy_cdda_output.o` | 6,968 / 67 / 444 (about 196 of the 444 are report or timer-study fields), plus stack_room 52 in passive | The aux is byte-identical with or without the output | 0 | 300 deep behind its gate, which asks for 768 |
| · OUTPUT+VOLUME+ADPCM+SPARE together | +7,232 / −584 / +384: **7,008 bytes of room** (net: drops the 768-byte zeros, adds 660 of report rows) | | | |
| · VOLUME | +232: 224 bytes of room | | | |
| · ADPCM (against 16-bit, both without SPARE) | +524 / +24, including the hand-written coder `kui_toy_cdda_squeeze` (212) and Test 90's timer study `timers` (244 + 60 bss), which is compiled only with ADPCM | | | |
| · SPARE | −424 / −6: it frees 448 bytes of room | | | |

- The low residents are byte-identical in all 26 builds, Test 90 back to Test 66 (sci `9d436f3a`, legacy `d5acbb4c`). The music adds no bytes to them [build].
- From Test 81 (12,160 bytes of worker room) to Test 90 (64), the music line used 12,096 bytes: MIXED_PAD 896, DRIVE 1,504, KEEP 224, CARD+YIELD 2,464, OUTPUT 7,008 [build].
- **New: `TOY_CDDA_SPARE=0` with ADPCM on no longer links.** The worker's bss overlaps its stack by 384 bytes. The 16-bit way (ADPCM=0, SPARE=0) has 160 bytes left at Test 90; the doc quotes Test 89's 96 [build].

**Stack [build, linked checks on my t90 build; console].**
- The worker's private stack is 3,072 bytes. `stack_valid` admits a completion with 256 bytes left.
- The consumer is a 4-byte gate that calls the output only with 768 bytes below it. The output chain is 300 bytes deep (output_heartbeat 112 → fill 56 → card_heartbeat 28 → take 12 → feed 32 → pour 52 → drain 8, including the aux visit gate's 24), 704 clear of the guard (2.35×).
- With no output, the card heartbeat takes 132 bytes below a consumer frame.
- Aux: deepest path 996 bytes, 1,052 with the gate, of 1,776 usable. That deepest path is the movie window's, not the music's.
- Console: all four Test 90 reports say "heartbeats without the stack 0".

**Switch dependencies [code, Makefile and #error lines]:**

`TOY_SUITE_MODE=66 → WIRE_STREAM → CACHED → WORDS → PACE → IDLE → LEAN(OPEN, CLEAN, MSB, QUICK, SWIFT) → STEADY(STAY, LATER, RING) → FLUID(QUIT, HOT, COPY, GAP needs RING, APART) → SEQ → ANY → TITLES → QUERY → TIMER → SAVE (not with WIRE_VMU) → SURVEY_MIXED_PAD → CDDA_ROOM → HOOK → DRIVE → KEEP → {SURVEY, CARD} (both also need MIXED_PAD); CARD → {YIELD, OUTPUT → {VOLUME, ADPCM → SPARE}}`

The C sources add:
- ROOM needs WIRE_STREAM (`native_readahead_layout.h`).
- The aux card audio needs HOOK, WIRE_TIMER, WIRE_CLEAN and `KUI_SCI_STREAM_TOKEN_SLICED`. That last one is 1 only for CE, the Toy pilot and the Toy suite's ASYNC_DEMAND modes, which means Test 66's low reader. The installed New low reader is built without it.
- `toy_cdda_card.c` needs CARD and DRIVE.
- KEEP refuses CE, session controls and GD_LEGACY_STREAM.
- SPARE needs ADPCM.
- CARD needs MIXED_PAD because the second heartbeat site sits inside the mixed-pad sample of the reader-only completion.
- At run time, the play clock needs the SDK TMU0 profile (`kui_toy_pilot_clock_profile`).

**Toy-only scaffolding in Test 90 [build; the totals are sums, inference]:**

| Item | Weight |
|---|---|
| The virtual VMU compiled out (`reader_only()` returns true in every Toy suite build) [code] | −13.1 KB of text (vmu_durable 3,724, vmu_emulation 1,634, vmu_store 1,910, readonly_overlay 2,950, volatile_chain 2,794), −896 bss (overlay_frames) |
| Toy report (`toy_report_*`, plus `report` beyond the installed fault report) | +2,772 text, +1,098 rodata |
| Gesture and mixed-pad sampling | +248 text, +640 bss (chain_frames, which the installed VMU worker has anyway) |
| Terminal return (`native_return_hardware`, plus `toy_return_hardware`) | 932 text |
| Report write path (`persistent_sd_transaction` beyond installed) [inference] | +328 |
| Timer study | Doc: 192 bytes of room net; gross 244 text + 60 bss |
| Report fields inside the music's own state | about 484 bss |
| Report save (TOY_WIRE_SAVE) | Stage only: +6,112 text, +1,048 rodata, +2,176 bss; 0 in worker, aux and residents |
| CD survey (only in the no-sound module) | +1,764 text, +24 rodata, +160 bss |
| `TOY_WIRE_*` stream switches | Not in the production reader in any form. Its aux has a different producer: a block cache via the low reader's fetch/take, with cooperative pump and stream guard. In the aux: Test 66 is 11,816 text (+5,540 over installed, span 0x5000); STREAM adds +6,904 (span 0x7000, cache 192 → 180 KiB); CACHED…TIMER add +1,532 net. Test 81's aux had 0 bytes left before ROOM. Worker report rows: +892 text, +1,252 rodata. |

Without the report items, a VMU-off music worker would have about 6 KB left [inference].

## (b) The installed Background worker

**Recipe at HEAD:** it gives `9dc59fc4…`, 318,060 bytes, not the installed bytes [build]:
- HEAD's makefile defaults to the 160-slot map; the installed reader has 64 slots.
- With `KUI_NATIVE_BACKGROUND_MAP160=0`, the aux, the New low resident, the aux relocations and the VMU profile are the installed bytes.
- The worker still differs by 2 bytes of rodata (`exit_shape_words`), the legacy resident by 4 bytes of strings, and the stage carries Main's VGA catalog.
- Main's shipped VGA reader (`resources/distribution`, `8afd7790`) contains the installed worker, aux, both residents and relocations byte for byte, with a new stage.

**Rooms (installed bytes, from the e79da8ce build) [build]:**

| Span of the 0x47000 lease | Installed f8807cb16561 | Test 90 |
|---|---|---|
| Worker 0x0–0x12000 | Image 49,920 (text 48,320, rodata 1,456); bss 20,352; stack 3,072; **room 384** (the same at HEAD) | **64** |
| Map and region | 64-slot map 1,020 at 0x12000; region 0x12400–0x12B60; **1,184 bytes unassigned** before 0x13000 [code]. With HEAD's 160-slot map: 32 | 32 |
| Aux context page 0x13000 | Exports 64 + context 904: **3,128 free** | 32 free (includes a 2,048-byte CD-EDC table for the window) |
| Aux code | 6,304 of 8,192 (0x14000–0x16000): **1,888 free** | 288 free |
| Aux stack | 4,096. Depth not established: the Toy's bound tool refuses its abandon ↔ retire_spec recursion | 1,792 |
| Arena | **196,608 of read-ahead cache (384 blocks)** | 180 KiB: staging, stream state, buffers, tables, 32 KiB ring |
| New low resident | 32 bytes below its 352-byte stack, whose path needs 340 of 352 (recorded). 0x8c007d00–0x8c008000 is unused in this layout, so up to 800 bytes if the stack moved up as other profiles do | |
| Legacy low resident | 0 | |

**With the music compiled in, without the Toy scaffolding:**
- **Worker: about 11 KB short.** I linked the installed worker's objects with Test 90's three music objects plus 12-byte stand-ins for the 172 bytes of helpers (`exp/link.sh`). The bss ends at 0xac113ea0 against the 0xac111400 limit: 10,912 bytes over, about 11.1 KB with the real helpers, before the call sites [build]. Dropping the report fields and the timer study leaves about 10.3 KB short [inference]. The virtual VMU stays in that worker and the Toy's room came from removing it.
- **Aux code:** HOOK+CARD take 1,972 against 1,888 free, so 84 bytes short (140 with YIELD). That is before any card stream: the Toy's card audio rides the wire stream, which the installed aux lacks. Carrying the stream engine, cursor and glue (about 6.4 KB more) would leave it about 6.5 KB short [inference].
- **Aux context page:** about 3,040 bytes left, or 1,728 if the mail moved there [inference].
- **Low residents:** still 32 and 0 bytes. The Test 66 sliced reader the card audio needs is 772 bytes larger than the installed one; by symbol diff the token, command_ready and fetch account for about 450 of that [inference].

**Main-RAM buffers the music uses now [build, DWARF; code]:**
- Worker bss: mail 1,312 (uncached, on proved cache lines, including the 1,024-byte sink), drive 136, output 444, beat 32.
- Aux: card state 56 (bss) and the player/mail pointers 32 (context).
- In the aux arena: the ring 32,768 at the arena's end, `kui_wire_stream` 1,308, two 512-byte block buffers and 1,536 bytes of CRC tables (16 KiB-aligned), and `toy_wire_keep` 972, of which 768 is the report.
- The ADPCM ring is in sound RAM, the driver's spare 0x16000–0x17FFF (MANATEE 2) or 0x15000–0x17FFF (MANATEE 1), not main RAM. The 2 KiB CD-EDC table serves the window's data sectors; audio blocks are checked by their SD CRC16 [code].

## (c) The other production readers (installed bytes) [build]

| Module | Worker / aux / lease | Room | Could music live there? [inference] |
|---|---|---|---|
| retail-boot.kui (Standard, VMU-lite paced) | 72 KiB VMU worker (text 47,328, rodata 1,348, bss 20,288, stack 4,096) is the whole lease (73,728). No aux, no cache | Worker 512; low resident 96 below a 1,280-byte stack | No: about 11 KB short like the Background worker, and no aux or arena for a card stream |
| retail-native-standalone.kui | None of the three | Low resident 32 below its 352-byte stack | Only with a new lease (roadmap step 6) |
| retail-physical.kui | None; lease 0 | Residents sci 12, scif 496, ide 768, scia 32 | A physical disc's CD audio is played by the drive itself, so it needs none |
| cdda-toy-raw/cooked.kui | CD-music worker at a fixed 0x8cfd0000: text 37,248, rodata 862, bss 14,976, GD stack 4 KiB, stack 8 KiB (bound 4,904) | 64 bytes to its 0x8cfe0000 limit; low resident 160 | It already is one: Toy Commander's exact adapter, which takes the top 64 KiB |
| retail-cdda-mdk2.kui | MDK2 worker at 0x8cfd0000: 18,432 + 548 + 4,352 bss + 8 KiB stack = 31,616 | 1,152 to its 0x8cfd8000 limit; low resident 0 | It already is one: MDK2's exact adapter, which takes 32 KiB |

## (d) The least a music-only lease would need [inference from the linked parts]

| Piece | Code | Data | Stack |
|---|---:|---:|---:|
| What the music adds: drive, card heartbeat, helpers, output without the study, HOOK+CARD aux side | ≈ 9.2 KB + 2.0 KB | ≈ 1.5 KB (2,012 less about 484 of report fields), including the 1 KiB sink | Output 300 (asks 768); player 88 |
| The card stream, the Toy's way: `toy_wire_stream.o` 4,986, word loops 304, aux glue ≈ 600, cursor 442, lib ≈ 330 | ≈ 6.7 KB | ≈ 36.8 KB (ring 32,768, state 1,308, buffers 1,024, tables 1,536, keep without its report ≈ 204) | Aux path ≤ 1,052 |
| Lease skeleton: exports, gate, dispatch/init, context | ≈ 1–2 KB | ≈ 0.9 KB | — |
| **Total** | **≈ 19–20 KB** | **≈ 39 KB** | **≈ 1.5–2 KB** |

That comes to **about 60 KB**, more than half of it the 32 KiB ring. The music's own share is about 13.5 KB, the card stream about 43.5 KB. If a block-by-block reader through the low reader's fetch/take could feed about 345 blocks a second (unmeasured), it would be about 25–28 KB. For comparison, MDK2's exact adapter holds a whole CD-music worker in 31,616 bytes, and the Background lease is 284 KiB [build].

## What I could not establish
- The installed aux's stack depth.
- The installed worker's stack at a would-be heartbeat site.
- The sliced token's own share of the Test 66 low reader.
- The ring size a music-only stream needs.
- Per-game pool sizes, so which pools can spare a lease: they are in neither `games.json` nor `gates.json`.
- A heartbeat source for a lease that has no controller hook.
- Any console behaviour of a rearranged build.

## Scope notes (AGENTS.md and the roadmap)
- Each possible source of room is outside current scope without an owner decision:
  - Taking aux room from the cache, as Test 68 did, changes the accepted Background geometry and needs section 2's linker bounds, relocation/stack checks, allocator and lifetime proofs.
  - A VMU-off-only music worker conflicts with step 5's "beside the virtual VMU".
  - A new music lease is a new reservation, with the same proofs.
- Music adds a dimension to the separate VMU-only, prefetch-only, combined and neither requirements.
- A module for normal use needs an explicit staged replacement, GUI admission and `check_gui_lines`.
- The console measurement checkpoint means one behaviour change per commit.
- Main's VGA stage stays in every build. No VGA testing is implied.

## Files (all under `/home/user/K-UI-NeXT/build/review7/weight/`)
- **Scripts:** `tools/recipe90.sh`, `tools/variants.sh`, `tools/others.sh`, `tools/room.py`, `tools/table.py`, `tools/objdiff.py`, `tools/mapsum.py`, `exp/link.sh`.
- **Builds:** `t90/`, `v-*/`, `bg-f8807cb/`, `bg-head-map64/`, `bg-5032d31/`, `src-e79da8ce/build/{bg,std,standalone,native-compat-toy-raw,native-compat-toy-cooked,native-compat-mdk2,retail-physical}/`.
- **Logs:** `logs/`.

**Exact commands:**
```
build/review7/weight/tools/recipe90.sh 43d9c8be4c02 build/review7/weight/t90 retail-toy-test-90.kui
build/review7/weight/tools/variants.sh
(cd build/review7/weight && python3 tools/table.py t90 v-nooutput v-nocard v-nokeep v-nodrive v-nohook v-noroom v-nomixed v-nosave v-notimer)
make -f Makefile.vmu-native-background-compact BUILD_ID=f8807cb16561 BUILD=build/review7/weight/bg-f8807cb build/review7/weight/bg-f8807cb/retail-native-dual.kui
git archive e79da8ce | tar -x -C build/review7/weight/src-e79da8ce
(cd build/review7/weight/src-e79da8ce && make -f Makefile.vmu-native-background-compact BUILD_ID=f8807cb16561 BUILD=build/bg build/bg/retail-native-dual.kui)
build/review7/weight/tools/others.sh
(cd build/review7/weight/src-e79da8ce && source /home/user/K-UI-NeXT/.deps/kos/environ.sh && make -f Makefile.dc retail-physical BUILD_ID=f8807cb16561 KUI_RETAIL_LOW_RESIDENT=1 KUI_RETAIL_STARTUP_TRACE=0 KUI_RETAIL_SONIC_STACK_TEST=0 KUI_GENERAL_SCI_RESUME_FIX=1 KUI_RETAIL_NATIVE_DISC_CHECK=1 KUI_RETAIL_NATIVE_DRIVE_STATE=1)
python3 -I tests/test_toy_cdda_card_linked.py build/review7/weight/t90/native-worker.elf build/review7/weight/t90/native build/review7/weight/t90/native-ra-aux.elf
python3 -I tests/test_toy_cdda_stack_bound.py build/review7/weight/t90 --player build/review7/weight/t90/native-worker.elf build/review7/weight/t90/native _kui_toy_cdda_player_visit
build/review7/weight/exp/link.sh
```
All of these need `.deps/sh-elf/bin` on PATH.

## Its claims, as stated for the sceptic

### R1 [host-build]

Test 90's recipe rebuilt at HEAD 67aae330 with BUILD_ID=43d9c8be4c02 reproduces the delivered module e33fec99 (348,876 bytes) and every part in build/m90 byte for byte; the no-sound recipe reproduces 05e0a519 with 5,152 bytes of worker room.

Evidence: build/review7/weight/t90 and v-survey90; sha256sum and cmp against build/m90 and docs/evidence/cdda-background-test-90/retail-toy-test-90-no-sound.kui

### R2 [host-build]

The installed Background recipe at its recorded source e79da8ce reproduces the installed module 09c1480c (290,104 bytes) exactly; the Standard, standalone, physical, cdda-toy-raw/cooked and MDK2 recipes at e79da8ce reproduce bdc9c9f9, 8b1c64c0, 2791f905, 3356b8cf, 910e7c78 and fc0ddf11.

Evidence: build/review7/weight/src-e79da8ce/build/*; logs/others.out; hashes against docs/evidence/native-shared-f8807cb/delivery.json

### R3 [host-build]

At HEAD the installed recipe gives 9dc59fc4 (318,060 bytes), not the installed bytes: it defaults to the 160-slot map; with MAP160=0 the aux, New low resident, aux relocs and VMU profile equal the installed bytes, while the worker differs by 2 bytes of rodata, the legacy resident by 4 bytes of strings, and the stage by Main's VGA catalog.

Evidence: bg-f8807cb, bg-head-map64 vs src-e79da8ce/build/bg; tools/objdiff.py on the maps

### R4 [host-build]

Main's shipped distribution Background reader (resources/distribution, 8afd7790) contains the installed f8807cb16561 worker, auxiliary, both low residents and relocations byte for byte, with a different stage.

Evidence: byte search of the e79da8ce-built parts in resources/distribution/apps/games/retail-native-dual.kui

### A1 [host-build]

Test 90 worker as linked: text 46,580, rodata 2,516, data 12, bss 21,376, stack 3,072; bss ends 0xac1113c0 against a stack limit of 0xac111400: 64 bytes of room.

Evidence: sh-elf-size -A and sh-elf-nm on build/m90/native-worker.elf

### A2 [host-build]

In the Test 90 worker, toy_cdda_player.o takes 1,838 text and 136 bss; toy_cdda_card.o 504 text and 1,344 bss (mail 1,312 + beat 32); toy_cdda_output.o 6,968 text, 67 rodata and 444 bss.

Evidence: tools/mapsum.py on build/m90/native-worker.map

### A3 [host-build]

Worker room used per switch: DRIVE 1,504, KEEP 224, CARD+YIELD 2,464, OUTPUT with VOLUME/ADPCM/SPARE 7,008 (VOLUME 224 of it), MIXED_PAD 896, HOOK 0, ROOM 0, SAVE 0, for 12,096 bytes from Test 81's 12,160 to Test 90's 64.

Evidence: tools/table.py over v-nooutput, v-nocard, v-nokeep, v-nodrive, v-nohook, v-noroom, v-nomixed, v-nosave, v-novolume

### A4 [host-build]

Aux-side costs: HOOK adds 84 text and 32 context; CARD 1,888 text and 56 bss; YIELD 56 text. ROOM adds no code but moves 2,304 bytes of the private stack (4,096 to 1,792) into the code span (20,480 to 22,784). The aux is byte-identical with or without OUTPUT, VOLUME and ADPCM. Test 81's aux had 0 bytes of code room before ROOM.

Evidence: tools/objdiff.py on native-ra-aux.map pairs; sha256 of native-ra-aux.bin across variants

### A5 [host-build]

The two low residents are byte-identical in all 26 builds (Test 90 and every variant back to Test 66): the CD music adds no bytes to them.

Evidence: sha256sum of resident-sci.bin and resident-legacy.bin in t90 and v-*

### A6 [host-build]

Stage: HOOK adds 96 bytes of text and CARD 96 (the proofs of the player and the mail); TOY_WIRE_SAVE adds 6,112 text, 1,048 rodata and 2,176 bss to the stage only.

Evidence: stage.elf .text/.rodata/.bss across variants (tools/table.py st_* columns)

### A7 [host-build]

With ADPCM on, TOY_CDDA_SPARE=0 no longer links at Test 90: the worker's bss overlaps its stack by 384 bytes. SPARE itself saves 424 text and 6 rodata.

Evidence: logs/v-nospare.log ld error; v-nospare/native-worker-measure.elf relinked with --noinhibit-exec

### A8 [host-build]

ADPCM, against 16-bit samples (both without SPARE), adds 524 text and 24 rodata. That includes the 212-byte hand-written coder kui_toy_cdda_squeeze and Test 90's 244-byte timer study, which is compiled only under ADPCM. The 16-bit way has 160 bytes of worker room at Test 90 (the doc quotes Test 89's 96).

Evidence: objdiff v-nospare measure map vs v-noadpcm; room.py on v-noadpcm

### A9 [code-reading]

The mail block is 1,312 bytes: 44 bytes of protocol, a 1,024-byte sink and 244 bytes of report counters (168 of them kui_wire_counters). It lives in the worker's bss, reached uncached by both parts; the stage proves it and hands its address to the aux.

Evidence: DWARF struct sizes from t90 objects; include/kui/toy_cdda_mail.h

### A10 [host-build]

Stack: the output chain behind its gate is 300 bytes deep and is called only with 768 bytes below it (704 clear of the guard, 2.35x); the consumer gate takes 4 bytes; with no output the card heartbeat takes 132; the player visit is charged 88 on the aux stack; the aux's deepest path is 996 (1,052 with the gate) of 1,776 usable.

Evidence: tests/test_toy_cdda_card_linked.py and tests/test_toy_cdda_stack_bound.py run on build/review7/weight/t90

### A11 [console]

All four Test 90 console reports count zero heartbeats refused for lack of stack.

Evidence: docs/evidence/cdda-background-test-90/console-2026-11-28/reports.txt lines 62, 127, 192, 269

### A12 [code-reading]

Every Toy suite build compiles the virtual VMU out (reader_only() returns true under KUI_TOY_SUITE_MODE). Against the installed recipe's worker, Test 90 drops about 13.1 KB of VMU text (vmu_durable, emulation, store, readonly_overlay, volatile_chain) and 896 bytes of overlay_frames.

Evidence: src/loader/vmu_native_passive.c reader_only(); objdiff t90 vs bg-f8807cb worker maps

### A13 [code-reading]

The aux card audio requires KUI_SCI_STREAM_TOKEN_SLICED, which is 1 only for CE, the Toy pilot and the Toy suite's ASYNC_DEMAND modes. The installed New low reader is built without it. Test 66's low reader is 772 bytes larger than the installed one and its stack moved to 0x8c007e80-0x8c007fe0.

Evidence: src/loader/toy_cdda_aux_card.inc:34; src/loader/sci_stream.h:44-48; resident-sci sizes and symbols in t90 vs src-e79da8ce/build/bg

### A14 [host-build]

The worker compile flags of the installed recipe equal Test 90's apart from BUILD_ID, KUI_NATIVE_TOY_MOVIE_CAPTURE, KUI_NATIVE_TOY_PLAYBACK_CAPTURE and the KUI_TOY_* switches.

Evidence: diff of -D flags for vmu_native_passive.c in logs/bg-f8807cb.log and logs/t90.log

### A15 [inference]

Toy-only items in the Test 90 worker: report code about 2,772 text and 1,098 rodata beyond the installed fault report, gesture and mixed-pad sampling 248 text plus 640 bss, terminal return hardware 932, the timer study, and about 484 bytes of report fields in the music's own state. Without them a VMU-off music worker would have about 6 KB left.

Evidence: objdiff t90 vs bg-f8807cb and per-switch deltas; total by summation, not built

### B1 [host-build]

Installed (f8807cb16561) rooms: worker 384 bytes (3,072-byte stack); aux context page 3,128 free; aux code 1,888 free of 8,192; aux stack 4,096; cache 196,608 bytes (384 blocks); New low resident 32 bytes below its 352-byte stack; legacy 0.

Evidence: tools/room.py on src-e79da8ce/build/bg

### B2 [code-reading]

In the installed 64-slot lease, 1,184 bytes between the region's end (0x12B60) and the aux (0x13000) are assigned by no layout header; with HEAD's 160-slot map, 32 remain.

Evidence: include/kui/vmu_native_background.h at e79da8ce and HEAD

### B3 [host-build]

Linking the installed recipe's worker objects with Test 90's three music objects (and 12-byte stand-ins for the 172 bytes of helpers) puts the bss end at 0xac113ea0 against the 0xac111400 limit: 10,912 bytes over, about 11.1 KB with the real helpers, before any call sites.

Evidence: build/review7/weight/exp/link.sh, installed-plus-music.elf and .map

### B4 [inference]

Without the report fields and the timer study the installed worker would still be about 10.3 KB short: the music cannot sit beside the virtual VMU in the 72 KiB worker as built.

Evidence: B3 less about 484 bytes of report bss and about 304 bytes of study

### B5 [inference]

The music's aux side (HOOK+CARD 1,972, YIELD 56) exceeds the installed aux's 1,888 bytes of code room, and it depends on the Toy wire stream, which the installed aux does not have; carrying the stream would leave about 6.5 KB short.

Evidence: A4 deltas against B1 rooms; the stream sizes from the t90 aux map

### B6 [code-reading]

The card stream's memory in the Toy aux arena: a 32,768-byte ring at the arena's end, kui_wire_stream 1,308, two 512-byte block buffers and 1,536 bytes of CRC tables, and toy_wire_keep 972 (768 of it the report). The ADPCM ring is in sound RAM (the driver's spare 0x16000-0x17FFF or 0x15000-0x17FFF), not main RAM.

Evidence: DWARF from t90/ra/src/loader/native_readahead_aux.o; src/loader/toy_wire_ahead.inc and toy_wire_stream.h; src/loader/toy_cdda_output.c

### C1 [host-build]

Standard retail-boot.kui: its 72 KiB VMU-lite worker is the whole lease (73,728 bytes), with 512 bytes of room and a 4 KiB stack, and no aux or cache; its low resident has 96 bytes below a 1,280-byte stack.

Evidence: src-e79da8ce/build/std ELFs (room.py, nm); docs/evidence/native-shared-f8807cb/five-vmu-layout.json

### C2 [host-build]

The standalone and physical readers have no worker, aux or lease. Standalone's low resident has 32 bytes below its stack; the physical residents have sci 12, scif 496, ide 768 and scia 32.

Evidence: src-e79da8ce/build/standalone and retail-physical ELFs

### C3 [host-build]

The CD-music adapters are fixed workers at 0x8cfd0000. Toy raw/cooked: 37,248 text, 862 rodata, 14,976 bss, 4 KiB GD stack and 8 KiB stack, 64 bytes below its 0x8cfe0000 limit. MDK2: 31,616 bytes in all, 1,152 below its 0x8cfd8000 limit.

Evidence: src-e79da8ce/build/native-compat-*/worker.elf; src/loader/toy_pilot_worker.ld

### D1 [inference]

A music-only lease built the Toy's way would need about 19-20 KB of code, about 39 KB of data (32 KiB of it the ring) and about 1.5-2 KB of stack: about 60 KB. The music's own share is about 13.5 KB; the card stream's about 43.5 KB.

Evidence: sums of the linked sizes in A2, A4, A10 and B6

### D2 [inference]

Without the 32 KiB ring, if a block reader through the low reader's fetch/take could keep up (unmeasured), the lease would be about 25-28 KB; MDK2's exact adapter holds a whole CD-music worker in 31,616 bytes.

Evidence: D1 less the ring; MDK2 worker map

### N1 [inference]

Not established: the installed aux's stack depth (the Toy bound tool refuses its abandon/retire_spec recursion); the installed worker's stack at a heartbeat site; the sliced token's own share of the Test 66 low reader; the ring size music alone needs; per-game pool sizes (absent from games.json and gates.json); any console behaviour of a rearranged build.

Evidence: tests/test_toy_cdda_stack_bound.py failure on bg-f8807cb; corpus file fields

## The sceptic's verdicts

**Summary.** I rebuilt every figure I could in /home/user/K-UI-NeXT/build/review7/weight-check/ and edited nothing in the repository (git status is clean; I left the worktrees and the drivers alone). The rebuilds are independent of the other reviewer's: Test 90 at HEAD, the no-sound module, 13 switch variants, Test 66, Test 82, the installed recipe at e79da8ce, at HEAD with both maps and at Main 3f757bc2, the five other production readers at e79da8ce, and a measurement-only link of the installed worker with the music objects. Almost every number reproduces exactly, so 26 of the 29 claims hold. Three are refuted. R3: the HEAD worker's difference comes from Main's 09b8bdbd and includes a same-size code change. The stage differs by more than the VGA catalog: 4,364 bytes predate the VGA merge. A12: TOY_WIRE_VMU=1 (Test 82) is a Toy-suite build that keeps the virtual VMU, and Test 90 drops about 2.4 KB more worker code than the five VMU objects. N1: the installed aux's stack is bounded by the repository's tool (964 of 4,080), and no abandon/retire_spec recursion exists. Several facts change the answer. retail-physical.kui is the Standard Background-Off, VMU-Off SD reader, not a physical-disc reader. Most CD-music games (271 of 426) route to the no-lease standalone reader. The production aux compile forbids the sliced SCI profile that the card audio requires. The installed aux has spare stack for a ROOM-style code move. D1 leaves out the low-resident change and the game-pool cost of a lease. Scope: the f8807cb16561 console checkpoint and K-UI menu work both need the owner's word. Key files: tools/{r90.sh,variants.sh,others.sh,rooms.py,mapobj.py}, t90/, nosound/, v-*/, bg-head/, bg-head64/, src-e79da8ce/build/*, src-3f757bc2/build/bg64/, exp/inst-plus-music.{elf,map}, logs/.

**Omissions the sceptic found.**

- retail-physical.kui is the Standard reader of SD-card images when Background is Off and Virtual VMU Off. It is not a physical-disc reader (docs/shared-native-cold-cache.md:34 'Ordinary VMU Off'; console-rerun investigation.md 'The Standard route ... loads retail-physical.kui'; Test 84 seq 653-654). Its games need a music service like any other route. Like standalone, it has no worker, aux or lease.

- Final reader per game (games.json route_gui_4d4dcff77494, New with VMU Off): 243 games go to standalone, 28 to standalone with pool overlap, 89 to dual-seeded and 61 to dual-unseeded; 5 are refused. investigation.md finds that none of the 61 dual-unseeded games passes the stage's first steps on the host. Of the 215 games a music-only lease would serve, 125 route to standalone and 90 to the Background reader. So the Background worker's room limits music for at most about 90 games; for most of the 426 the reader is the no-lease standalone, whose low resident has 32 bytes of room.

- The installed aux has spare stack (964 of 4,080 by the repository's tool). A ROOM-style move inside the aux's own 16 KiB span, like Test 84's 2,304 bytes, would give about 4.2 KB of code room without touching the cache. That is enough for HOOK+CARD+YIELD (2,028 bytes), not for the stream. The aux linker script currently allows 0x3900/0x700 only for the Toy span, so this needs a new layout and the proofs of section 2.

- Profile conflict beyond room. Outside KUI_TOY_TEST_BUILD the production aux has '#error ... requires its separate native unsliced SCI profile' if KUI_SCI_STREAM_TOKEN_SLICED is set (native_readahead_aux.c:31-33). The card audio requires TOKEN_SLICED (toy_cdda_aux_card.inc:34). KUI_TOY_WIRE_STREAM fails to compile unless TOY_SUITE_MODE==66 (native_readahead_layout.h:77-79). So the Toy's card path cannot be switched into the installed reader at all: that needs a reader redesign and the sliced low reader (772 bytes larger).

- Test 82's recipe (TOY_WIRE_VMU=1) already pairs the Toy aux and wire stream with the installed VMU worker. It has 384 bytes of worker room and is the precedent for step 5's 'beside the virtual VMU'. With the VMU on, reader_only() is false, so the mixed-pad heartbeat site (inside if(reader_only())) is never reached. Only the split-controller completion site remains, and the stack available there under the VMU path is not known.

- The full report says the TOY_WIRE_* stream is 'not in the production reader in any form'. That overstates it. The production low reader keeps a CMD18 multi-block DMA stream open between calls (sci_stream.c/.h), and the installed aux's producer reads ahead through it with fetch/take. It lacks only the Toy's continuous ring and CRC repair, and it is what D2's block reader would ride.

- D1's lease total leaves out two costs. First, the low-resident change the Toy's way needs (the sliced token; installed and standalone residents have 32 bytes below their stacks, about 800 if the stack moved to end at 0x8c008000 as the MAP128 and GD_VRAM_DMA profiles do). Second, where the memory comes from: a lease is cut from the game's SDK pool (the 284 KiB Background lease is taken from the pool's bottom, and Tokyo Xtreme Racer's 448 KiB pool then fails, per investigation.md). So about 60 KB comes out of game memory, against pool sizes nobody has recorded.

- Scope (AGENTS.md). The Console measurement checkpoint says to keep the delivered f8807cb16561 native candidate unchanged while its console baseline is pending, so step 5 collides with it until the owner lifts it. Step 5's CD-music menu routing and its Diagnostics line are K-UI changes: AGENTS.md excludes menu work unless authorized, and a K-UI build needs check_gui_lines and an entry in gui-lines.json.

- Two small precision points. The study's 60 bytes of state are in every OUTPUT build, the 16-bit way included. round_longest in the mail is functional, not only a report counter.

### R1: holds

Host build. I rebuilt Test 90's recipe at HEAD 67aae330 with BUILD_ID=43d9c8be4c02 into build/review7/weight-check/t90. It gives e33fec99, 348,876 bytes. cmp finds native-worker.bin and .reloc, native-ra-aux.bin and .reloc, resident-sci.bin, resident-legacy.bin, stage.bin, vmu-sd-profile.bin, worker.bin and both ELFs identical to build/m90. The no-sound recipe (OUTPUT, VOLUME, ADPCM, SPARE=0, SURVEY=1) gives 05e0a519, 343,020 bytes, the same bytes as the evidence file. Its bss ends at 0xac10ffe0 against a limit of 0xac111400: 5,152 bytes.

### R2: holds

Host build. I ran git archive of e79da8ce (tree a0e4108e, the source_tree in delivery.json) into my own folder and built every recipe there. Background gives 09c1480c, 290,104 bytes. vmu-lite-paced gives bdc9c9f9 (retail-boot.kui), standalone 8b1c64c0, toy-raw 3356b8cf, toy-cooked 910e7c78 and MDK2 fc0ddf11 (both using build_native_cdda_compat.py's flags). Makefile.dc retail-physical, with build_universal_loader.py's NATIVE_FLAGS, gives 2791f905. Each matches delivery.json's all_member_hash_inventory.

### R3: refuted

Host build (bg-head, bg-head64, and src-3f757bc2/build/bg64 in my folder). These parts hold: 9dc59fc4 at 318,060 bytes; MAP160 defaults to 1 when the compact makefile is the entry; with MAP160=0 the aux, aux relocations, New low resident and VMU profile equal the installed bytes; the legacy resident differs by 4 bytes of rodata ('K-UI V3.0.0-rc.1 LAUNCH' against 'V2.0.0'). The attributions for the worker and the stage are wrong in detail.

Correction: Worker: the difference comes from Main's 09b8bdbd (20 Nov, the early-firmware literal-pool exit family). It adds one exit-shape word (2 bytes; rodata goes from 1,456 to 1,460 after alignment) and changes the instruction sequence of kui_vmu_native_passive_arm at the same 48,320 bytes of text. As a result 675 bytes of native-worker.bin and 60 bytes of its relocation file differ. Worker room stays 384. Stage: Main's VGA catalog is not the whole difference. At Main 3f757bc2 (before the VGA merge) the same recipe already gives d9071ff9, 294,468 bytes. Its worker, aux and residents equal HEAD's, and its stage is already 4,224 bytes of text and 136 of rodata larger than the installed stage (09b8bdbd's literal-pool proof among them). The VGA merge adds the remaining 23,624 bytes.

### R4: holds

Host build plus byte search. Inside resources/distribution/apps/games/retail-native-dual.kui (8afd7790, 313,696 bytes) I found the e79da8ce-built native-worker.bin at offset 135232, worker .reloc at 185152, aux at 191200, aux .reloc at 201600, resident-sci at 238272, resident-legacy at 298576 and the profile at 131136. stage.bin is not in it. HEAD's own worker is not in it either.

### A1: holds

Host build. sh-elf-size -A on build/m90/native-worker.elf: text 46,580, rodata 2,516, data 12, bss 21,376, stack 3,072. nm: __vmu_native_worker_bss_end 0xac1113c0 and __kui_native_worker_stack_limit 0xac111400, a gap of 64 bytes.

### A2: holds

Host build. My own map parser on build/m90/native-worker.map gives player 1,838 text and 136 bss, card 504 text and 1,344 bss, output 6,968 text, 67 rodata and 444 bss. nm sizes: kui_toy_cdda_mail 0x520, beat 0x20, kui_toy_cdda_drive 0x88, kui_toy_cdda_output 0x1bc. Card heartbeat 0x1a4 and track_of 0x54; card_window 0x40 and card_tick 0x38 sit in passive.o.

### A3: holds

Host build: my own 13 variants (build/review7/weight-check/v-*). Worker room: nosave 12,160, nomixed 12,160, noroom 11,264, nohook 11,264, nodrive 11,264, nokeep 9,760, nocard 9,536, nooutput 7,072, t90 64; novolume 288. That gives SAVE 0, MIXED_PAD 896, ROOM 0, HOOK 0, DRIVE 1,504, KEEP 224, CARD+YIELD 2,464, OUTPUT 7,008 (VOLUME 224), which sum to 12,096.

### A4: holds

Host build. Aux sections across my variants: nohook to nodrive adds 84 text and 32 context. nocard to noyield adds 1,888 text; the bss section grows 64, of which the toy_cdda symbol is 0x38 = 56 and the rest alignment. noyield to t90 adds 56 text. noroom has a 4,096-byte stack and the same text as nohook (1,792). The linker defsyms move the code span from 0x5000 to 0x5900. The aux sha df275f9f is the same in t90, novolume, noadpcm, noadpcmvol, nooutput and nosound. In nosave the aux code is 20,440 + 12 + 28 = 20,480, exactly the span.

### A5: holds

Host build. resident-sci 9d436f3a and legacy d5acbb4c in all my variants, including Test 66 built with MAP160=1 and Test 82, and in all 26 of the other reviewer's builds. One qualifier: every compared build uses MAP160=1. Test 66 with the 64-slot map gives other bytes (86448f02, d06fa583) at the same sizes.

### A6: holds

Host build. Stage text grows 96 from nohook to nodrive and 96 from nocard to nooutput; YIELD adds 0. From nosave to nomixed the stage gains 6,112 text, 1,048 rodata and 2,176 bss, while the worker, its relocations, the aux, both residents and the profile are cmp-identical. The stage's mail proof is at vmu_native_passive_stage.inc:112 (code reading).

### A7: holds

Host build (v-nospare). ld reports 'Native persistent state overlaps its owned stack': .bss runs over [ac10c200,ac11157f] against .stack at ac111400, 384 bytes over. A measurement relink with --noinhibit-exec gives output.o 7,392 text and 73 rodata, against 6,968 and 67 with SPARE. The bss end is 448 bytes higher.

### A8: holds

Host build (v-noadpcm against the nospare measurement). Worker text +524: output.o +500 (squeeze 212, timers 244, heartbeat +36, pour +12, ring_bytes +4, fill -8) and passive.o +24. Rodata +24 (nothing.1, 32 against 8). The 16-bit way has 160 bytes of room. One nuance: only the study's code is ADPCM-only (#if at toy_cdda_output.c:1063). Its 60 bytes of state (timed, first[2], timer[3]) are in kui_toy_cdda_output in every OUTPUT build, so the output is 444 bytes in the 16-bit way too.

### A9: holds

Code reading plus DWARF (gdb sizeof on my t90 ELF): the mail is 1,312 and kui_wire_counters 168. The fields add up as 44 + 76 + 168 + 1,024. The mail is in the uncached worker bss at 0xac110ce0, and the stage checks it lies in bss on whole cache lines (passive_stage.inc:112). Nit: round_longest (4 of the 244 bytes) is read by the heartbeat's rule for one more visit (toy_cdda_card.c:152), so it is not only a report counter.

### A10: holds

Host build. I ran tests/test_toy_cdda_card_linked.py and test_toy_cdda_stack_bound.py on my t90. Consumer 4 bytes deep; output 300 deep behind the 768-byte gate, 704 clear of the guard words (2.35x); card heartbeat 132 below a consumer frame. Aux 996 deepest (dispatch, toy_movie_ahead, toy_ahead_pump, indirect), 1,052 with the gate, of 1,776 usable. The player is charged 88 (.su: visit 56 + advance 32).

### A11: holds

Console report. I decoded docs/evidence/.../STREAM.TXT again myself with tools/toy_cdda_report.py: 'heartbeats without the stack 0' in slots 0, 1, 2 and 4. The field is skipped_stack, capped at 255 (toy_suite_report_save.inc:293). Slot 3 is a launch record only.

### A12: refuted

Code reading plus host build. Test 90 does compile the VMU out (reader_only() returns true under KUI_TOY_SUITE_MODE, vmu_native_passive.c:337-341), and the five object sizes are right. The word 'every' is false, and the VMU's weight is understated.

Correction: TOY_WIRE_VMU=1 (Test 82's recipe) is a Toy-suite build whose worker keeps the virtual VMU: the makefile filters -DKUI_TOY_% and -DKUI_NATIVE_TOY_% out of NATIVE_FLAGS. My v-t82 links all five VMU objects and has 384 bytes of room; its passive.c flags equal the installed recipe's apart from BUILD_ID. In Test 90 the five objects sum to 13,012 text plus 122 rodata. vmu_native_passive.o also drops functions absent from Test 90 (persistent_storage_guard 384, reader_streaming 120, persistent_lease 108, issued_physical 104, and parts of passive_complete and submit), about 2.4 KB gross, mixed in with Toy additions. Its bss also loses issued_plan and reader_stream (88 bytes) on top of overlay_frames' 896.

### A13: holds

Code reading plus host build. sci_stream.h:44-48 sets TOKEN_SLICED for CE, TOY_PILOT_SHARED_SCI, PILOT_DATA_SCHEDULE_MODE==2, or SUITE_ASYNC_DEMAND; mode 66 reaches ASYNC_DEMAND by way of FRAME_TIMING and VERIFIED_RESUME. The installed resident's sci_stream.o compile line carries no TOY, CE or pilot define. 15,848 - 15,076 = 772; the Test 66 stack is 0x8c007e80-0x8c007fe0. The map size does not change these sizes (HEAD 64 and 160 both give 15,076).

### A14: holds

Host build: diff of the -D, -f and -m flags on the passive.c compile line. Against the installed recipe built at HEAD (MAP160 by default), only BUILD_ID, the two NATIVE_TOY captures and the KUI_TOY_* defines differ. Qualifier: against the installed f8807cb16561 compile itself (e79da8ce, 64 slots), Test 90 also adds KUI_NATIVE_BACKGROUND_MAP160=1.

### A15: holds

Inference, not built; I checked the components by host build. Report code 2,772 text (toy_report_wire 1,532, report +760, short 200, format 152, pause 128) and 1,098 rodata (1,567 - 469). MIXED_PAD's delta is 248 text and 640 bss. Return hardware 704 + 228 = 932. Study 244 + 60. persistent_sd_transaction +328. Report fields come to about 480 (output about 192, drive 48, mail 240). With the 64 already free the sum is about 6.9 KB, or about 6.0 KB if the mixed-pad sampling is kept, which CARD's second heartbeat site needs.

### B1: holds

Host build (my e79da8ce build). Worker bss ends 0xac111280 against 0xac111400: 384, the same at HEAD with either map. Aux context 904 leaves 3,128 of the 4,032-byte page. Aux code is 6,276 + 28 of 8,192. Aux stack 4,096. DATA_BYTES 0x30000 = 384 blocks. New resident: bss ends 0x8c007b80, stack 0x8c007ba0-0x8c007d00. Legacy: 0. five-vmu-layout.json records 340 of 352.

### B2: holds

Code reading of vmu_native_background.h at e79da8ce and HEAD. 0x12400 + 0x760 = 0x12B60; 0x13000 - 0x12B60 = 1,184. With the 160-slot map the region is 0x12880-0x12FE0, and the static assert names 'one spare line' of 32 bytes. No other header I searched assigns the range. I did not trace runtime use.

### B3: holds

Host build. I did my own measurement-only link of the e79da8ce worker objects, Test 90's three music objects and 12-byte shims (build/review7/weight-check/exp/inst-plus-music.*). The bss ends at 0xac113ec0, 10,944 bytes over (the reviewer's link with HEAD 160-slot objects: 0xac113ea0, 10,912). Adding the 160 bytes the real helpers weigh gives about 11.1 KB.

### B4: holds

Inference: B3 less about 0.8 KB is still about 10.3 KB short against 384 bytes of room. Moving the music's bss (about 1.9 KB) out of the worker would not change the conclusion, because about 9.4 KB of its text alone exceeds the room.

### B5: holds

Inference from host-build sizes, as built: 84 + 1,888 = 1,972, and 2,028 with YIELD, against 1,888 free. The stream adds toy_wire_stream.o 4,986, retail_cursor 442 and glue. Two caveats are listed under omissions: the aux's spare stack, and the production #error.

### B6: holds

Code reading plus DWARF (gdb): kui_wire_stream 1,308, toy_wire_keep 972 (report 768); toy_wire_stream.h gives RING 32,768, BLOCK 512 and TABLE 1,536. The offsets come from toy_wire_ahead.inc (ring at DATA_BYTES-RING, 16 KiB-aligned buffers and tables). Under SPARE, place() always uses SPARE_GEN2 0x16000 or GEN1 0x15000 up to 0x18000, in sound RAM.

### C1: holds

Host build (e79da8ce std). Worker 47,328 text, 1,348 rodata, 20,288 bss and a 4,096 stack; bss ends 0xac110e00 against 0xac111000: 512. KUI_NATIVE_VMU_ONLY makes LEASE = WORKER_BYTES = 0x12000. There is no aux ELF. Resident bss ends 0x8c0077a0 against a stack at 0x8c007800-0x8c007d00: 96 below a 1,280-byte stack.

### C2: holds

Host build. The standalone build has only entry, stage and resident-sci; its resident leaves 32 bytes (0x8c007b80 against 0x8c007ba0). Physical residents: ide 768, sci 12, scia 32, scif 496. One correction to the report's (c) table built on this: retail-physical.kui is not a physical-disc reader. It is the ordinary Standard reader of SD-card images with Background Off and Virtual VMU Off (docs/shared-native-cold-cache.md:34; investigation.md; Test 84 seq 653-654). Its games' CD music needs a service too. The row 'played by the drive itself' is wrong.

### C3: holds

Host build (e79da8ce). Toy raw and cooked: 37,248 text, 862 rodata, 14,976 bss, 4 KiB GD stack and 8 KiB stack; worker_end 0x8cfdffc0 against 0x8cfe0000, 64 bytes. MDK2: binary 0x4a80 + 4,352 bss + 8 KiB stack = 0x7b80 = 31,616, with 1,152 to 0x8cfd8000. Wording nits for the report: MDK2 also holds a 4 KiB map page at 0x8cfd8000-0x8cfd9000 (36 KiB in all, not 32). The Toy adapter's 64 KiB lies below the SDK's fixed high scratch at 0x8cfe0000, not at the top of RAM.

### D1: holds

Inference; the arithmetic checks against my host-build sizes. Worker-side music 9,238 bytes; aux 1,972; stream code about 6.7 KB; stream data 36,840; music data about 1.5 KB; skeleton about 1-2 KB code and 0.9 KB data. Total about 60 KB. It leaves out the low-resident change the Toy's way also needs, and where the lease's memory comes from (see omissions).

### D2: holds

Inference: 60 less 32.8 KB is about 27 KB, unmeasured. MDK2's 31,616 is right for its worker and stack; with its map page the adapter reserves 36 KiB.

### N1: refuted

Host build. Its first item is wrong. The rest hold: games.json and gates.json carry no pool sizes (gates.json has only a placement_384k boolean), and no console run exists of a rearranged build.

Correction: The installed aux's stack is bounded by the repository's own tool. tests/test_toy_cdda_stack_bound.py passes on the installed aux built at e79da8ce, at HEAD with either map, and on the other reviewer's own bg-f8807cb: 908 bytes deepest (dispatch, producer, producer_ready, indirect 748), 964 with the gate, of 4,080 usable (4.23x). There is no abandon/retire_spec cycle: retire_spec calls abandon, and abandon calls neither it nor any caller of it (native_readahead_aux.c:342-376).
