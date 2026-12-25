<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music A1: direct-start rows for Looney Tunes Space Race (EU) and Rogue Spear (EU)

Written 19 December 2026 (CST). The spec step of group A1 in
[cdda-per-game-triage.md](cdda-per-game-triage.md). The owner sent the
two game programs and approved adding both discs to the combined round.
Evidence: [evidence/cdda-a1-direct-start/](evidence/cdda-a1-direct-start/README.md).

Tags: [code] read in this repository's source at `a4f5234f`; [count] a
host run in this step, on the owner's files read in place; [record] an
earlier document; [console] the owner's runs; [inference]; [design].

## In short

- **Both games stop here. Nothing is built.** No K-UI row, no selector
  change, no console run.
- **The reason is the same check for both** [count]: K-UI's launch check
  does not admit either game program for any CD music reader. Its answer
  is "SDK not recognized; the stage would stop", on the first and the
  repeat launch, with the standard reader, kit D and every other kit
  reader. On the console K-UI would show "The CD music reader can't
  recognize this game's system library" [record:
  [batch 2 failure](cdda-cl-batch2-failure.md)].
- **Rogue Spear's `RELEASE.BIN`**: K-UI finds no allocator it knows. So
  there is no start-up pool to take the lease from [count]. That needs a
  new mechanism.
- **Looney Tunes' `SPACERACE.BIN`**: K-UI finds the allocator and its
  pool, but no memory layout and no exit form it knows [count]. That
  needs a layout rule and an exit rule for this program, in K-UI and in
  the reader. That is a reader change and a study, not a K-UI row.
- **The triage's "READY" was the launchers' answer**, not the game
  programs'. The game programs were not on hand then [record: triage,
  6]. Unreal Tournament (US)'s game program was READY before its row was
  built [record: [F-2 spec](cdda-f2-handover-spec.md) 4.5]. These two
  are not.
- **Today, with CD music On**, K-UI admits each launcher, and the
  launcher copies its game program over the reader's lease. Rogue Spear
  reboots after the bootstrap [console]. Looney Tunes is expected to do
  the same [inference]. A direct-start row would turn that reboot into
  K-UI's refusal page before launch, and nothing more.

## 1. What each launcher does

From the owner's files [count: `outputs/facts.txt`] and earlier reads
[record: [kit D diagnosis](cdda-kit-d-diagnosis.md), F-2 spec 4.4].

| | Rogue Spear (EU) | Looney Tunes Space Race (EU) |
|---|---|---|
| Disc | `T45002D-05` V1.001 E, 98 tracks | `T15108D` V1.001 E, 17 tracks |
| Launcher | `1ST_READ.BIN`, 169,120 bytes, CRC-32 `6FD4BAEC` | `1ST_READ.BIN`, 108,344 bytes, CRC-32 `645925A3` |
| Root files it uses | `GINSU.INI` (358 bytes), `GINXFER.BIN` (8,436) | `GINSU.INI` (241 bytes), `GINXFER.BIN` (8,436) |
| Game program | `RELEASE.BIN`, root, 3,215,524 bytes, CRC-32 `CDA7D79C` | `SPACERACE.BIN`, root, 2,217,196 bytes, CRC-32 `BDDED551` |
| Staging top and restart stack in the launcher | `8CFE0000` at `8C0106B4`, `8C00F400` at `8C016CAC` | `8CFE0000` at `8C013A34`, `8C00F400` at `8C016C58` |
| Its pool (the lease's place today) | `8C096160` + `F69EA0` | `8C054180` + `FABE80` |
| Where the game program lands | `8C010000..8C3210A4` | `8C010000..8C22D4EC` |

- Both launchers carry Unreal Tournament's staging top and restart
  stack, and a transfer program of its size (8,436 bytes) [count,
  record]. So they hand over by the same rule: read `GINSU.INI`, stage
  the game program high, copy it to `8C010000`, and start it there
  [record: UT diagnosis; inference for Looney Tunes].
- In both, the copy covers the lease at the pool's bottom [count:
  addresses above]. That is the reboot the kit D diagnosis found for
  Rogue Spear [record].
