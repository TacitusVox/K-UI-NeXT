<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the per-game triage (batches of up to 20)

Written 19 December 2026 (CST). A study only. Nothing was built for
delivery, and no console run was asked for. Evidence:
[evidence/cdda-per-game-triage/](evidence/cdda-per-game-triage/README.md).

The owner asked whether the per-game work could be done in batches of
about 20 games, tested together, one launch per game. This page sorts
every soundtrack disc not yet heard into what a batch can reach and what
it cannot.

Tags: [code] read in this repository's source at `a93e466e`; [count] a
host count from this step's runs; [record] an earlier document;
[console] the owner's runs; [inference]; [estimate].

## In short

- **The 183 soundtrack discs today** [count, record]:
  - 86 heard with CD music On [console]. The roadmap's 69 of 18
    December, and 17 since: Re-Volt ×3, Marionette Handler 2, UEFA Dream
    Soccer, Expendable (US), Millennium Soldier, and the C-L kits' ten
    (Burrrn, Vanishing Point ×2, Vigilante 8 Second Battle, Disney ×2,
    Lake Masters Pro, Airforce Delta ×2, Deadly Skies).
  - 5 ran and asked for no CD track [console].
  - 17 copies of heard games, expected to play by evidence [inference].
  - 3 in flight in the combined round: Redline Racer, Viva Rock Vegas,
    Shutokou Battle (trial). Not counted as done.
  - **5 batchable** with accepted machinery (category a).
  - **32 need a new mechanism** (category b).
  - **35 are out of reach or shelved** (category c).
- **The honest answer to "20 at a time"** [count, inference]: today only
  5 discs can be fixed by reusing what the console has accepted. Two of
  them need files from the owner first. A batch of 20 is possible only
  after one new mechanism is accepted: a home for the lease outside the
  game's pool. That one mechanism reaches 13 discs, and 7 more with a
  layout rule each.
- **Batch 1** (after the combined round): Jet Coaster Dream (J), MagForce
  Racing (US), Yamazaki (J), Rogue Spear (EU), Looney Tunes (EU). Up to 5
  launches, plus the 17 copies if the owner wants them in the same
  sitting. Expected: 1 to 4 of the 5 play [estimate].
- **Batch 2** (rough): the 13 discs of the "home outside the pool"
  group. It needs a study at max effort, then one RAM-map round, then the
  build. Expected: 3 to 8 of the 13 [estimate].

## Inputs

- K-UI's real production route on the host, at `a93e466e` with the kit L
  fix's K-UI make log: `real_route_prod.sh` with the standard reader
  `78b9fec622e6`, each C-L kit's rows on its own kit reader (kit L as fix
  L1 `c40c5bbee67a`), then `routed.py`. Routed READY: 215 of 426. Every
  row equals the group E round 3 recount at `0bc8f83d` [count:
  `outputs/compare.txt`].
- Each gate of the launch check on its own (`ge_gates`, bits `37FF`,
  lease `47000`), and groups A to F as `groups_today.py` sorts them
  [count].
- The standing from the records: [cdda-finish-roadmap.md](cdda-finish-roadmap.md)
  (18 December), [accepted-progress.md](accepted-progress.md),
  [cdda-group-e-round-1b-port.md](cdda-group-e-round-1b-port.md),
  [cdda-ab-r3-port.md](cdda-ab-r3-port.md),
  [cdda-r3-merge-spec.md](cdda-r3-merge-spec.md),
  [cdda-cl-batch1-port.md](cdda-cl-batch1-port.md),
  [cdda-cl-batch2-port.md](cdda-cl-batch2-port.md),
  [cdda-data-word-round-2.md](cdda-data-word-round-2.md) [record].
- `step0c.sh` was not used: it lacks the R3 and C-L switches and
  under-counts READY by 5 [record: group E round 3 spec, 1].

## 1. Every soundtrack disc not yet heard

The full table, with K-UI's log for each, is
[`outputs/triage.tsv`](evidence/cdda-per-game-triage/outputs/triage.tsv).
"Answer" is K-UI's launch check. "Check" is the first failing gate
[count: `outputs/gates-refused.txt`].

### In flight (3): the combined round

