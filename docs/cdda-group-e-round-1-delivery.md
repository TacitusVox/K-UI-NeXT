<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music group E, round 1: Re-Volt (delivery)

Built and packaged 18 December 2026 (CST; packaged 01:57 CST,
America/Chicago). **Not yet run on the console.** The independent read
of the source commits found no defects; its three low notes are below,
recorded as known, not fixed.

- Spec: [cdda-group-e-round-1-spec.md](cdda-group-e-round-1-spec.md),
  with its section 0 amendment of 18 December (the base Main `187cea66`
  and the CD music reader S5 `713ffc33dbcf`).
- The study it follows: [cdda-group-e-study.md](cdda-group-e-study.md).
- Step 0 and the build checks:
  [evidence/cdda-group-e-round-1](evidence/cdda-group-e-round-1/README.md).
- The base: Main `187cea66`, whose K-UI sources equal the installed
  K-UI `67db511b7a9d`'s tree (`375214250dae`), with the accepted CD music
  reader S5 `713ffc33dbcf`
  ([record](cdda-s5-cached-route-bind-delivery.md)). Nothing is stacked
  on an unrun round.

## What changed

One behaviour change for K-UI: three more programs (Re-Volt PAL, J and
US) are admitted. No reader change.

| Commit | What | Kind |
|---|---|---|
| `a2bb585b` | the spec's section 0 amendment | docs |
| `c3acaac7` | commit 1: layout rule D9, the entry root, under `KUI_NATIVE_ENTRY_ROOT` (`Makefile.dc` `GUI_ENTRY_ROOT ?= 1` on `games_retail.o`, `vmu_native_heap.o`, `vmu_native_layout.o`, `vmu_native_resolution_cache.o`); the key text `layout rule D9 1`; D9 in the three rule-key lists (5/3, S3's 6/4, 5/3); host tests | source |
| `4316cf64` | commit 2: Re-Volt's three zero-tail start rows in `start_rows[]`, after Star Wars Demolition (US); the start-row host test | source |
| `2dd9a4d6` | the reader-inputs record (`config/distribution.json`, `e3d7cf57…f273` → `a2410ae5…23ff`). No source change. **The new K-UI's source** | record |
| `1961e260` | the build's evidence | evidence |

New K-UI [count]: build `2dd9a4d6d048`; `boot.kui` = `runtime.kui`,
4,011,560 bytes, SHA-256
`858a7a47ce78314599f2cc9a9e61655311b432f75e3ea6eb8e8bced2f42f0f69`;
payload 4,011,496 bytes, CRC32 `F6EDACC3`, memory 8,028,772. Built in a
clean worktree at `2dd9a4d6` after `check_gui_lines.py` passed there.
Its Diagnostics top line: `Running K-UI 3.0 RC1 SD runtime build
2dd9a4d6d048`.

## Checks

Step 0, the stage and the spec's checks 1 to 10; details and outputs in
the build record. In short:
- **Step 0**, the launch check over the 426 with S5's actual file (first
  and repeat launch):

  | Tree | READY | Rows differing from the base |
  |---|---|---|
  | base `187cea66` | 195 | — |
  | commit 1 alone | 195 | 0 |
  | commit 2 alone | 195 | 3 (962, 963, 964 gain the zero-tail line, then the same refusal) |
  | both | 198 | 3: 962, 963, 964 UNSUPPORTED → READY |

  The three records are the spec's digests (`bf8611b1…2114`,
  `76b2b847…e57d`, `02b4ee32…0f31`). Repeat launches read the stored
  record (S3).
- **The prefix SHA (S2)**, K-UI's own calls on the originals: all three
  resume from mark 42 (2,752,512); rehashed 56,512 / 56,928 / 53,600
  bytes; each digest equals its row.
