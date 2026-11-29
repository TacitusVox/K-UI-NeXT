# Study `reach`: Which games a music-only lease reaches, and which routes and K-UI changes it needs

Returned by workflow run `wf_e261697d-029` (29 November 2026). The reviewer's report, its numbered claims, and an independent sceptic's verdict on each claim, as returned. Paths under `build/review7/` were the agents' working folders and are not committed. Nothing here is a console run unless it says [console].

## The report

## Reach review (key `reach`): CD music counts, heap pools, K-UI routes, what step 5 must preserve

### Summary
- **Counts.** The roadmap's 82, 215 and 211 (with its 46/95/70 split) recompute exactly from the corpus JSON. Two problems:
  - The rows sort the AICADRV game differently: Dreamcast Generator counts as "both" in the 82 row but as AICADRV in the 215 row.
  - The 23 can only be reproduced with a rule I had to reconstruct, and Test 88 has superseded it.
- **Gates.** None of the gates checks whether a game actually asks for CD music. 98 of the 426 games (45 of the 215) have only one short audio track in the high-density area, most likely a separator between data tracks.
- **Pool sizes.** No game's pool size is recorded anywhere in the repository. Nothing measured supports a lease for music alone smaller than 0x47000.
- **Step 5 is not a switch on the installed reader.** The music depends on the Toy test reader:
  - Test 81's card stream, Test 84's hook and the sliced low reader.
  - The auxiliary at 0x7000 with a 180 KiB cache.
  - About 11 KB in the worker.
  
  The installed worker has **384 bytes** free beside the virtual VMU (my build).
- **Out-of-scope work.** Step 5 needs menu changes in `src/core/shell.c` (the owner has excluded menus) and possibly a startup read for the Diagnostics line. It is also subject to the "One K-UI for every thread" procedure.

How I checked, kept apart:
- **host-model**: my scripts over the recorded JSON and logs.
- **code-reading**: reading the tools and sources.
- **host-build**: three builds in my folder, plus reading `build/m90` without changing it.
- **console**: console results only as the docs record them.

No console run, no mutation suite. `git status` is clean. All output is under `/home/user/K-UI-NeXT/build/review7/reach/`.

---

### (a) The counts

**What made them (code-reading).**
- **The corpus.** `tools/kui-library-startup-bundle.py --cd-audio` selected the games. "CD audio" there means any audio track starting at LBA 45000 or later (`peek_cd_audio`, `cdda_tracks`).
- **The gates.** `tools/native_library_sweep.py` produced them (schema `kui.native.library-sweep.v1`, run `bd6f4d69…`):
  - It runs `tools/audit_vmu_native_corpus.py`, which compiles `tools/vmu_native_corpus_probe.c` with `src/core/vmu_native_*.c`.
  - It also runs `tools/native_sci_family_probe.c`.
  - The fields `class`, `now` and `first_refusal` come from its `verdict()`.
- **`music_only_lease`.** No file in `tools/` or `tests/` computes it; its rule exists only in the `about` text of `gates.json` (commit `3ed0ac4a`).
- **`games.json`.** No tool in `tools/` writes its driver families or route column either.

I recomputed everything with `python3 -I /home/user/K-UI-NeXT/build/review7/reach/counts.py`, which asserts both rules on all 426 rows. The other scripts in that folder are `sounding.py`, `crossref.py`, `lists.py` and `recount.py`.

| Roadmap count | Recomputed | Gates and fields it uses |
|---|---|---|
| 82 the worker takes | 82 | `class=vmu_and_new`: every gate passes, in order: extent, driver(=1), layout, heap(=1), slot, call, aligned hooks, release shape, exits, guarded exits, record, placement, transport, live bind. And `sdk_sci_family==1` |
| 56 / 10 / 16 | 56 MANATEE alone (44 with every driver file one of the 27 builds read, two of them Grandia 2 by its embedded copy; 12 named only by the sound library), 10 AUDIO64 alone, 15 both plus Dreamcast Generator (AICADRV+AUDIO64+MANATEE) | Families from `driver_instances`, or `driver_family` when a game has none |
| 23 "sound today" | 23 = 14 + 9 **only under one reconstructed rule**: in the 82, the game carries 2.00.09 `11c89eaa…`, 1.01.3b `906e3b8a…` or 1.01.37 `8631470a…`, and no non-admitted build of the same MANATEE generation. The 9 "beside" are 7 games beside AUDIO64, plus DC Magazine GD Vol 1 and Rune Caster | Simpler rules give 21 or 32; the rule used is not recorded. Superseded since Test 88 |
| 215 lease for music alone | 215 | `sdk_sci_family>=0 && heap==1 && initializer_slot && initializer_call` (0 mismatches). All 215 actually have family `==1` |
| 142 / 29 / 39 / 5 | Matches only if every game carrying AICADRV counts as AICADRV | The 82 row does not sort that way |
| 211 beyond | 46 + 95 + 70: no SCI family when the value is -1; no heap family when heap is 0 (79) or -2 (16); no initializer when the call is missing (45) or both slot and call are missing (25) | The finder's own header says 1 = found, 0 = none, -1 = malformed or ambiguous. Read that way the split is **63 + 78 + 70** (the 17 games at 0 also fail the heap gate) |

**By sound driver** (any AICADRV counted as AICADRV):

| | MANATEE | AUDIO64 | both | AICADRV | VC | total |
|---|---:|---:|---:|---:|---:|---:|
| 426 | 229 | 91 | 82 | 21 | 3 | 426 |
| 82 | 56 | 10 | 15 | 1 | 0 | 82 |
| 215 | 142 | 29 | 39 | 5 | 0 | 215 |
| **133 = 215 − 82** | 86 | 19 | 24 | 4 | 0 | 133 |
| 211 | 87 | 62 | 43 | 16 | 3 | 211 |