| Disc | Region, product | CRC-32 | Tracks | Answer | What the round does |
|---|---|---|---:|---|---|
| Redline Racer | J, T15002M V1.001 | `48F9DCCB` | 7 | READY on kit L | Fix L1: the stage's family finder gets the loop switch ([diagnosis](cdda-kit-l-redline-diagnosis.md)) |
| Viva Rock Vegas | E, T-45003D50 V1.002 | `148A42B9` | 9 | READER_TOO_OLD | Trial reader V with `TOY_VIVA_START` ([spec](cdda-group-e-round-3-spec.md)) |
| Shutokou Battle (trial) | J, 6107134 V1.002 | `8001924A` | 13 | UNSUPPORTED: SDK not recognized (twin start-up) | The twin start-up row ([spec](cdda-early-sdk-leftovers-spec.md))<br>*Corrected 25 December 2026:* that row alone is not enough. The second copy runs in ordinary play, so the reader needs a row too ([study](cdda-shutokou-trial-study.md)). |

### (a) Batchable (5)

| Disc | Region, product | CRC-32 | Tracks | Answer today | Group |
|---|---|---|---:|---|---|
| Jet Coaster Dream | J, T40902M V1.001 | `8075A988` | 13 | READY, standard | A0: no build |
| MagForce Racing | U, T40208N V1.001 | `FF1143D5` | 9 | READY, standard ("exit rule family 20; data-word proof") | A0: no build |
| Rogue Spear | E, T45002D-05 V1.001 | `6FD4BAEC` | 94 | READY on kit D; reboots after the bootstrap [console] | A1: direct start |
| Looney Tunes Space Race | E, T15108D V1.001 | `645925A3` | 13 | READY, standard; not tried | A1: direct start |
| Yamazaki | J, HDR-0050 V1.005 | `D6A1CBD6` | 95 | READY on kit D; tile picture [console] | A2: memory-fit row |

### (b) A new mechanism (32)

| Group | Discs (region, product, CRC-32, tracks) | First failing check [count] |
|---|---|---|
| B1: a home outside the pool, C's small pools (4) | Shutokou Battle (J, T30801M, `7B126775`, 17); Tokyo Highway Challenge (E, T40201D 50, `B74B25AB`, 17); Tokyo Xtreme Racer (U, T40202N, `F129E73B`, 17); Virtual-On Oratorio Tangram (J, HDR-0040, `BB79F8CE`, 54) | POOL_SMALL: "SDK pool 448 KiB (63 KiB) cannot spare the 284 KiB lease". Every other gate passes |
| B1: a home outside the pool, E2 that pass every other check (9) | Deep Fighter (E, T17704D 05, `A0CB8AAD`; E, T17704D 09, `6244609A`; E, T17704D 18, `2C76F727`; U, T17705N, `B30FAF5A`; 16 each); TrickStyle (E, T-8101D-50, `D5AAE6AC`; U, T-8102N, `F62E4CAC`; 11 each); Test Drive V-Rally (U, T15110N, `4F65A454`, 6); V-Rally 2 EE (E, T15105D 50, `9AD00B70`, 6); Fire Pro Wrestling D (J, T18805M, `BA71A856`, 46) | UNSUPPORTED: SDK not recognized. The start-up call is never made (E2): no pool to lease from |
| B2: E2 with no layout (7) | South Park Rally (E, T-8112D-50, `5577BBF5`; U, T-8116N, `0DE05EEF`; 9 each); Fisheyes Wild (J, T9105M, `84C1BC63`, 17); Reel Fishing Wild (U, T44303N, `E83BBCDA`, 17); Mortal Kombat Gold (E, T9701D, `5E5E3C93`; U, T-9701N V1.006, `8FFA4F89`; U, T-9701N V1.001, `556A02EF`; 49 each) | E2, and the layout fails too |
| B3: pd 2.02 driver (1) | Cleopatra Fortune (J, T16603M, `07C9DEEF`, 37) | No controller driver family (pd 2.02) |
| B4: 9 MB programs (4) | Star Gladiator 2 (J, 6107181, `780DCABA`; J, T1204M, `3235BBF6`); Plasma Sword (E, T7005D 50, `F28415D1`; U, T1207N, `0B9BD71C`); 62 each | POOL_OVERLAP: the pool starts inside the program. On the console, K-UI cannot hold the program whole [record] |
| B5: W and S layouts (3) | Marionette Handler (J, T2201M, `2A88BA17`, 12); Seventh Cross Evolution (U, T41301N, `84379C0C`, 13); Stunt GP (E, T22904D 50, `350C57B6`, 21) | Layout: no route to the start-up (W); the pool takes program data (S) [record: study 1.3]<br>*Corrected 25 December 2026:* the two W games openly call their start-up ([study](cdda-hidden-start-study.md)). The bytes in Stunt GP's pool are code that never runs again, and its controller buffers overlap ([study](cdda-stunt-gp-study.md)). |
| B6 (1) | Virtual-On Oratorio Tangram (U, T13004N, `C1D17DBD`, 54) | No exit rule (a second island), and a 64 KiB pool |
| B7 (2) | 4 Wheel Thunder (E, T-9706D-50, `E20F1DC8`; U, T-9708N, `F2B0FA3C`; 14 each) | Executable extent not proved; layout, call and exits fail too<br>*Corrected 25 December 2026:* three K-UI rows for each disc settle all of it. The odd exits lie in 32 KB the game never uses ([study](cdda-4-wheel-thunder-study.md)). |
| B8 (1) | Sega Dreamcast Browser 2.62 (U, MK-51142, `B1C8A382`, 4) | Layout and the start-up model<br>*Corrected 25 December 2026:* both are real, but the browser never asks for a CD track. No fix would give it music ([study](cdda-dreamcast-browser-study.md)). |