- **Rogue Spear's `GINSU.INI`** [count, described, not copied]: its first
  program is the Rogue Spear entry. That entry's path is the root and
  its command is `\RELEASE.BIN`. Its first CD audio track value is 0.
  Its default program is `GINRESET`. `GINRESET.BIN` is not in the root
  [count: the disc's file list].
  *Corrected 25 December 2026:* the missing `GINRESET.BIN` does not matter
  ([study](cdda-rogue-spear-study.md)).
- **Looney Tunes' `GINSU.INI`** was not in the files sent (only its size
  and place are in the file list). So its command was not read. That
  `SPACERACE.BIN` is the game program rests on the triage's file-list
  read and on it being the only large program in the root [record: F-2
  spec 6].

## 2. How a direct start would apply

- **The direct start** (`include/kui/native_direct_start.h`,
  `src/core/native_direct_start.c`, `src/apps/games_retail.c` about line
  1764) [code]: with the CD music reader, a row's exact launcher is
  skipped. K-UI makes the row's root file the boot program before its
  boot checks. From there on, the launch check, the record and the launch
  map see the game program.
- **`GINSU.INI`'s role**: it is how the launcher knows which file to
  start. The row names that file in its place. For Rogue Spear the row
  would name `RELEASE.BIN`, as its `GINSU.INI` does. A cold start does not
  read `GINSU.INI` at all.
- **Rogue Spear's kit D selector** [code: `games_retail.c:1310`,
  `:2119`]: the trial table pins Rogue Spear's launcher (169,120 bytes,
  CRC-32 `6FD4BAEC`). The selector checks the launcher's size before the
  direct start runs. The whole-program check runs after it, on the game
  program. So a Rogue Spear row would also need the trial row to pin
  `RELEASE.BIN`, and the size check to compare with the row's target
  size. That pairing was designed in the triage [record]. It is not
  built here.
  *Corrected 25 December 2026:* the size check needs no change. The row
  keeps the launcher's size and takes the game's hash
  ([study](cdda-rogue-spear-study.md)).

## 3. Each game program's answer from K-UI

K-UI's production SDK check (`route_paths.sh`: `real_route_prod.sh` with
a list of files in place of corpus ids), with the production switches
of K-UI test build `477cbc88b184`'s make log. The source under `src`,
`include`, `config`, `resources` and the Makefiles is the same at
`a4f5234f` [count: `git diff`]. Each reader's real packaged file is the
package [count: `outputs/sdk-every-reader.txt`].