**The 133 in the 215 but not in the 82.**
- First refusal: exits 46, placement 35, Maple layout 31, Maple driver 11 (including the three Slave Zero discs at −3, "incomplete"), guarded exits 9, extent 1 (Memories Off 2nd Making Disc).
- Route with GUI `4d4dcff`: standalone 97, pool overlaps the program 28, dual-seeded 7 (Tokyo Xtreme Racer family and Buzz 2000), dual-unseeded 1.
- Samples with four or more HD audio tracks:
  - MANATEE: Virtual-On Oratorio Tangram, Giga Wing, Speed Devils, POD 2, Unreal Tournament, F1 World Grand Prix, Soul Fighter, Seventh Cross Evolution, L.O.L., Incoming, Expendable, Millennium Soldier, Tokyo Xtreme Racer.
  - Both drivers: Centipede, Toy Racer, Walt Disney World Quest, MagForce Racing (US).
  - AUDIO64: Stunt GP, MagForce Racing (PAL). With one HD audio track: Tony Hawk 1/2, Spider-Man, Gauntlet Legends, Buzz 2000.
  - AICADRV: Guilty Gear X and its sample disc, Dreamcast Generator, DC Magazine GD Vol 8.

**What each gate of the 215 checks (code-reading).**
- **SCI family.** `kui_native_sdk_sci_family_find` looks for exactly one reviewed SDK interrupt family in the image: vector fingerprint, common and default handlers, table initializer, or the early family. Its two default SCI callback slots (ERI and RXI) are where the New reader's card interrupts are published. The check is image-only: the vector, slots and VBR are checked live again at run time.
- **heap==1.** `kui_vmu_native_heap_discover` finds one syMalloc tail family (TAIL32 with dispatch table, or DIRECT32).
- **initializer_slot.** An immutable pointer to the heap initializer exists.
- **initializer_call.** `kui_vmu_native_heap_call_discover` proves the one startup call through that slot, with the pool's begin and size.
- **"No controller hook, no exit hooks, no 384 KiB".** These gates are simply not tested; the derivation does not check that a game lacks them. Not tested:
  - the Maple driver and layout, transport model and live bind;
  - the exits and guarded exits;
  - the launch record and the placement gate;
  - the extent (Memories Off fails it);
  - the aligned-hook and release-shape gates, which are unknown for 43 of the 215 that were refused before reaching them.

**What a music-only lease needs that no gate checks.**
- **The GD route.** The player is reached only through the auxiliary's visit hook, which exists only in the test module.
- **A home for the player.** The standalone reader, which serves 97 of the 215 today, has no lease, auxiliary or worker.
- **The driver.** Its spare memory and two free ports, decided at run time. MANATEE has been read (27 builds); AUDIO64 not built (step 4); AICADRV hands every channel out in turn.
- **An allowance of some size.** No placement smaller than the sweep's lease was computed for this corpus.
- **A heartbeat.** Today it comes from the Maple completion, which is exactly the hook dropped (`vmu_native_passive.c:2593` and `:2655`). No record says how often each game makes GD calls.
- **Also unchecked:**
  - audio extents mapped within 160 slots;
  - whether the game ever sends PLAY;
  - K-UI being able to hold the program (10 of the 215 are over 4.9 MB, 4 over 8.6 MB).

**Caveat on every count.** These are upper bounds:
- 98 of the 426 have a single HD audio track of at most 1,000 sectors (11 of the 82, 45 of the 215), most likely separators.
- Omikron has CD tracks but its program has no play reference (Test 84, console).
- The placement gate tests the GENERAL lease, 0x51000, with the top-of-pool (tail) rule. It is not 384 KiB and not the installed reader's 0x47000 bottom placement. That is the same at the candidate's source; the run's actual lease and stage end are not recorded.

---

### (b) Heap pools

**What the corpus records.** Only pass or fail:
- heap: 319 found, 89 none, 18 ambiguous;
- slot: 294; call: 242; placement: 179.

There is no pool address or size, no allocator family and no fixed-arena flag. The probe prints `heap_begin` and `heap_bytes`, but the sweep's `keep` list drops them. The only per-game pool facts in the repository are:
- K-UI's preflight decisions on the 426 at `d41a04f` (`docs/evidence/kui-launch-checks-d41a04f/corpus.txt`): 9 pool too small, 33 pool overlaps the program, 80 ready, 304 unsupported.
- Prose: the pools are either 4 MiB or more, or 512 KiB or less.
- Tokyo Xtreme Racer: its 448 KiB pool (458,752 bytes) is asked for 458,480 bytes at startup, leaving **272 bytes**.

**Where a lease comes from.**
- The stage redirects the initializer slot. After the game's own initializer call, the dual module's installer takes the lease from the **bottom** of the pool: it allocates an upper placeholder, then the exact lower chunk, then releases the placeholder.
  - Code: `KUI_NATIVE_CURRENT_BOTTOM_HEAP`, `src/loader/vmu_native_heap_probe_stage.c:285-292`, `src/core/vmu_native_stage_placement.c:57-75`.
  - Size: the module descriptor's lease (0x47000) plus a 32-byte header.
  - Recorded in `docs/evidence/native-bottom-heap-reservation-2026-10-26.json`.
- Before launch, K-UI refuses the combined module when the pool overlaps the program, or when lease + 32 is more than a quarter of the pool (`games_native_cache.inc:131-134`). The quarter rule uses the module's own lease.
- Alternatives: a reviewed fixed arena, or an arena lease.

