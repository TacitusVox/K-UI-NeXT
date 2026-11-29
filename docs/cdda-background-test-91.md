# Test 91: CD music from the menu, part 1 of normal use: the K-UI route and the CD music reader

Status: packaged 29 November 2026 02:45 CST, delivered to the owner and run
on the console the same morning (Console result): the route works, the
card's repairs are back at Test 89's, and Toy Commander keeps its old
adapter's slow video. K-UI build `8e1161da2808` and the CD music reader at
`KUI/apps/games/retail-native-cdda.kui`, build `8e1161da2808`. A test K-UI
and a test module, manual copy only, not accepted components.

At the owner's word of 29 November 2026 (`cdda-normal-use-plan.md`, The
owner's decisions): "Yeah separate music reader, virtual VMU off", "Yes"
to the menu change, "manual copy only until we get it dialed in", and
raw tracks only. AGENTS.md records the one menu exception this needs.

## Baseline

- **K-UI:** `aaaba0ea3640` (installed, `gui-lines.json`; not yet seen in a
  log, so the owner may still run `53a33ec708ab`). Its shell and option
  pages are `f96b2fc2`'s (`git diff --quiet aaaba0ea f96b2fc2` on
  `src/core/shell.c`, `src/dreamcast/shell_draw.c` and the settings
  files); its launcher differs only by Main's `5032d31d`.
- **The music:** Test 89 (`cdda-background-test-89.md`, `d4d5871818df`,
  `8c699161...696e`), console-run on 28 November 2026 in eight games, and
  Test 90 (`43d9c8be4c02`), whose card repairs doubled and are attributed
  to its own timer study (`cdda-normal-use-plan.md`, The card errors).
- **CD music Off:** the owner's own `retail-native-dual.kui` (`09c1480c...`,
  `f8807cb16561`, or Main's VGA `8afd7790...`), unchanged and no longer
  swapped out.

## The change

| Commit | What it does |
|---|---|
| `abcb2fac` | **The module: Test 89's reader, labelled TEST 91.** The sound output, its header and tests are Test 89's byte for byte; the report and its test differ only in the label; the suite's makefile keeps Main's VGA check. The study of Test 90 is gone and Test 89's `CD W` row is back |
| `b9dcb2ad` | The reader inputs' fingerprint, `6804ae6b...` to `7e0bbcf5...` |
| `72ffad13` | **The K-UI route** (below), its reasons, the Diagnostics lines and the problem report's row, with the options and refusal-table tests |
| `2644b155` | The route's host test (94 cases), and a fix it found before delivery: a disc or card no CD music launch can use is refused as 0x800 is, before the program or a module is read (it had read the reader first, so a missing reader file asked to be copied) |
| `60a9b95e` | From review: a map too small for a game's audio (81 tracks or more) names both settings, as CD music Off alone does not start it on the installed 64-slot New module |
| `f2043d3c` | From review: with Background loading Off, the CD music row's hint points to New (X) |