- **The stage** (S5's source, end `8CED84A8`): 198 records; the base's
  195 unchanged; the three new ones hold replay, release head, coherence
  and placement, with `stack_today` true at `8C00F3BC`.
- 1: the base rebuilt by the recipe gives payload CRC32 `743C86AB`, not
  the installed `C351A138`. The cause was not chased, as instructed; so
  there is no CONTROL pair.
- 2: switch off: 2,180 preprocessing units; 2,153 equal, 27 fail alike
  (missing generated headers), 0 differ; 119 open a changed file, all
  equal. Only K-UI's runtime recipe carries the switch, on 4 objects.
- 3: host cases pass: layout rules 7,367 checks (off) / 7,747 (on);
  start-row 330 / 429 / 1,759; cache entry root 159,970;
  `make test-shared-game-launch` rc 0.
- 4: step 0's "both" row; every other row equal.
- 5: the stage, above.
- 6: every other module keeps its bytes: the CD music recipe
  `2169b7ca8619`, the installed and Test 84 duals, the physical root, 24
  Windows CE recipes (0 differ), CART `be05b52800ec` and S5 rebuild to
  their packaged bytes.
- 7: the disc check, for the record: the routine `8C01301C` is named in
  0 of 3; the function-1 head in 3 of 3.
- 8: room, below.
- 9: VGA: `make test-game-vga`, 64 profiles.
- 10: K-UI's admission with S5's actual bytes and CART: 140 cases.
- The new K-UI: `runtime_package verify` passes for both files and S5;
  `stage_distribution.py --verify-gui` passes (1,556 checks) with S5 in a
  scratch KUI tree.

## Room [count]

| | Base | New |
|---|---|---|
| `.text` | `8C010000`–`8C234E80` | `8C010000`–`8C235100` |
| LOAD segments | `8C010000`, `8C236000`, `8C3E18A8` | `8C010000`, `8C236000`, `8C3E1974` |
| Code room below `8C236000` | 4,480 | 3,840 |
| Payload | 4,011,292 | 4,011,496 |
| Memory | 8,028,580 | 8,028,772 |

Code +652 (`vmu_native_layout.o` +628, `games_retail.o` +24), read-only
+205 (`vmu_native_heap.o` +168, `games_retail.o` +37), within the stop
rule (+1,024 / +512). No crossing; the same sections in the same order.
The spec's estimate was +572 / +201.

## The independent read

No defects. Its three low notes, **recorded as known, not fixed** (no
code change):
1. D9 does not count roots that other passes saw. This follows the D2
   precedent.
2. There is no D9-specific unit test of the D12-bit gate through
   `layout_from_bound`. The code at `vmu_native_layout.c:791` is correct.
3. Files of exactly the three `whole` sizes take the tail-key branch,
   which costs a few checks with the same answer.

## Delivered

- `KUI-CD-Music-groupE1-18DEC2026-0157-CST-2dd9a4d6d048-713ffc33dbcf.zip`,
  6,126,805 bytes, SHA-256
  `a81e2d1ff54a70229b29b1b8c8a152671837e9a3952f9f71a14009303c2a6cab`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `2dd9a4d6d048` | 4,011,560 | `858a7a47…2f0f69` | `F6EDACC3` |
| `KUI/runtime.kui` | changed (= `boot.kui`) | `2dd9a4d6d048` | 4,011,560 | `858a7a47…2f0f69` | `F6EDACC3` |
| `KUI/apps/games/retail-native-cdda.kui` | retained, exact copy of S5's delivered file | `713ffc33dbcf` | 377,044 | `74aeedca…4a15f369` | `E9CBD75C` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `1FFCD76A2BF69E4A8C13C468F0C4749A` | | 154,112 | `dafa11e4…32444b72` | |

- No CONTROL folder: check 1 did not reproduce the installed K-UI's
  CRC `C351A138`. The README tells the owner to back up the current
  `KUI/boot.kui` and `KUI/runtime.kui` first; that backup is the way
  back.
- Retained, not in the archive: the CART lease reader `be05b52800ec`,
  every other reader, adapter and helper under `KUI/apps`, the Windows
  CE and Smash Pack modules, banks and selection records, settings,
  virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- The README's first step: confirm the Diagnostics page's first line
  names `2dd9a4d6d048` (no photo).
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `runtime_package verify` on the three modules;
  `boot.kui` = `runtime.kui`; the reader equals S5's evidence copy; no
  model names in the text files; README lines at most 69 characters
  (`evidence/cdda-group-e-round-1/outputs/package-verify.txt`).
- Packager: `evidence/cdda-group-e-round-1/package.py`; copies of the
  README, INVENTORY and SHA256SUMS there as `package-*`; the K-UI pair as
  `kui-boot-2dd9a4d6d048.kui` and `kui-runtime-2dd9a4d6d048.kui`.
- `gui-lines.json`: `installed` is `2dd9a4d6d048`, delivered, not yet
  run; `previous` is `67db511b7a9d`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each launch (not Restart K-UI). One launch
per game. End with the report gesture. Bring back
`KUI/SURVEY/STREAM.TXT`, `KUI/apps/games/launch-timing.txt` and one line
per run; photos of stop pages only, no videos.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Before | Look for |
|---|---|---|---|---|
| R1 | Re-Volt (PAL, T8107D-50) | `73EB47AF` | refused | no refusal; the game starts, the pad works; a race to its end with music; back to the menus and a second race |
| R2 | Re-Volt (US, T-8109N), if at hand | `070F7850` | refused | the same |
| R3 | Re-Volt (J, T-8101M), if at hand | `778C5BF7` | refused | the same |
| C1 | Dave Mirra Freestyle BMX (PAL, T8120D 50) | `94735121` | played (A1, S5) | as before |

- **Why C1 (the one control):** it is the accepted program of the same
  record kind (a zero-tail row, DIRECT32, exit family 7, this reader),
  and K-UI reads it through the rule-key list this round changes. Host
  checks (step 0, the stage, check 6) cover every other program's route,
  record and reader bytes.
- Not run: the other CD music games (host checks cover them); a disc not
  at hand.

The reading table (spec 7; the README has it in plain words):

| Result | Meaning |
|---|---|
| The three play with music; C1 as before | Accept round 1 for Re-Volt |
| K-UI still refuses Re-Volt | The wrong K-UI ran, or the reader lacks bit 26: check the Diagnostics line and the reader's CRC |
| A page at the start (exit or stage) | Read the page's fields before any change; compare with Dave Mirra's 14 December page (A1's diagnosis) |
| Re-Volt starts, then hangs in play with no page | The lease beside the pool: read [lease-starves-pool.md](lease-starves-pool.md) first |
| C1 fails and Re-Volt plays | A fault in the shared key list or the build; revert to the base and compare |

## Not established

- Any console behaviour.
- Re-Volt's play past its first heap start, its saves and its own exit;
  its heap use beside the lease in play (pool 13.9 MB, lease 290,816
  bytes).
- Whether Re-Volt names its BIOS disc check on the console (check 7 is
  static).
- The zero-tail launch time on Re-Volt.
- Check 1's mismatch cause (`743C86AB` against `C351A138`); so no
  CONTROL pair.
- A K-UI built with `GUI_ENTRY_ROOT=0`; check 2 is preprocessing, as the
  spec says.
- The exit-rules runner's states before marks, on commit 2 (a container
  restart split the run; commit 2 changes only code under the switch
  and a test).
- The read's three low notes, above, are not fixed.

## Deviations from the spec

- **The reader-inputs record** (`2dd9a4d6`): the fingerprint moved
  because reader recipes list `Makefile.dc` and the changed layout and
  heap files, though they compile them without the switch (check 2).
  The K-UI build refuses a stale fingerprint. It follows `4d8a905e` and
  `f45cecf8`, after check 6 showed every reader rebuilds to its bytes.
- **Commit 1 was amended once before delivery** (`a2617413` →
  `c3acaac7`; commit 2 `fbf4a77d` → `4316cf64`): the witness test now
  allows a fourth consumer of `GMCACHE_LIST_FIXTURE_FLAGS`, with the
  switch on it only. Step 0, the stage, the probes and check 6 ran on the
  pre-amend trees, whose other sources are identical. Nothing was pushed.
- The D9 host test uses authored code at the pass level; "found under D9
  only, and only with the D12 bit" is shown on the originals by
  `d9_probe`.
- The start-row test's authored allocator is TAIL32 (line 2 admits TAIL32
  and DIRECT32 alike).
- No CONTROL pair, though the amendment named `67db511b7a9d` (check 1).
- The ZIP name carries S5's build in place of `75805fbde542` (the
  amendment); C1 is kept (the coordinator's brief).