**Basis for a lease smaller than 0x47000.** No music-only worker has been measured; roadmap step 6's study has not been done. The nearest records:
1. The lease-size survey of 14 November: world library, top-of-pool rule, six sizes from 284 down to 72 KiB. Only 7 startups depend on the size; 53 are refused at any size.
2. Smaller reviewed layouts exist only for the VMU worker alone: VMU_ONLY 0x1C000 and VMU_LITE 0x12000 (`tools/native_runtime_layout.py`).
3. The exact Toy Commander and MDK2 adapters run their worker at 0x8cfd0000–0x8cfe0000, below a lease end of 0x8d000000, placed by title-specific heap words (`include/kui/native_cdda_compat.h:33-37`).
4. Test 90's own CD-music code, from its link map: 11,301 bytes in the worker (output 6,968+67+444, player 1,838+136, card 504+1,344 including the 1,312-byte shared block). The auxiliary image is 26,592 bytes against the installed reader's 10,400.

**Which of the 215 have a known margin.**

| Group (K-UI preflight) | n | Known |
|---|---:|---|
| Combined module ready | 80 | Passes the quarter rule and placement. The Test 84–90 games ran with the 284 KiB lease (console: ChuChu Rocket, KOF Dream Match 1999, POD SpeedZone, Mr. Driller, Tetsuman, Sega GT, Maken X, Bangai-O, Jet Coaster Dream 2, Nasubi no Heya slowly, MDK2, Omikron). Every other game's margin is unknown until it runs |
| Pool too small | 9 | Tokyo Xtreme Racer (US): no margin; it stays black with the lease (console). Shutokou Battle and Tokyo Highway Challenge: not run. Buzz 2000 ×4 and the two Pro Yakyu Team discs: how much of the pool they use is unknown |
| Pool overlaps the program | 28 | Refused at any size by today's rule |
| Combined discovery refuses | 98 | 79 pass and 19 fail placement at the sweep's lease. Pool sizes unknown |

---

### (c) Routes today and the K-UI side (code-reading)

**Which module a regular game gets.**
- **Standard:**
  - `retail-boot.kui` with Virtual VMU On;
  - `retail-physical.kui` with it Off (`native_standard_route.h:17-19`).
- **Background New (X) or Legacy (Y):**
  - Module: `retail-native-dual.kui`, or `-a1` with VMU On and an A1 game.
  - K-UI's preflight, in order: extent, SDK discovery, the reader admits the proof ("reader too old" otherwise), pool overlap, pool too small.
  - If the combined module is refused, New (X) has the SDK SCI family and the standalone module is installed, K-UI uses `retail-native-standalone.kui`.
  - Otherwise K-UI refuses and names the setting that starts the game.
- **CD music adapters:**
  - Toy Commander: `cdda-toy-raw/cooked.kui`, or the `cdda-native-toy-*` adapters;
  - MDK2: `retail-cdda-mdk2.kui`, or `cdda-native-mdk2.kui`;
  - Windows CE: `ce-cdda-*.kui` (CE path).
- `cd_audio.c` is K-UI's own player for audio CDs and plays no part in game launches.
- `game_launch_settings_file.c` stores the Background reader and CD music together without complaint, but `shell.c:1596-1597` turns that pair back into Standard when it is loaded.

**What "CD music: On" does today.**
- It forces Standard plus the CDDA flag (`shell.c:1688`).
- Only Toy Commander and MDK2 launch. Every other game is refused: "Experimental CD music: unrecognized native runtime; turn CD music Off to launch" (`games_retail.c:1752`). A CDDA launch with any reader other than Standard is refused at `:1146`.
- **With Background New it cannot be set:**
  - turning CD music On switches the reader to Standard;
  - changing Background loading clears CD music;
  - the Advanced Off/New/Legacy row is disabled (`shell.c:4044-4052`, `:4084`).
- The installed reader then answers PLAY as done and stays silent (`:1469`). The test modules play music only because they replace `retail-native-dual.kui` while CD music is Off.

**What step 5 would change in K-UI.**
1. The CD music / Background coupling on the Options page, its status text and the hidden A1/A2 row (`shell.c:1519-1548`, `4036-4084`).
2. A launch flag, and a per-launch CD music record patched into the module, the way the VMU mode record `KUINVM01` is (`games_vmu_card.inc:126-156`).
3. Recognising that the module has the player. The descriptor's flag word must be 0 today (`native_dual_reader.h:56`), so a flag bit there would make the installed K-UI `aaaba0ea` refuse the module.
4. Reasons where no player can run: the standalone reader, pool too small, pool overlap, unsupported, program too large, reader too old, and audio left unmapped (`:1729`).
5. Driver reasons before launch would need new reads of the disc's sound files. For the 16 games that carry two drivers, which one runs is only known inside the reader.
6. The Diagnostics line. If it reports what happened in the game, the reader must write a record and K-UI must read it, either at startup or when Diagnostics is opened.
7. Toy Commander and MDK2 keep their Standard adapters.

**Points that need the owner (scope).**
- Items 1 and 7, and probably 6, are **menu** work.
- Reading the reader's record at boot would be **startup** work.
- **Updater:** none, provided the files keep their existing paths.
- **Branding:** none.
- **One K-UI procedure:** required (`check_gui_lines.py`, record in `gui-lines.json`, `--installed-has` for a module-only test). The CE line shares the CD music branches in `shell.c:1522-1533` and `1676-1683`, and since `d41a04f` a reader that admits more games than K-UI's check must bring its own K-UI.

---

### (d) What step 5 must preserve, and the checks before delivery

**Components to keep.**
- **Installed Background reader.** `retail-native-dual.kui` f8807cb16561: 290,104 bytes, SHA-256 `09c1480c…481a`, payload CRC `9B37B199`, 64-slot map.
  - My build at `e79da8ce` reproduces it byte for byte.
  - Main's RC1 distribution pairs it with an A1 module from 9e3295bcfaec (`a352b5fc…`), not f8807cb's A1 (`f8ad6a52…`).
  - Main `31279870` now ships VGA rebuilds: A2 `8afd7790…` (313,696 bytes) and A1 `ce1e2bbc…`. By Main's record their game-time parts equal the baselines; only the stage changed.