### (c) Out of reach or shelved (35)

| Reason | Discs | Record |
|---|---|---|
| Disc menus start other programs (9) | Sengoku Turb F.I.D, DreamOn 1, DreamOn HW2, Dreamcast Express Extra, Dreamcast Generator (J), Dreamcast Magazine GD Vol 3, 5 and 8, Visual Park | [F-2 study](cdda-f2-handover-spec.md), 8 |
| Fail with CD music Off too (6) | Dorimaga GD Vol 1, DreamOn 4, Dreamcast Generator (US), Panzer Front, Quake III Arena (E, U) | [roadmap](cdda-finish-roadmap.md), Out of reach |
| Own modules (1) | Sega Smash Pack | AGENTS.md |
| Shelved by the owner (6) | Speed Devils (E, J, U), Speed Devils Online, Jet Coaster Dream 2, Freestyle Scooter<br>*Corrected 25 December 2026:* the answer for Speed Devils Online is for its launcher. The game itself is `SDO.BIN`, and K-UI refuses it today ([study](cdda-speed-devils-online-study.md)). | [shelved.md](shelved.md) |
| Need the shelved sound-memory read (5) | Roadsters (E, U), Centipede (U), Hydro Thunder (E, U) | [shelved.md](shelved.md); [batch 2 review](cdda-cl-batch2-review.md), E and K |
| Too large (4) | L.O.L. (5.5 MB), Incoming (E, U; 11 MB), Expendable (J): it does not fit even the Expendable lease<br>*Corrected 25 December 2026:* none of the four is too large. The reader has room beside all of them, and K-UI can check them in pieces ([study](cdda-large-programs-study.md)). | [code: `native_exp_lease.h`]; [record](cdda-ab-r3-port.md) |
| No allocator, family or sound driver the reader plays (4) | Idol Janshi wo Tsukuttyaou (E1x), What's Shenmue (F0, AICADRV), Guilty Gear X and its sample (AICADRV)<br>*Corrected 25 December 2026:* for Guilty Gear X the controllers come first, then its own memory manager, the driver and the music request. Idol Janshi uses MANATEE, which the reader knows ([study](cdda-unknown-sound-driver-study.md)). | [roadmap](cdda-finish-roadmap.md) |

### Copies by evidence (17): no fix

ChuChu Rocket (E, J), ChuChu Tentou (J), Mr. Driller (E, J), KOF Dream
Match 1999 (J), Sega GT (U), Sega GT Homologation Special Taikenban (J),
F1 World Grand Prix II (J), Formula 1 World Grand Prix (E), Sega Extreme
Sports (J), Xtreme Sports (U), Kao the Kangaroo (U), Soul Fighter (U),
Coaster Works (E), Bakuretsu Muteki Bangaioh (J), Wetrix+ (E). All READY
[count]. This is the owner's confirmation list for the end of the CD
music work [record: roadmap, Phase 4].

## 2. The batchable groups

### A0: one launch, no build (2)

- **The fix:** none. K-UI already offers the CD music reader [count].
- **Jet Coaster Dream (J):** the stream-ports study found it needs no
  port row [record: [stream ports spec](cdda-stream-ports-spec.md)]. It
  has never been launched. Its sequel played music with no picture on
  the owner's cable, cause not shown [record: shelved.md].