| Program | Reader | First launch | Repeat launch |
|---|---|---|---|
| Rogue Spear `RELEASE.BIN` | kit D `1926a68fb9b8` (its route) | UNSUPPORTED | UNSUPPORTED |
| Looney Tunes `SPACERACE.BIN` | standard `78b9fec622e6` (its route) | UNSUPPORTED | UNSUPPORTED |
| Both | standard, kits C, D, F, G, H, I, J, L (`c40c5bbee67a`), V (`eefb4ae97ab7`) | UNSUPPORTED | UNSUPPORTED |
| Rogue Spear launcher (today's boot file) | standard and kit D | READY, record `6845a79b…` | READY |
| Looney Tunes launcher (today's boot file) | standard and kit D | READY, record `fab8c5b1…` | READY |

The log line in every UNSUPPORTED case: "Native reader: SDK not
recognized; the stage would stop".

Each gate on its own (`ge_gates`, rule bits `37FF`, lease `47000`)
[count: `outputs/gates.jsonl`]:

| Gate | Rogue Spear `RELEASE.BIN` | Looney Tunes `SPACERACE.BIN` |
|---|---|---|
| Executable extent | passes | passes |
| SCI driver family | 1 | 1 |
| Layout | passes (SDK form) | **fails**: no SDK form, no layout rule |
| Heap (allocator family) | **fails**: none of the plain, v2.01 or v1.01 forms; no reviewed row | passes: v2.01, family 5, initializer `8C09F100` |
| Start-up call | not found | `8C078CD0`; pool `8C23F180` + `DC0E80` (to `8D000000`), in RAM, no overlap, not small |
| Exit | not reached | **fails**: no bare exit, no first exit, no exit rule, no proof |
| Record | none | none |

- **Rogue Spear**: the program carries no `syMalloc` library [count:
  `outputs/facts.txt`]. Its launcher does. So the game manages its memory
  with code K-UI does not know [inference]. K-UI can find no start-up
  call, and the reader has no pool to lease from.
- **Looney Tunes**: the allocator is the one K-UI knows, and the pool is
  large (the lease would be 2% of it). But K-UI cannot place its stage
  without a layout, and the reader cannot leave the game without an exit
  form [code: the gates' meaning, as in
  [cdda-per-game-triage.md](cdda-per-game-triage.md) 1].

## 4. Why each stops

The step's rule: a game that cannot work with accepted machinery stops,
and only the other is built.

- **Rogue Spear stops.** It needs a lease home outside a pool K-UI can
  find, or a new allocator family, and then a hook point for the
  start-up. Neither has an accepted precedent on the CD music reader
  [record: triage, B1]. Kit D's 224-slot map is still needed for its 98
  tracks. In the triage's terms it moves from A1 to B1's E2-like group
  (no pool to lease from) [design].
- **Looney Tunes stops.** It needs a layout rule and an exit rule for
  `SPACERACE.BIN`. Those live in K-UI's check and in the reader's stage
  (the published rule bits) [code: `src/core/vmu_native_layout.c`,
  `vmu_native_exit.c`; the readers' words]. Whether an accepted rule
  kind fits needs a read of the program's start-up and exit code. That is
  a study and a reader round, not a K-UI row. In the triage's terms it
  moves from A1 to B5-like (layout per title), with an exit rule too
  [design].
- So neither game can reach its reader with this step's machinery. A
  direct-start row alone would make K-UI refuse each game program before
  launch [count: the answers above].

## 5. The code changes (designed, not built)

Kept for a later round. None is in a commit.

1. **Looney Tunes row** (one commit): a second row in
   `src/core/native_direct_start.c`: `"T15108D","V1.001","E"`, boot
   sectors' CRC-32 `E52F29A4` (the bundle's `IP.BIN`; no console record
   names it yet), launcher 108,344 bytes, SHA-256 `b1948018…90fbc7`, target
   `SPACERACE.BIN`, 2,217,196 bytes, SHA-256 `9183b340…8b95c10`. The
   compile-time limit checks as for UT's row.
2. **Rogue Spear** (one commit): its row (`"T45002D-05","V1.001","E"`,
   boot sectors' CRC-32 `61798ECF`, launcher 169,120 bytes `08547757…7ee322cc`, target `RELEASE.BIN`
   3,215,524 bytes `d9211e59…e881121d`); its trial row pins
   `RELEASE.BIN` (size, CRC-32 `CDA7D79C`, SHA-256) to kit D; the trial
   size check at `games_retail.c:1311` compares with the direct-start
   row's target size where a row is a candidate.

Neither helps until K-UI admits the game program.

## 6. Commits

- This page and its evidence: one docs-only commit.
- No source commit. No reader, K-UI, Makefile or configuration change.

## 7. Host checks

Run in this step [count]:
1. The owner's files: sizes, CRC-32s and SHA-256s recomputed. They equal
   the bundle's `startup-info.json`. Each launcher equals the 20 November
   corpus's (ids 677 and 1326). Rogue Spear's `IP.BIN` and `disc.gdi`
   CRC-32s (`61798ECF`, `68C7FADF`) equal the console's kit D launch
   record [console: `cdda-kit-d-diagnosis/console-report.txt`]. So the
   files are from the disc on the owner's card (`outputs/facts.txt`,
   README).
2. K-UI's SDK check on both game programs and both launchers, first and
   repeat launch, on all ten reader files (section 3).
3. Each gate on its own on the same four programs (section 3).

Not run, because nothing is built [design]:
- the launcher path with packaged files (`trial_route.py`), step 0 over
  the 426, reader rebuilds, the reader-inputs fingerprint, VGA, `make
  test-shared-game-launch` and the direct-start tests. No source changed,
  so each would give today's result.
- the F-2 review's items 5 to 7 and 9 (fixed-address reads, PAL screens,
  heap restarts in play, further hand-overs), and the pool-demand model
  (`EMU_LEASE`). They matter only once K-UI admits the program.

## 8. Console