- **The f8807cb16561 cohort.** AGENTS.md says to keep it unchanged while its console baseline is pending.
- **The eleven retained files.** Smash's four modules and two helpers match the distribution exactly. The four CE modules have since been replaced on the CE line (distribution pins `f39ed7df…`, `ac9aa157…`, `3063469f…`, `991e4b9e…`).
- **Smash** `cc81e63ca4d2`, bundle embedded in the GUI.
- **Bindings:**
  - native CDDA: `resources/updater-bindings/native-cdda-manifest.h`;
  - Standard: `aaaba0ea` used the 9e3295bcfaec binding, while HEAD's `tools/build_distribution_gui.sh` links `vga-standard.h`, which admits 5032d31d211d, 9e3295bcfaec, a9b5e77aa222 and f8807cb16561.
- **The 160-slot map:** the GUI line `4d4dcff77494`.
- **The exact adapters:** `3356b8cf…` (Toy raw), `910e7c78…` (Toy cooked), `fc0ddf11…` (MDK2).
- **The SCI read path:** the lost-byte quarantine, same-LBA retry, CMD18 batching and full block CRC (accepted with Smash).
- **The VMU:** 72 KiB worker, 284 KiB lease, 192 KiB cache; physical VMU behaviour; the VGA stage.

**Reader findings (host-build).**
- HEAD's installed recipe with 64 slots and the candidate's label matches the installed auxiliary, SCI resident and observing worker. It does **not** match the native worker (`74c1fdf9` against `22799207`) or the Legacy resident (`75054a38` against `ed50975b`).
  - Every differing worker source changed on Main between `e79da8ce` and `31279870`; nothing differs between Main and HEAD.
  - So the 16 November recipe note's warning still stands for building the reader from this source, though the parts that differ have moved.
- **Test 90's module** differs in every game-time part. Its auxiliary is 0x7000 and its cache 0x2D000, against 0x4000 and 0x30000 installed. Its music path `#error`s without Test 81's stream, Test 84's hook and the sliced low reader (`toy_cdda_aux_card.inc:34`). The sliced reader is on only through mode 66 (`sci_stream.h:7-48`).
- **Worker room:** 384 bytes in the installed worker against about 11.3 KB of player.

**Checks before delivery (AGENTS.md, `gui-lines.md`, roadmap).**
- Name the baseline and the change.
- One behaviour change per source commit, with a console comparison before stacking the next.
- For a changed native reader: merge current Main, then run `make test-game-vga` and `tools/check_native_test_vga.py` on the built module. These are host checks; the owner has excluded only VGA testing on the console.
- Tests against the original executables, with an inventory of full hashes (the 426 programs are not in this session).
- An audit of package and route coverage for shared cold code.
- Production admission against the actual packaged bytes, and `stage_distribution.py --verify-gui`.
- Engine revision 3 in the GUI.
- The One K-UI procedure.
- A manual-copy ZIP: identical `KUI/boot.kui` and `KUI/runtime.kui`, an exact changed/retained inventory, CST filenames, no KUPs, activation records, banks or user data.
- Cold CD/ROOT boot, confirming the GUI and the final module's path, build and CRC.
- Acceptance: launch, music through loading, a save, a power cycle, the reload.

---

### Questions for the owner
1. May the menu change (Options page coupling and reason text)? Or should the player play by default with CD music Off and the menu untouched?
2. Should the Diagnostics line be a launch-time reason only, or the in-game result? The latter needs a write from the reader and a read by K-UI at startup or in Diagnostics.
3. May the f8807cb16561 Background module (and A1) be replaced while its baseline is pending, and which file is the baseline: `09c1480c…` or Main's VGA `8afd7790…`?
4. Which reader files are on the card now?
5. May the test reader's card stream, sliced reader and auxiliary/cache split come into the installed reader, given that the FMV stream reader plan is not approved?
6. With CD music On on a route that has no player: refuse the launch, or launch silent with the reason?
7. Is it confirmed that the host VGA checks stay required?

### What I could not establish
- Which reader and binding files the card holds.
- The sweep's actual lease size and stage end.
- Any game's pool size or margin.
- Which of the 215 actually send PLAY.
- How often each game makes GD calls during play.
- The heap-hook gates for 43 games.
- The original rule behind the 23.
- What the source changes that alter HEAD's native worker and Legacy resident do; I identified them only by file.

### Files
- `/home/user/K-UI-NeXT/build/review7/reach/counts.py`
- `/home/user/K-UI-NeXT/build/review7/reach/sounding.py`
- `/home/user/K-UI-NeXT/build/review7/reach/crossref.py`
- `/home/user/K-UI-NeXT/build/review7/reach/lists.py`
- `/home/user/K-UI-NeXT/build/review7/reach/mapsum.py`
- Builds and logs:
  - `/home/user/K-UI-NeXT/build/review7/reach/installed` (HEAD, 160 slots: `9dc59fc4…`, 318,060 bytes)
  - `/home/user/K-UI-NeXT/build/review7/reach/installed64` (HEAD, 64 slots: `37595dfe…`, 318,092 bytes)
  - `/home/user/K-UI-NeXT/build/review7/reach/src-e79da8ce/build/native-background-compact` (`09c1480c…`)
  - `/home/user/K-UI-NeXT/build/review7/reach/installed.log`, `installed64.log`, `e79da8ce-build.log` in the same folder

Commands, from `/home/user/K-UI-NeXT`:
`PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH make -j4 -f Makefile.vmu-native-background-compact KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561 BUILD=build/review7/reach/installed64 build/review7/reach/installed64/retail-native-dual.kui`

`git archive e79da8ce | tar -x -C build/review7/reach/src-e79da8ce`, then the same make there without `BUILD=`.

`sh-elf-nm -n <dir>/native-worker.elf | grep -E "__vmu_native_worker_bss_end|__kui_native_worker_stack_limit"`