- **MagForce Racing (US):** READY on the standard reader since the R3
  merge put reader A's work into it [count, record]. It has never been
  launched. The R3 runs used the EU disc [record: R3 port, R3 merge 7].
  Whether the US image is on the owner's card is the owner's to say.
- **Host checks:** the production route (done: READY on both). Nothing
  else changes.
- **Risk:** medium. Base rate: 47% of new discs played at the first run
  [record: base-rates].

### A1: direct-start rows (2)

> **Update, 19 December:** both are out. With the owner's files, K-UI
> refuses both game programs ("SDK not recognized") on every reader.
> The triage's READY was the launchers' answer. Rogue Spear has no
> allocator K-UI knows; Looney Tunes needs a layout and an exit rule.
> See [the A1 spec](cdda-a1-direct-start-spec.md). Batch 1 is now Jet
> Coaster Dream (J), MagForce Racing (US) and Yamazaki.

- **The fix:** a row in K-UI's direct-start table
  (`include/kui/native_direct_start.h`, `games_retail.c`): K-UI starts the
  game program in place of the launcher [code].
- **Precedent:** accepted on Unreal Tournament (US), 11 December
  [record].
- **Rogue Spear (EU):** target `RELEASE.BIN` (3,215,524 bytes), routed to
  kit D for its 98 tracks. Today the launcher copies the game over the
  lease and the console reboots [record: [kit D diagnosis](cdda-kit-d-diagnosis.md)].
- **Looney Tunes (EU):** target `SPACERACE.BIN` (2,217,196 bytes). Its
  launcher is the same kind, so the same reboot is expected today
  [record: F-2 study].
- **Needs the owner's files first:** `RELEASE.BIN` and `GINSU.INI`;
  `SPACERACE.BIN`. They are not in the corpus [count]. The bundle helper
  can collect them.
- **Code it touches:** K-UI only. Looney Tunes is one row. Rogue Spear
  is a row and a small code change: the C-L trial selector picks kit D
  and checks the launcher's size before the direct start swaps in the
  game program, and its later whole-program pin would then see
  `RELEASE.BIN` [code: `games_retail.c`, the trial check near the reader
  choice, the direct start after it]. The kit D row must pin the game
  program instead. That pairing has not been built before [inference].
  So Rogue Spear's build also brings the control below.
- **Risk:** high for Rogue Spear, medium for Looney Tunes. Each game
  program has its own pool. The lease may starve it, as it starves
  Yamazaki's [inference].
- **Host checks before a console:**
  1. The F-2 review, items 1 to 9, on each game program.
  2. A pool-demand read: the start-up model with the lease (`EMU_LEASE`),
     as the kit D diagnosis did. No start-up request may return 0. This
     is the lesson of kit D.
  3. K-UI's SDK check (`real_route_prod.sh`) on each game program, with
     the kit D payload (Rogue Spear) or the standard (Looney Tunes).
  4. The launcher path with packaged files (`trial_route.py`): run B
     stages kit D for Rogue Spear's game program.
  5. Step 0 over the 426: only these two rows move.
  6. No reader is rebuilt; every reader's bytes are unchanged. VGA: no
     reader handoff changes.

### A2: a memory-fit row (1)

- **The fix:** Yamazaki asks its pool for 0x3C0000, not 0x400000, for
  its 3D work area. Two literals, each loaded once (`8C012180`,
  `8C01218C`) [record: kit D diagnosis, Y2].
- **Code it touches:** the memory-fit catalog
  (`include/kui/game_memory_fit.h` and its `.inc`), in kit D's reader
  (built with `TOY_MEMORY_FIT=1`); K-UI's `trial_d` pin [code, record].
- **Precedent:** Speed Devils' fix 5b, the same catalog. On the console
  its races loaded, so the smaller requests took effect. It never played
  music for another reason, and its menu textures were garbled, cause
  not shown [record: shelved.md]. So the form has run, but no title is
  accepted with it.
- **Risk:** high. The game may use more of its work area than
  0x3C0000. The peak is not known [record].