The module commit is a revert to the measured baseline after Test 90's
regression (AGENTS.md: "isolate or revert against the measured
baseline"). The route is the one new behaviour. It hands the reader the
same staged bytes as the CD music Off route of Tests 85 to 90: a
0x801 launch and a 0x1 launch of the same module on the same card stage
the same payload byte for byte (Verification). The manifest has no CD
music flag, and no session is prepared for a module without a session
descriptor (`native_session_prepare.c`), so the module cannot tell the
routes apart. Its card rate reads against Tests 88 and 89.

### The route

The Games options, native GDI on SCI microSD:

| Background loading | CD music | Sent | Preparation |
|---|---|---|---|
| Off (Standard) | On | 0x800 | As before: Toy Commander's or MDK2's exact adapter, or "Experimental CD music: unrecognized native runtime; turn CD music Off to launch" |
| On - New (X) | On | **0x801** (new) | A disc or card no CD music launch can use (not SCI, not a native GD-ROM GDI, Windows CE, scrambled): refused as 0x800 is, before anything is read. Toy Commander (748,444 bytes, CRC32 `cdc493b3`) or MDK2 (750,804, `682d90e3`): today's adapter route unchanged, the executable read once. Otherwise Virtual VMU On is refused (R1); else **the CD music reader** |
| On - Legacy (Y) | On | not selectable | CD music On from Legacy (Y) sets Standard, as before; a saved (Legacy, On) loads as Standard with CD music |
| any | Off | as before | Unchanged |

The shell: turning CD music On keeps New (X) (before, it set Standard);
turning it Off again leaves New (X). A saved (New (X), CD music On) loads
as saved. Changing Background loading still turns CD music Off. The CD
music row's hint with New (X) reads "Runtime checks pick the player; New
(X) has the CD music reader.", or "The CD music reader needs Virtual VMU
Off (VMU tools)." while Virtual VMU is On. Windows CE, ZSO, CD images, RAM
patches and the A1 slot are unchanged; no A1 bit is sent with CD music.

The CD music reader route (`games_retail.c`, `prepare_source`):
- reads `0:/KUI/apps/games/retail-native-cdda.kui` and admits it as a
  combined New module: one KDR1DUAL descriptor (compact lease), no session
  descriptor, a KUINMP01 map, `kui_native_background_module_matches(ASYNC)`,
  and mode 7 written (Virtual VMU Off);
- maps every audio track through the module's map (160 slots);
- runs the shared preflight with the options of a New (X) launch: one
  source read gives the CRC, SHA and SDK proof, and the GMCACHE repeat
  record applies, keyed by this module's build, size and CRC;
- never falls back to the standalone New module, which has no player;
- logs "CD music: New (X) with Virtual VMU Off takes the CD music
  reader", "CD music reader: music plays with MANATEE or NAMIHEI drivers
  only", "Retail boot reader: CD music reader, New (X), physical VMUs" and,
  last before the result, "CD music reader <build> CRC32 <crc> <bytes>
  bytes"; a cooked data track adds "CD music reader: cooked data tracks
  found; only raw ones are tested";
- reports `reader: CD music reader, New (X)`, `profile: CD music reader`
  in `last-launch-a/b.txt`, and `reader: CD music reader, New (X)` with the
  module's path, build and CRC in `launch-timing.txt`. A Toy Commander or
  MDK2 launch from New (X) reports `profile: Native admitted profile (New
  (X) chosen)`.

### The reasons

Each names the setting that starts the game; its first sentence fills one
76-column log line after "Retail boot: ".

| | When | Text |
|---|---|---|
| R1 | Virtual VMU On | This CD music reader has no virtual VMU, and Virtual VMU is On. Set CD music Off, or Virtual VMU Off; saves then need a real VMU |
| | Not SCI, or not a native GD-ROM GDI | unsupported CDDA profile; supported SCI/native GDI required (0x800's text, unchanged, now before the program or a module is read) |
| R2 | File missing or unreadable | The CD music reader file is missing or unreadable on this card. Copy KUI/apps/games/retail-native-cdda.kui, or set CD music Off |
| R3 | Not admitted | The file at the CD music reader's path is not one K-UI can use. Recopy KUI/apps/games/retail-native-cdda.kui, or set CD music Off |
| R4 | Audio not mapped | This CD music reader's map cannot hold this game's audio files. Set CD music Off and Background loading Off |
| R5 | Map full | CD music reader map exceeds 160 slots: ... |
| R6 | Pool too small | This game's pool is too small for the CD music reader's worker. Set CD music Off and Background loading Off |
| R7 | SDK not recognized | The CD music reader can't recognize this game's system library. Set CD music Off and Background loading Off |
| R8 | Program too large | This game's program is still too large for the CD music reader. Set CD music Off and Background loading Off |
| R9 | Reader too old | This CD music reader is too old for this game's system library. Set CD music Off and Background loading Off |
| R10 | Pool covers the program | This game's SDK pool covers its program; no lease for CD music. Set CD music Off and Background loading Off |
| R11 | Only standalone New could take it | Only standalone New can take this game, but it has no CD music. Set CD music Off (standalone installed), or Set CD music Off and Background loading Off (absent; the file is looked for, never opened) |

R6 to R10 say "and Background loading Off" because the CD music Off New
readers (`f8807cb16561`, Main's) have the same lease and admit no proof
this reader refuses, so the same check refuses them.

### Scope

AGENTS.md's exception (29 November 2026) covers the options' route, its
reasons and the Diagnostics lines. The problem report's row follows the
plan (build 94's row, and the critic's gap 7: "build 94 adds the module to
both lists"); it is the report saved from the Diagnostics page. No
startup, branding or updater change; no updater catalog entry; the module
is not in the embedded bundle.

The accepted-progress note of 16 November ("Do not build the New reader
from that source for delivery") concerns the installed `f8807cb16561`
recipe (`Makefile.vmu-native-background-compact`). It is not rebuilt or
delivered. This module is the Toy suite's, whose residents and
auxiliary are Test 89's console-run bytes (Verification).

## Console test

The README's round (`package-README.txt`): composite cable as in Test 90,
Virtual VMU Off for the CD music launches, Background loading set before CD
music, a new blank `STREAM.TXT`, every native launch's `launch-timing.txt`
copied on the console with the File Manager into `/T91`:

1. **The control**: Mr. Driller with Test 89's own file (`8c699161...`) at
   the new path, about three minutes, report.
2. Mr. Driller with the Test 91 file, the same part of the game; then a
   repeat launch at once (the GMCACHE record).
3. ChuChu Rocket, KOF Dream Match 1999, Tetsuman Menkyokaiden (its VMU in
   before launch, one save to it).
4. Check executable on Mr. Driller: the Diagnostics lines, and a saved
   report.
5. Toy Commander from New (X) with CD music On: its adapter.
6. Virtual VMU On: Mr. Driller refused with R1 (photo, saved report);
   then CD music Off, the owner's own reader with its virtual card.

Questions, and what decides them before the result arrives:

1. **Does the route work?** Music in Mr. Driller, ChuChu Rocket, KOF and
   Tetsuman from the K-UI route; Toy Commander's adapter from New (X); R1
   shown; CD music Off on the owner's reader in step 6. All pass: 92 to 94
   run as module-only rounds against this K-UI. Any route failure: a K-UI
   fix before 92.
2. **Is the card's rate back to Test 89's?** Mr. Driller's slot, decoded
   with `tools/toy_cdda_report.py` (`card.md` (d)): Test 88 6.39% rebuilt
   and 0.19 re-reads a second, Test 89 6.38 / 0.18, Test 90 11.79 / 1.20.
   Expected about 6.4% (6.2 to 6.6) and at most about 0.3 a second.
   ChuChu Rocket at most 6.9% and 0.4 (Test 89's file: 6.74, 0.31). KOF
   reads 5.5 to 6.1% with 9.6 to 10.1 re-reads a second under every build:
   the re-read bound is not applied to it. The `CD W` row is back: inside
   runs about 0.5, 2 to 3 and 75 overruns a second in Mr. Driller, ChuChu
   and KOF.

   | Test 91 | Control (Test 89) | Reading |
   |---|---|---|
   | about 6.4% | about 6.4% | The stage is excluded and Test 89's rate is back; the study stays the cause by elimination. 92 follows |
   | above about 6.7%, or above 0.5 a second | about 6.4% | The stage is the one run-time difference left: no 92 on it; an isolation round |
   | high | high | The session, the card or the console, not the reader: repeat |
   | about 6.4% | high | The control's session: repeat the control |

3. **First and repeat**: `launch-timing.txt` of steps 11 and 12 (copies
   (2) and (3)), K-UI to bootstrap only; the comparison on two or three
   games is 95's.

## Console result

The owner's runs of 29 November 2026 (about 08:20 to 09:00 by the K-UI's
clock), with the files from the card: `KUI/SURVEY/STREAM.TXT` (ID
29337F0440ADA392810638DD72F89E19, 6 of its hundred slots used, SHA-256
`77a8eafe...9271`), the five timing files of `/T91`, both last-launch
records and two report folders, all in
`docs/evidence/cdda-background-test-91/console-2026-11-29/` with the tool's
listing and the reports spelled out (`reports.txt`). The owner's words:
"Toy Commander is back to running like garbage - the videos are slideshows.
Bonus: the gameplay is also slow/laggy." And: "I got a stop error when I
launched mr driller with virtual VMU on (we never figured that one out
soooo). I didn't take a photo with Toy Commander (didn't know what to do for
that one)". Photographs: the stop screen of step 20, and Diagnostics with
`Build 8e1161da2808`.

Every log, timing file and launch record names K-UI `8e1161da2808`
("Running K-UI 3.0 RC1 SD runtime build 8e1161da2808").

| Slot | Game, file | Driver | In the report |
|---|---|---|---|
| 0 | Mr. Driller, the control (TEST 89, `d4d5871818df`) | MANATEE 2.02.02 (`8AF6`) | 6 PLAY, 6 key-ons, no ring begun again; 95.6 s. Least lead 107 ms. Card: **6.4% rebuilt**, 16 read again (0.17 a second) |
| 1 | Mr. Driller, the control again | MANATEE 2.02.02 | 3 PLAY, none begun again; 65.3 s. **6.4%**, 11 read again (0.17) |
| 2 | Mr. Driller, Test 91 (`8e1161da2808`) | MANATEE 2.02.02 | 3 PLAY, none begun again; 145.6 s. Least lead 107 ms. **6.4%**, 26 read again (0.18) |
| 3 | Mr. Driller, Test 91, the repeat launch | MANATEE 2.02.02 | 3 PLAY, none begun again; 54.5 s. **6.4%**, 9 read again (0.17) |
| 4 | KOF Dream Match 1999, Test 91 | MANATEE 1.01.3b (`1C1F`) | 9 PLAY, 11 PAUSE, none begun again; 194.8 s. Least lead 49 ms. **6.0%**, 1,936 read again (9.9 a second, as under every build); one CRC16 failure and one lost start token, read again |
| 5 | Tetsuman Menkyokaiden, Test 91, its VMU in from the launch, one save | MANATEE 1.01.40 (`2CF9`) | 7 PLAY, none begun again; 143.8 s. Least lead 108 ms. **6.8%**, 44 read again (0.31) |

ChuChu Rocket was not run (no report, no timing file).

| Launch (timing file) | Press to handoff | SDK proof |
|---|---|---|
| Mr. Driller, the control | 5.28 s | reused (GMCACHE, a record of the same module from Test 89's round) |
| Mr. Driller, Test 91 | 6.71 s | worked out (1.02 s) |
| Mr. Driller, Test 91, repeat | 5.34 s | reused |
| KOF Dream Match 1999 | 12.05 s | worked out |
| Tetsuman Menkyokaiden | 5.28 s | worked out |

What it shows:

1. **The route works.** CD music On with New (X) and Virtual VMU Off took
   the CD music reader at its own path in every launch (`reader: CD music
   reader, New (X)`, `source_module_path: 0:/KUI/apps/games/retail-native-cdda.kui`),
   and the music played in Mr. Driller, KOF and Tetsuman with no ring begun
   again. Check executable logged every Diagnostics line in order, the
   reader's identity last before "Retail boot prepared"
   (`reports/REPORT-000001`). With Virtual VMU On, R1 was refused with its
   text, repeated after the timing lines (`reports/REPORT-000002`). The
   problem report lists the new file.
2. **The card's repairs are back at Test 89's.** Mr. Driller reads 6.4%
   rebuilt and 0.17 to 0.18 re-reads a second on both files, in the same
   session, as Tests 88 and 89 (6.39 and 6.38%, 0.19 and 0.18); Test 90's
   11.8% is gone. With the control equal, the stage is excluded and Test
   90's timer study stays the cause by elimination (Console test, the
   first row). KOF reads as under every build. Tetsuman reads a little
   above Tests 88 and 89 (6.45, 6.37%; 0.23, 0.18 a second), in gameplay
   with a VMU save, where those were menu music.
3. **The repeat launch reuses its proof**: 6.71 s to 5.34 s for Mr.
   Driller. The comparison on two or three games stays 95's.
4. **Toy Commander keeps its adapter** (`last-launch-b.txt`: `reader:
   Standard`, `profile: Native admitted profile (New (X) chosen)`, package
   `cdda-toy-raw.kui`, `f8807cb16561`, payload CRC `0F2775EB`). Its music
   played; its movies were slideshows and its gameplay slow. That is the
   adapter's own way, the Standard reader's, as with CD music On under every
   earlier K-UI (its FMV stalls are known since v2.0, `release-v2.0-notes.md`;
   `game-profiles.md`). The fluid movies of Tests 76 and 77 were the Toy
   stream reader's, with CD music Off, which plays none of Toy Commander's
   AUDIO64 music. Toy Commander gets both only when the CD music reader
   plays AUDIO64 (step 4, next after part 1 by the owner's order) and K-UI
   then sends it there.
5. **The stop screen is the test file at the CD music Off path, not a
   fault.** `KUI/apps/games/retail-native-dual.kui` on the card is still
   Test 90's module (`43d9c8be4c02`, the module headers and step 20's
   record), which has no virtual VMU: with Virtual VMU On its stage stops
   with "THIS TEST BUILD NEEDS VIRTUAL VMU OFF", as built. The owner's own
   reader goes back there for normal play. The other readers on the card are
   Main's VGA builds (`a9b5e77aa222`), which the new K-UI admits.
6. **One CRC16 failure** in KOF (65,166 blocks), the first in Tests 85 to
   91: the block was read again, as the byte-repair rule has it.

## Known limits

1. Host and linked checks only. No game executable is on this machine:
   the route test's SDK answers are authored, the executables synthetic
   (Toy Commander's and MDK2's forged to their sizes and CRCs).
2. No positive module identity: any combined module with the VMU toggle
   is admitted at the new path (the owner's own New reader included). A
   wrong file plays no music.
3. Music only with MANATEE or NAMIHEI drivers; AUDIO64 and other drivers
   get none from this reader (AUDIO64 is step 4, next after part 1).
4. Virtual VMU On is refused: part 2.
5. Raw tracks only are tested; cooked data tracks are logged, not refused.
6. A bank selected by Restart K-UI does not carry this uncatalogued file.
7. The first and repeat comparison on two or three games, and bootstrap
   to game timed by video, are 95's (the plan's resolution of the critic's
   gap 6). This round has one repeat launch (Mr. Driller) and every
   native launch's `launch-timing.txt` (Toy Commander's adapter and a
   refusal decided before timing starts write none).
8. Host only in this round: Main's `vga-standard.h` binding (no Standard
   virtual-VMU launch is asked), MDK2 under 0x801, a Toy Commander or MDK2
   executable of the right size without its CRC (read twice, then the CD
   music reader without music: the owner's PAL Toy Commander), and maps
   too small for a game's audio (R4, R5).
9. Not covered by a host test: a GD-ROM image in BIN/CUE form (the Games
   menu offers CD music only for GDI, so the check is a backstop), and a
   VGA companion. With a VGA cable, a home-made VGA companion of Toy
   Commander or MDK2 whose program keeps the size but not the CRC would
   take the CD music reader on the companion, where 0x800 falls back to
   the original image and its adapter. Neither title is in the VGA
   catalogue; the owner's VGA display is out of use.
10. Main's asm audit fails at `31279870` on two lines of `games_retail.c`
   (`5032d31d`); it fails the same here.
11. Everything in Test 89's Known limits stands.

## Verification

On a clean worktree of `8e1161da` (`BUILD_ID=8e1161da2808`), with the
compiler of Tests 88 to 90 and KallistiOS `fcfa7d8` (its banner dated
Tue Oct 27 15:07:25 UTC 2026, as in the owner's K-UIs). The logs are in
`docs/evidence/cdda-background-test-91/`.

| Check | What ran | Result |
|---|---|---|
| One K-UI | `python3 tools/check_gui_lines.py` from the clean checkout | Main `31279870` and the Windows CE line `3f757bc2` contained; no merge needed |
| The K-UI | `bash tools/build_distribution_gui.sh --candidate`, `tools/runtime_package.py build` | Payload 3,847,580 bytes (of 4 MiB), memory 8,215,332 (of 8 MiB), CRC32 `5A44A8E5`; boot.kui identical; engine policy 3, `KUIENG3!` once, `KUIENG2!` absent; its Diagnostics line and banner as the README quotes; compile receipt `source_dirty: false`; `--verify-gui` against the staged readers, 1,556 checks |
| Only the intended objects | Objects of an `aaaba0ea3640` build here against these, debug sections removed | 263 of 270 identical; `main-runtime.o` and `games_library.o` differ in the build ID only; `games_retail.o` (Main's `5032d31d` and Test 91), `native_vmu_standard.o` (Main's binding), `problem_report.o`, `shell.o` and `shell_draw.o` differ |
| The module | Test 89's recipe at this commit, built twice from nothing | `4b2a9d7c...65cd` both times, 348,716 bytes, payload CRC32 `1FCFE6A1`; the recipe's VGA check and `make test-game-vga` pass; the packaged file is the VGA-checked `retail-maple-observe.kui` |
| Test 89's behaviour | At `abcb2fac` with Test 89's build ID, against Test 89's own parts | The worker differs in the 2 label bytes ("89" to "91") and its relocation header's CRC and SHA; the auxiliary, both residents, the observing worker and the VMU profile are the same bytes; the stage is Test 90's (Main's VGA) |
| The module's tests | Linked, parts, package, report, save, integration, drive, card, window, output and driver checks over the owner's MANATEE drivers (`summary-module.txt`) | All pass; the report says TEST 91: 582 bytes with nothing counted, 761 with the audio's fields, 996 of 1,012 at the widest, as Test 89's |
| Nothing else moved | The installed New reader's recipe, Test 83's, Test 84's and the no-sound files of Tests 89 and 90, before and after the module commit | Each the same bytes |
| The route | `make test-games-native-cdda-route` on FAT32 and exFAT: the synthetic module (96 cases), the packaged module before and after the ZIP and Test 89's control file (94 each: R9 needs a module without the tail-call proof) | PASS; 0x801 stages 0x1's bytes; Toy Commander and MDK2 keep 0x800's route with the installed adapters |
| The options | `build/test-shell` (76 groups, `games_cdda_reader_options` among them) | PASS |
| Preserved behaviour | The suites recorded for `aaaba0ea3640`, both lines (`host-checks.tsv`): the native cache, hint, owner cache, route and witness tests, the launcher harness on real FAT and exFAT images and on the private formatter (414 each), the 14 source-policy tests, `test-shared-game-launch`, 21 Windows CE packaged preparations (output identical to the base's), the CE probe admission, the CD music status, identity and launch-preparation suites, VGA companions, the games library and the problem report | All pass but Main's asm audit (Known limits) |
| Admission of the owner's modules | The launcher's own checks by role (`owner-admission.log`), the Standard recognizer, the native hint slots, the Smash Pack modules and helpers on the packaged K-UI | The owner's New reader `f8807cb16561` and Main's, both A1 twins, both standalone and both physical readers admitted in their roles; both CD music reader files admitted at the new path; `retail-boot.kui` `9e3295bcfaec` and Main's `5032d31d211d` admitted; the Smash Pack 4 modules and 2 helpers admitted |
| Reviews | Three critics of the design; two review workflows of the change, each finding checked by a sceptic; 59 mutations of the K-UI change (`review.md`) | Every confirmed finding fixed or labelled (Known limits); 50 mutations caught, the rest equivalent, untested error paths or labelled |

A rebuild of `aaaba0ea3640` here is the delivered size but not its bytes
(CRC32 `a64cbea6` against `da47c74c`): this container's toolchain or
libraries differ in some bytes from those that built it. The object
comparison above is between two builds made here.

Host and linked checks are not console tests.

## Package

One archive, prepared 29 November 2026 02:45 CST (America/Chicago), from
the clean worktree's builds:

| Archive | Bytes | SHA-256 |
|---|---|---|
| `KUI-CD-Music-Reader-Test-91-29NOV2026-0245-CST-8e1161d.zip` | 6,080,371 | `ac600659bf820362872dcea9de648a857c7ddbae9be9dbf479c6fb233e0bbb32` |

| In the archive | What | Bytes | Payload CRC32 | SHA-256 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | K-UI `8e1161da2808`, the same file | 3,847,644 | `5A44A8E5` | `6c70b800306b53d0a84df0d6ceafc3bb5a117c12a13c5d2a85e7d8face6560fa` |
| `KUI/apps/games/retail-native-cdda.kui` | the CD music reader, Test 91 | 348,716 | `1FCFE6A1` | `4b2a9d7c4af72853592e23ae8fdfd279e165778c28a6e4e45cd73a9cf81165cd` |
| `KUI/SURVEY/STREAM.TXT` | a new blank report file, 100 slots, ID `29337F0440ADA392810638DD72F89E19` | 154,112 | | `348bff1c0663e2c1b2550fb5aa0f2356469486049eb9be64a71d3f4ede0115a0` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | Test 89's delivered file, for the control launch only | 325,092 | `2C7E0D17` | `8c6991612741e423bf58280cc0ccec0efff22b85d39477378df7a434c01d696e` |

The archive also holds `README.txt`, `INVENTORY.json` and
`SHA256SUMS.txt`; they are in the evidence folder as `package-README.txt`,
`package-INVENTORY.json` and `package-SHA256SUMS.txt`, with the module and
the K-UI. No KUP, activation record, bank, other reader, game data or save
data is in it, and the owner's `retail-native-dual.kui` is not. Checked from
a fresh extraction: the file list, every file against `SHA256SUMS.txt`, the
K-UI and both modules the clean worktree's bytes, the route test and Card
Tools' checks on the extracted module, the K-UI's engine, Diagnostics line
and `--verify-gui`, and the report file read back empty with its ID.

Rebuild: `bash tools/build_distribution_gui.sh --candidate`, then
`python3 tools/runtime_package.py build build/kui-runtime.elf runtime.kui
--build-id 8e1161da2808`; the module with Test 89's recipe
(`cdda-background-test-89.md`, Package) and `BUILD_ID=8e1161da2808
BUILD=build/t91-main build/t91-main/retail-toy-test-91.kui`, packaged as
`retail-native-cdda.kui` (never the recipe's intermediate
`retail-native-dual.kui`); then `python3 tools/toy_survey.py blank
STREAM.TXT --slots 100 --id 29337F0440ADA392810638DD72F89E19`.