## Its claims, as stated for the sceptic

### a1 [host-model]

music_only_lease equals (sdk_sci_family>=0 && heap==1 && initializer_slot && initializer_call) for all 426; all 215 have sdk_sci_family==1

Evidence: build/review7/reach/counts.py asserts it over docs/evidence/cd-audio-corpus-2026-11-20/gates.json; 0 mismatches

### a2 [host-model]

The 82 are class vmu_and_new: first_refusal null and sdk_sci_family==1

Evidence: counts.py assertion; tools/native_library_sweep.py verdict(); tools/audit_vmu_native_corpus.py GATES order

### a3 [host-model]

By driver: 82 = 56 MANATEE / 10 AUDIO64 / 15 both / 1 AICADRV+AUDIO64+MANATEE (Dreamcast Generator); 215 = 142/29/39/5 only when every game carrying AICADRV counts as AICADRV, so the two roadmap rows sort that game differently

Evidence: counts.py; families from driver_instances, else driver_family; reproduces 229/91/82/21/3

### a4 [host-model]

211 = 46 (SCI -1) + 95 (heap 0 or -2) + 70 (initializer); with the finder's own meaning (only 1 is a family) it is 63 + 78 + 70

Evidence: counts.py; include/kui/native_sdk_sci_family.h return contract

### a5 [inference]

The 23 reproduces as 14+9 only under a reconstructed rule (no non-admitted build of the same MANATEE generation); simpler rules give 21 or 32; the rule is not recorded

Evidence: sounding.py with versions from docs/evidence/cdda-background-test-88/manatee-read.log

### a6 [host-model]

133 of the 215 are outside the 82: 86 MANATEE, 19 AUDIO64, 24 both, 4 AICADRV; first refusals exits 46, placement 35, layout 31, driver 11, guarded exits 9, extent 1

Evidence: counts.py, lists.py

### a7 [code-reading]

No tool in tools/ or tests/ derives music_only_lease or writes gates.json or games.json

Evidence: grep for music_only_lease, route_gui_4d4dcff77494, driver_instances, kui.cd-audio-corpus

### a8 [code-reading]

The corpus placement gate tests the GENERAL 0x51000 lease with the top-of-pool rule, not 384 KiB and not the installed 0x47000 bottom placement; the run's parameters are not recorded

Evidence: vmu_native_corpus_probe.c calls kui_vmu_native_stage_allocation_safe; the audit defaults to GENERAL; the sweep passes no --compact-background-layout (same at e79da8ce)

### a9 [host-model]

98 of 426 (45 of 215, 11 of 82) have a single HD audio track of at most 1000 sectors; the bundler counts any HD-area audio track as CD audio

Evidence: games.json hd_audio_tracks and hd_audio_sectors; kui-library-startup-bundle.py peek_cd_audio

### b1 [code-reading]

No game's pool begin or size is recorded in the corpus; the sweep's keep list drops heap_begin and heap_bytes

Evidence: tools/native_library_sweep.py keep tuple; gates.json fields

### b2 [host-model]

K-UI's preflight refuses the 9 pool-too-small programs (TXR family x3, Buzz 2000 x4, Pro Yakyu Team x2); all 9 are in the 215 and the two Pro Yakyu discs are in the 82, so K-UI gives the combined module to 80 of the 82

Evidence: docs/evidence/kui-launch-checks-d41a04f/corpus.txt crossed with gates.json by crossref.py

### b3 [console]

Tokyo Xtreme Racer's 448 KiB pool is asked for 458,480 of its 458,752 bytes at startup, leaving 272; it stays black with the 284 KiB lease

Evidence: cdda-background-test-84.md and background-launch-checks.md; console Test 84

### b4 [host-build]

Test 90's CD-music code takes 11,301 bytes in the worker; its auxiliary image is 26,592 bytes against the installed 10,400

Evidence: build/m90 link maps via mapsum.py; file sizes of native-ra-aux.bin

### c1 [code-reading]

CD music On forces Standard plus the CDDA flag; any regular game other than Toy Commander or MDK2 is refused; with Background loading New the menu cannot set CD music

Evidence: src/core/shell.c:1688, 4044-4052, 4084, 1596-1597; src/apps/games_retail.c:1146, 1752

### c2 [code-reading]

The dual descriptor's flag word must be 0 for K-UI to admit the module, so a player flag bit there needs a K-UI change

Evidence: include/kui/native_dual_reader.h:38-56

### c3 [code-reading]

The heartbeat runs only from the worker's Maple completion

Evidence: src/loader/vmu_native_passive.c:2593 and :2655

### d1 [host-build]

At e79da8ce this session's toolchain rebuilds the installed retail-native-dual.kui byte for byte (09c1480c..., 290,104 bytes); its worker has 384 bytes free

Evidence: build/review7/reach/src-e79da8ce build; sh-elf-nm bss_end 0xac111280, stack_limit 0xac111400

### d2 [host-build]

HEAD's installed recipe (64 slots) matches the installed auxiliary, SCI resident and observing worker but not the native worker or the Legacy resident; the differing sources all changed on Main

Evidence: build/review7/reach/installed64 hashes; git diff e79da8ce 31279870 and 31279870 HEAD on the worker's sources

### d3 [code-reading]

Test 90's music path requires Test 81's stream, Test 84's hook and the sliced low reader, which is on only through the mode-66 chain

Evidence: src/loader/toy_cdda_aux_card.inc:34; src/loader/sci_stream.h:7-48

### d4 [code-reading]

Main 31279870 ships VGA rebuilds of the readers whose game-time parts equal their baselines; the GUI build script now links vga-standard.h

Evidence: docs/evidence/automatic-vga/production-readers.json; tools/build_vga_sd.py; tools/build_distribution_gui.sh

### d5 [inference]

Which reader files are on the owner's card is not established

Evidence: The Test 90 README allows either file; no log in the repository names it