- **No console run for A1.** No build changes anything on the card.
- The Unreal Tournament (US) control is not needed: the direct-start and
  selector code do not change.
- Batch 1 keeps Jet Coaster Dream (J), MagForce Racing (US) and Yamazaki
  (J) [record: triage, 4].

## 9. Owner decisions

1. **Rogue Spear (EU)**: fold it into the B1 study (a lease home outside
   the pool), as a title with no pool K-UI can find? Recommended: yes,
   as a later title of B1, not its first.
2. **Looney Tunes (EU)**: a study of `SPACERACE.BIN`'s layout and exit,
   to see whether accepted rule kinds fit? Recommended: high effort,
   after batch 1. If a fit is found, the build is a reader round plus
   this page's row.
3. **Until then**: with CD music On, both launchers are expected to
   reboot. A K-UI refusal row (the kit D diagnosis's R1 form) would show a
   page that names CD music Off instead. Not recommended now: it costs a
   K-UI build and a control for no music.

## 10. Not established

- No console run of anything here.
- Looney Tunes with CD music On today: never run. The reboot is
  inferred from the launcher's staging and pool addresses.
- Looney Tunes' `GINSU.INI` command: not read (the file was not sent).
- Which layout and exit forms `SPACERACE.BIN` has, and whether any
  accepted rule kind fits.
- Which allocator `RELEASE.BIN` uses, and its exit form (the gates stop
  at the heap).
- `RELEASE.BIN` holds the transfer program's name and the staging top
  [count]. So it may hand over again in play (to `GINRESET`, which is not
  on the disc's root) [inference]. Not read.
- The pool-demand model for either game program.
- Both game programs' sound drivers: each carries an Audio64 library
  [count: strings], a family the reader plays beside [record]. Not
  checked against the reader's AUDIO64 family.

## 11. Effort, per step

| Step | Effort | Ultracode |
|---|---|---|
| Recording this result | medium | off |
| Looney Tunes layout and exit study | high | off |
| Rogue Spear in B1 | with B1's study (max, with the owner's go-ahead) | off |
| A refusal row, if wanted | high for the build | off |

## Correction, 19 December 2026: Looney Tunes starts FMV.BIN first

The owner sent Looney Tunes Space Race (Europe)'s `GINSU.INI` (241 bytes,
SHA-256 `0b3c1a8ce13965876764b8c8630307e50780aea8a99d71f06784e95f8c2c6644`)
and `GINXFER.BIN` (8,436 bytes, SHA-256
`fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3`).
They were read in place and not copied. The ZIP's `1ST_READ.BIN`, `IP.BIN`,
`AUDIO64.DRV` and `MIDIDA.DRV` match the first ZIP byte for byte.

- **Its one entry, `SPACERACE`, runs `\FMV.BIN` from the root**, not
  `SPACERACE.BIN` [count]. It is both the first and the default program.
  The hand-over program is `\GINXFER.BIN`.
- `FMV.BIN` is 497,980 bytes in the file list. `INFOGRAMES.SFD`
  (6,490,112 bytes) is beside it [count]. `SPACERACE.BIN` names neither
  `FMV.BIN` nor `GINSU` [count: its strings].
- So the launcher most likely starts a movie program that later loads
  `SPACERACE.BIN` [inference]. Section 1's statement that
  `SPACERACE.BIN` is the game program the launcher starts is withdrawn.
- The Looney Tunes layout and exit study needs `FMV.BIN` to see how it
  passes control to `SPACERACE.BIN`. It was not in the files sent.

**Added the same day.** The owner sent `FMV.BIN` (497,980 bytes, SHA-256
`9ce29059e1e1a1e94d6c7757e2319ee19fd8bc16d22182f32d6643a11efd9775`), read
in place and not copied. Its strings name `Infogrames.sfd`, the messages
"SpaceRace FMV: Infogrames logo" and "SpaceRace FMV: Finished", then
`\SpaceRace.bin` and `\ginxfer.bin` [count: its strings]. So `FMV.BIN` plays
the Infogrames movie and then hands over to `SPACERACE.BIN` through
`GINXFER.BIN` [inference; its code is not yet read]. All the files the
layout and exit study needs are now in hand.