- **Host checks before a console:**
  1. A bound on the work area: read all 150 loads of its base
     (`8C2B4E8C`) and the index range each can reach. The diagnosis read
     one routine (2 MiB) [record]. If the bound passes 0x3C0000, stop.
  2. The start-up model with the lease and the new literals: request 3
     returns non-zero, and the four requests fit.
  3. Kit D rebuilt: only the catalog's bytes differ from `1926a68fb9b8`.
     Every other reader is byte-identical.
  4. `trial_route.py` with the new kit D file at its card path, for
     Yamazaki and Rogue Spear.
  5. VGA: `tools/check_native_test_vga.py` on the new kit D, and `make
     test-game-vga`.
  6. Step 0: no answer moves (the change is inside the reader).

### Shared host checks for any batch (lessons of kits D and L and batch 2)

- Run the real launcher with the exact packaged files at their card
  paths, through to staging, for every row (`trial_route.py`).
- Run K-UI's SDK check with per-object production switches and the real
  packaged payload (`real_route_prod.sh`), not `step0c.sh`.
- Check each stage object a new row reaches for its switches (`make -n`).
  Kit L failed on one object that missed a switch [record].
- Model the lease against the game's start-up demand. Kit D failed
  there [record].
- In the README: a card check after copying (file sizes and the report
  file's ID), and `launch-timing.txt` first in the files to bring back
  [record: batch 2 failure].
- `python3 tools/check_gui_lines.py` before any K-UI build for delivery.

## 3. The groups that need a new mechanism

| Group | Discs | The mechanism | Effort |
|---|---:|---|---|
| B1 | 13 | A home for the 284 KiB lease outside the game's pool, at a fixed place a console RAM map shows unused. For E2, also a hook point, as K-UI's fixed plans name one | Study and spec at **max** (no accepted precedent on the CD music reader). Each title after the first: high |
| B2 | 7 | B1, plus a layout rule per title | High each, after B1 |
| B3 | 1 | A pd 2.02 driver family; then layout, call row and pair witness | High (pd 1.07 and 1.09 are precedents) |
| B4 | 4 | K-UI checks a program it cannot hold whole, and a lease not at the pool's bottom | Max, with the owner's go-ahead |
| B5 | 3 | Per title. No route to W's start-up was found | Max per title |
| B6 | 1 | An exit rule (a second island), then B1 | High, after B1 |
| B7 | 2 | Several new kinds at once | Max, with go-ahead, if ever |
| B8 | 1 | Per title | Max, last, if ever |

B1 in more detail [code, record, inference]:
- **Precedent:** K-UI's fixed and arena plans for Crazy Taxi 2 and The
  House of the Dead 2 (`fixed_plans`, `arena_plans` in
  `src/core/vmu_native_heap.c`), set from console RAM maps. They serve the
  Background readers. The CD music reader has never run on one
  [record: roadmap, Not established].
- **The small pools:** Tokyo Xtreme Racer's family takes 458,480 of its
  458,752 bytes at start-up. A smaller lease cannot help [record:
  lease-starves-pool.md]. The pool sits at `8CDB0000`; what the game does
  with RAM above it is not measured.
- **The risk:** a RAM map may find no home. Speed Devils' map found only
  31,776 bytes in two pages [record]. That is why the yield is wide.
- **Order:** the study and spec; one RAM-map round (one launch per
  distinct program, CD music Off; about 10 programs); the build; one
  console round of up to 13.
- **Host checks for its build:** each title's plan against its RAM map;
  the lease-demand model; step 0, only the targets move; the new reader
  against the standard, only the stage's placement differs; VGA;
  `trial_route.py` for each row.

## 4. The batches

### Batch 1 (5 discs; after the combined round is read)

| Disc | Group | Build |
|---|---|---|
| Jet Coaster Dream (J) | A0 | none |
| MagForce Racing (US), if on the card | A0 | none |
| Yamazaki (J) | A2 | kit D reader and K-UI pin |
| Rogue Spear (EU), if the files come | A1 | K-UI row |
| Looney Tunes Space Race (EU), if the file comes | A1 | K-UI row |

- **Build:** one K-UI (two direct-start rows, the kit D pin) and one kit
  D reader. Three behaviour commits: the memory-fit row, each
  direct-start row. Docs apart. Build at high effort. Spec at high (each
  extends an accepted form); the A1 reviews need the owner's files.
- **Owner's test:** one launch per game. Background New (X), CD music
  On, RAM patches Off, Virtual VMU Off.
- **Controls: one, Unreal Tournament (US),** when Rogue Spear is in the
  batch: its pairing changes the direct-start code, not only the table.
  It shows the accepted direct start still works. With Looney Tunes'
  table row alone, no control: host checks show every other route,
  record and reader byte unchanged. Yamazaki's change sits in kit D,
  which only Yamazaki and Rogue Spear take, so it needs no control.
- **Optional in the same sitting:** the 17 copies, one launch each, as
  confirmation, not as controls. That makes up to 22 launches.
- **Yield** [estimate]: Jet Coaster Dream 0.6, MagForce (US) 0.6,
  Yamazaki 0.4, Looney Tunes 0.4, Rogue Spear 0.3: about 2 of 5, range 1
  to 4. The copies: about 15 of 17. For calibration: the C-L kits'
  first runs gave 10 of 14 discs; kits D and L failed on causes their
  host checks did not model [record].

### Batch 2 (rough; 13 discs, after B1's study)

- B1's 13: Shutokou Battle (J), Tokyo Highway Challenge (E), Tokyo
  Xtreme Racer (U), Virtual-On (J), Deep Fighter ×4, TrickStyle ×2, Test
  Drive V-Rally, V-Rally 2 EE, Fire Pro Wrestling D.
- Optionally Cleopatra Fortune (B3), if its driver study is done first.
- **Console rounds:** one RAM-map round, then one test round.
- **Controls:** at most two, for the code the new placement touches: one
  heard game on the standard reader (Re-Volt US), and one title from an
  earlier batch if the stage's shared placement code changes.
- **Yield** [estimate]: 3 to 8 of 13. It depends on how many RAM maps
  show a home.
- **Batch 3 (rough):** B2's 7 and B6, on B1's mechanism.

### What is left after batch 2

- B4 (4), B5 (3), B7 (2), B8 (1): new mechanisms per title, at max.
- (c)'s 35: out, or shelved with a known first step.

## 5. Owner decisions

1. **Star Gladiator 2 ×2 and Plasma Sword ×2** (62 tracks each): a study
   at max effort, or shelve. Recommended: shelve for now. They need two
   mechanisms with no precedent, and K-UI cannot hold a 9 MB program.
2. **Cleopatra Fortune:** a pd 2.02 driver study at high effort? It
   reaches one soundtrack disc (and 14 programs of one or two tracks).
   Recommended: yes, beside batch 2, low priority.
3. **Sega Dreamcast Browser 2.62 and 4 Wheel Thunder ×2:** recommended:
   leave both off the finish line. Each needs new kinds per title.
4. **Hydro Thunder ×2 (and Roadsters ×2, Centipede):** all wait on the
   shelved sound-memory read. Reopen it? The shelved list's first step
   is STREAM.TXT from one Roadsters launch each, which needs the older
   sound-memory pair put back on the card. Recommended: not now.
5. **Yamazaki:** Y2 (the memory-fit row, batch 1) or wait for B1 (a home
   outside the pool). Recommended: Y2, only if the host bound in A2's
   check 1 holds.
6. **Rogue Spear and Looney Tunes:** send `RELEASE.BIN`, `GINSU.INI` and
   `SPACERACE.BIN` with the bundle helper? Without them they stay out of
   batch 1.
7. **B1, the home outside the pool:** approve its study at max effort?
   It is the one lever that makes batches of 13 to 20 possible. It needs
   a RAM-map round before its build.
8. **MagForce Racing (US):** is its image on the card?
9. **The 17 copies:** run them in batch 1's sitting, or keep them for the
   end list?
10. **Quake III ×2:** they fail with CD music Off too. A direct start
    might help on every route, but the game program sits in a
    subdirectory, which the direct-start form does not take [code].
    Recommended: leave out.

## 6. Not established

- No console run of anything here.
- The standing (heard, copies, no track) is read from the records, not
  recomputed. Millennium Soldier counts as heard from its 18 December
  report (CD blocks read, 0 underruns) [console].
- The game programs behind the launchers were not read.
- Whether any B1 title has RAM the game never writes.
- Yamazaki's work-area peak.
- The yields are estimates from base rates and the kits' record.

## 7. Effort, per step

| Step | Effort | Ultracode |
|---|---|---|
| Batch 1 specs (A1 reviews once the files come; A2 with its host bound) | high | off |
| Batch 1 build, host checks | high | off |
| Batch 1 packaging, test list, reading a run that goes as expected | medium | off |
| B1 study and spec | max, with the owner's go-ahead | off |
| B1 RAM-map round's build | high | off |
| B3 driver study | high | off |
| A console stop whose cause the page does not show | max; the strongest model only with go-ahead, after max has tried | off |