## The sceptic's verdicts

**Summary.** I checked all 21 claims; two are refuted. I rebuilt the installed reader at e79da8ce in my own folder, and it matches the delivered file byte for byte (09c1480c, 290,104 bytes, 384 bytes free in the worker). My 64-slot rebuild of HEAD matches the other reviewer's part hashes. All other counts, code readings and build figures hold, recomputed with my own scripts.

Refuted:
- a5: two different rules reproduce the roadmap's 23 = 14 + 9, so which games make up the 23 cannot be recovered. Both rules exclude POD SpeedZone, whose music played on the console in Test 85.
- b2: the figure of 80 of the 82 holds only for Test 84's module. With the installed f8807cb16561 module, the same evidence file gives 77; three games are 'reader too old' because the installed module lacks the KUISDP01 and KUIHAP01 capability records.

Most important omission: Test 90's worker has no virtual VMU. Every Toy test build turns it off, which drops about 13.1 KB of VMU code; that is what made room for the 11.3 KB player. With the VMU present, the installed worker has 384 bytes free. The music has never run with the VMU in, and its heartbeat has only run from a Toy-only call site.

Other omissions:
- The installed reader has a 64-slot map, so step 5 has to add the 160-slot map rather than preserve it.
- Pool sizes are recorded for four corpus programs, contrary to the other report.
- Test 90's start-up stop with a VMU inserted, and its doubled card-error rate, are still open.
- A step-5 build from current source would stack several behaviour changes at once.

Evidence classes, kept apart:
- Host model: my scripts over the corpus JSON.
- Code reading: the sources and tools.
- Host build: my two rebuilds, plus reading build/m90 without changing it.
- Console: only as recorded in the docs.

I made no edits in the repository; everything I wrote is under /home/user/K-UI-NeXT/build/review7/reach-check/ (scripts recount.py, sounding23.py and objsizes.py, the two rebuilds, worker-deps-diff.txt). No mutation suite and no console run.

**Omissions the sceptic found.**

- Step 5 room is far worse than '64 bytes left' (host build, link-map comparison by my objsizes.py). Every Toy-suite worker hard-wires reader_only() to true ('removing unreachable VMU code', vmu_native_passive.c:337-341). Test 90's worker therefore drops the whole virtual VMU: vmu_durable 3,724, vmu_emulation 1,748, vmu_store 1,918 and vmu_volatile_chain 2,794 bytes, plus 2,950 of vmu_readonly_overlay's 3,084. That is 13,134 bytes, present in the installed worker. Those bytes paid for the 11,301-byte player. The installed worker has 384 bytes free with the VMU, so a player 'beside the virtual VMU' needs about 11 KB that the 72 KiB worker does not have. That means a layout change, which roadmap section 2 says needs new linker bounds, relocation/stack checks and allocator and lifetime proofs. The music has never been built or run with virtual VMU code present.

- Heartbeat source (code reading). In Tests 85 to 90 the heartbeat ran only from the reader-only branch (:2655), on batches with a port-A pad GETCOND. That branch is compiled only under the Toy switch KUI_TOY_SURVEY_MIXED_PAD; production reader-only (VMU Off) builds have no heartbeat call site. The VMU-On site (:2593) has never executed on a console with the player.

- Capabilities and map (code reading plus a byte scan). The 3 games that are 'reader too old' for the installed module need KUISDP01 and/or KUIHAP01. native_sdk_proof_capability.h says only the compact survey (Toy) stage provides these; the installed and Main VGA modules lack both. The installed reader is also a 64-slot map (kui_native_map_capacity returns 64 for its empty record). Bangai-O, MDK2 and Omikron needed 160 slots on the owner's card in Test 84, so step 5 must add the 160-slot map: it is not a property to preserve.

- Pool sizes ARE recorded for four corpus programs, matched by program SHA-256: Grandia 2 US 0x8c400020 / 12,517,344; Sega Smash Pack Vol 1 0x8c076060 / 16,293,792; Record of Lodoss War US 0x8c59dd00 / 10,887,936 (all three in the 82); Soul Reaver PAL 0x8c33bb80 / 13,386,880. They are in native-structural-corpus-2026-10-25.json, native-structural-heap-2026-10-25.json and native-older-sdk-2026-10-23.json. The 14 November lease-size survey (top rule) also names corpus titles: Buzz 2000 x4 fit at 156 KiB or less; the Tokyo Xtreme Racer family's pool ends inside the stage at every size; the Capcom vs SNK family's pools are smaller than any lease. K-UI's quarter rule would admit a lease of 112 KiB or less for Tokyo Xtreme Racer, whose startup leaves 272 bytes, so it is no safe proxy for a smaller music-only lease.

- The 23 (host model): both reconstructions drop POD SpeedZone, whose music played under Test 85. The roadmap's '23 to 56' reach statement inherits that uncertainty.

- Test 90's console round leaves two open items that bear on step 5 and that the brief's step-5 analysis does not mention. A VMU pushed in at start-up stopped the launch at a check the installed New reader shares; the owner parked it with the VMU work. The CRC-rebuilt card blocks doubled against Test 89 (8.8-12.1% vs 6.0-6.7%) and are not isolated. AGENTS.md says to isolate a regression before stacking, and step 5 brings that card stream into the installed reader.

- Building from current source changes the installed worker and Legacy resident: HEAD's 160-slot installed recipe gives 9dc59fc4, not Main's VGA 8afd7790 (Test 90's summary.txt). A step-5 module would therefore bundle Main's worker changes, the VGA stage, the 160-slot map, the SDK proof and heap capabilities, the stream and cache split and the player, several behaviour changes at once against AGENTS.md's one-change rule. This should be put to the owner as an ordering question.

### a1: holds

Host model, my own script (/home/user/K-UI-NeXT/build/review7/reach-check/recount.py) over gates.json. Both rules, sci>=0 and sci==1 (each with heap==1, slot and call), give exactly the recorded 215, with no difference. Across the 426, sdk_sci_family takes the values 1 (363), -1 (46) and 0 (17). All 215 have 1, and all 17 zeros have heap 0 and no slot or call, so the two readings of the SCI gate cannot differ.

### a2: holds

Host model plus code reading. class=='vmu_and_new' is true exactly when first_refusal is None and sci==1, with 0 differences; first_refusal is None for exactly 82 rows. native_library_sweep.py verdict() returns vmu_and_new when structural_384k_models_passed (no first refusal and probe return code 0) and family==1. The gates are taken in the audit's GATES order. The 82 are a subset of the 215.

### a3: holds

Host model, families taken from driver_instances, else driver_family. The 82 split into MANATEE 56, AUDIO64+MANATEE 15, AUDIO64 10 and AICADRV+AUDIO64+MANATEE 1 (DREAMCAST GENERATOR 51034 U). The 215 split into 142 / 39 / 29, with 5 carrying AICADRV (2 AICADRV+AUDIO64+MANATEE, 2 AICADRV+MANATEE, 1 AICADRV alone). The 426 row's 21 AICADRV also counts both AICADRV+AUDIO64+MANATEE discs as AICADRV, so only the 82 row puts Generator into 'both' (16). The driver_family field alone does not reproduce any row.

### a4: holds

Host model. With SCI<0 checked first, the 211 split 46 / 95 / 70: the 95 are heap 0 (79) and heap -2 (16); the 70 are slot without call (45) and neither (25). The header include/kui/native_sdk_sci_family.h says 1 = found, 0 = no family, -1 = malformed or ambiguous. Read that way (sci!=1 first) the split is 63 / 78 / 70.

### a5: refuted

Host model (/home/user/K-UI-NeXT/build/review7/reach-check/sounding23.py, using games.json and manatee-read.log). Correct parts: 32 of the 82 carry one of the three admitted SHA-256s, 'every MANATEE file admitted' gives 21 (14+7), and no record states the rule. Wrong part: 'only under' the generation rule. A second, simpler rule also gives 14+9.

Correction: At least two rules reproduce 23 = 14 + 9, with different members. The generation rule's 9 include DC Magazine GD Vol 1 and Rune Caster. Rule G counts discs whose every driver is an admitted build (14), plus discs with an admitted build beside another driver family, whatever other MANATEE builds they carry (9). Its 9 are Arabian Nights, Dreamcast Generator, Dreamon 4, Fighting Force 2 x4, SpecOps Omega Squad and The Nomad Soul. So which games make up the 23 cannot be recovered. Both rules exclude POD SpeedZone (1.01.37 + 1.01.40), whose music played on the console in Test 85, and also Bangai-O x3, ChuChu HDR-0039 and ChuChuTentou. Test 88's sentence 'Of the 82 ... 23 carry one of the three' is contradicted by the corpus: 32 do.

### a6: holds

Host model. 215 minus 82 = 133. By driver: MANATEE 86, AUDIO64+MANATEE 24, AUDIO64 19, and 4 with AICADRV (Dreamcast Generator J, Guilty Gear X, Guilty Gear X Sample, DC Magazine GD Vol 8). First refusals: exits 46, placement_384k 35, layout 31, driver 11 (the three Slave Zero discs at -3 among them), guarded_exits 9, extent 1 (Memories Off 2nd Making Disc). GUI routes: standalone 97, standalone(pool-overlap) 28, dual-seeded 7, dual-unseeded 1. I spot-checked every sample title against the 133 with its family and track count.

### a7: holds

Code reading and grep. music_only_lease, kui.cd-audio-corpus, route_gui_4d4dcff77494, new_vmu_off and driver_instances appear in no file under tools/, tests/, src/, include/ or the Makefiles, only in the JSON files themselves. native_library_sweep.py writes only kui.native.library-sweep.v1. The commits 793b615f and 3ed0ac4a added only the data. The history is shallow (root 0b57b24d etc.), so earlier deleted tools cannot be ruled out.

### a8: holds

Code reading plus a host compile in my folder (leasecheck.c built with the audit's geometry_defines). The sweep calls audit_vmu_native_corpus.py with no layout flag, so the GENERAL layout applies. GENERAL gives KUI_NATIVE_RA_LEASE_BYTES = KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES = 0x51000; the compact defines give 0x47000. The probe calls kui_vmu_native_stage_allocation_safe, which places the header at end-(lease+32), i.e. at the top of the pool. The dual reader uses KUI_NATIVE_CURRENT_BOTTOM_HEAP, the bottom rule. The audit, probe, placement and layout sources are byte-identical from 87e380bd (20 Nov) to HEAD. gates.json records neither lease_bytes nor stage_end.

### a9: holds

Host model and code reading. 98 of the 426, 45 of the 215 and 11 of the 82 have hd_audio_tracks==1 with hd_audio_sectors<=1000. In kui-library-startup-bundle.py, peek_cd_audio accepts any control-0 track at LBA>=45000, and cdda_tracks = len(high_density_tracks). That these short tracks are separators is the reviewer's inference.

### b1: holds

Code reading. games.json and gates.json carry no pool field. The sweep's keep tuple omits heap_begin and heap_bytes, which the probe prints from call.entry_begin and entry_bytes. The claim is right as limited to the corpus, but the full report's wider statement 'No game's pool size is recorded anywhere in the repository' is wrong: see the omissions.

### b2: refuted

Record reading of docs/evidence/kui-launch-checks-d41a04f/corpus.txt, crossed with gates.json. Its first run used Test 84's module 4abc63b0cc58: 9 programs are pool-small (Tokyo Xtreme Racer x3, Buzz 2000 x4, Pro Yakyu x2), all 9 are in the 215, and the two Pro Yakyu discs are in the 82. That run's 320 ready launches are 80 programs. The same file has a second run, with the installed f8807cb16561 module.

Correction: With the installed f8807cb16561 module, the same corpus.txt (line 101) answers 308 ready launches, i.e. 77 programs, plus 12 reader-too-old launches (3 programs). background-launch-checks.md:149 says the release module 'is too old for three programs'. My byte scan shows why: the installed 09c1480c module and Main's VGA 8afd7790 carry neither KUISDP01 (the extended SDK proof) nor KUIHAP01 (the heap-tail record). The Test 84, 87 and 90 modules carry both. So K-UI gives the installed combined module to 77 of the 82. The figure 80 holds only for test-stage modules.

### b3: holds

The numbers hold, but the evidence class is wrong. Only the black screen is a console result: Test 84 control 652, under Test 84's module, which takes the same bottom lease (0x47000, 284 KiB) as the installed reader. The 448 KiB pool and the 458,480-byte request are host readings of the program (background-launch-checks.md, cdda-background-test-84.md). The 272 is the reviewer's arithmetic (458,752 - 458,480), ignoring allocator headers. The docs say the failed allocation was not traced on the console.

### b4: holds

Host build reading of build/m90/native-worker.map, by my own parser. toy_cdda_output 6,968 text + 67 rodata + 444 bss; player 1,838 + 136; card 504 + 1,344 (beat 32 + kui_toy_cdda_mail 0x520) = 11,301. native-ra-aux.bin is 26,592 bytes in m90 and 10,400 in my e79da8ce rebuild. Two nuances: kui_toy_cdda_card_window (0x40) and kui_toy_cdda_card_tick (0x38) sit in vmu_native_passive.o and are not counted; and the 11,301 bytes fit only because the virtual VMU code is compiled out (see the omissions).

### c1: holds

Code reading. shell.c:1686-1688: CD music on means STANDARD|CDDA. shell.c:4044-4052: toggling the reader clears CD music, and CD music On forces Standard. shell.c:4084: the Off/New/Legacy row is disabled while CD music is on. shell.c:1596-1597: a loaded CDDA setting forces Standard. games_retail.c:1144-1146 refuses CDDA with any other reader. games_cdda_profile.h binds the profile only to the Toy Commander or MDK2 executable size and CRC (kui_native_cdda_boot_binding), and anything else is refused at :1752.

### c2: holds

Code reading. kui_native_dual_descriptor_valid requires the flags word (p+28)==0, and K-UI uses it via kui_native_dual_descriptor_find (games_retail.c:1315, games_native_cache.inc:122/268, native_background_route.h). The header is identical at aaaba0ea, e79da8ce, Main and HEAD. The loader's own stage also checks it (retail_stage.c:586), so both sides would change.

### c3: holds

Code reading. kui_toy_cdda_consumer_heartbeat is called only at vmu_native_passive.c:2593 and :2655, both inside kui_vmu_native_passive_complete. Nuance: in Toy-suite builds reader_only() is constant true (lines 337-341), so only :2655 can run, gated by the Toy switch KUI_TOY_SURVEY_MIXED_PAD's port-A pad sample. The virtual-VMU site at :2593 has never run in Tests 85 to 90.

### d1: holds

Host build, my own: git archive e79da8ce into build/review7/reach-check/src-e79da8ce, then make -f Makefile.vmu-native-background-compact BUILD_ID=f8807cb16561. The result is retail-native-dual.kui SHA-256 09c1480c...481a, 290,104 bytes, equal to the hash recorded in native-shared-f8807cb/delivery.json. sh-elf-nm gives __vmu_native_worker_bss_end 0xac111280 and the stack limit 0xac111400, so 384 bytes are free.

### d2: holds

Host build, my own: git archive HEAD, KUI_NATIVE_BACKGROUND_MAP160=0 BUILD_ID=f8807cb16561, giving 37595dfe..., 318,092 bytes. native-ra-aux (bcd2d79e), resident-sci (1a9dc592) and worker.bin (5af51f11) equal the installed parts. native-worker (74c1fdf9 against 22799207) and resident-legacy (75054a38 against ed50975b) differ. The stage also differs, and the entry now carries KUIHAP01. All 53 differing dependencies of the native and legacy objects changed between e79da8ce and Main 31279870 and are identical at Main and HEAD (worker-deps-diff.txt).

### d3: holds

Code reading. toy_cdda_aux_card.inc:33-35 has #error unless KUI_TOY_CDDA_HOOK, KUI_TOY_WIRE_TIMER, KUI_TOY_WIRE_CLEAN and KUI_SCI_STREAM_TOKEN_SLICED are set. native_readahead_layout.h has #error on TOY_WIRE_STREAM unless mode 66 with the compact layout. One precision: the sliced reader is also on in CE builds (KUI_RETAIL_CE) and in Toy-pilot SHARED_SCI or DATA_SCHEDULE_MODE=2 builds. For Background readers it comes only through the Toy-suite ASYNC_DEMAND chain, which includes mode 66.

### d4: holds

Record and code reading. production-readers.json lists, for retail-native-dual.kui 8afd7790 (313,696 bytes), preserved parts equal to my e79da8ce rebuild's (aux, worker 22799207, legacy ed50975b, sci, worker.bin). tools/build_distribution_gui.sh at 5032d31d links vga-standard.h (previously installed-standard-9e3295bcfaec.h). Nuance: Main's A1, standalone and retail-boot baselines are the RC1 cohort (ec04bb0b, bcbd183b), not f8807cb16561's delivered f8ad6a52, 8b1c64c0 and bdc9c9f9.

### d5: holds

Inference from records. The Test 90 README tells the owner to keep 'your own file', which may be the f8807cb reader or 'the newer reader with the VGA fix'. No log, report or doc in the repository names which reader, A1 or binding file is on the card; the console reports name only the test module.
