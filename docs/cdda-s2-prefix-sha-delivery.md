<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: fix S2, K-UI takes the zero-tail prefix's SHA-256 from the whole-file pass (delivery)

Built and packaged 14 December 2026 (CST; packaged 20:22 CST, America/Chicago). **Not yet run on the console.**
The independent read of the source commit was not run here (the coordinator runs it).

- Spec: [cdda-s2-prefix-sha-spec.md](cdda-s2-prefix-sha-spec.md). The owner asked for S2 to be built now, beside
  round 2b and S1, as its own K-UI candidate from the accepted pair.
- The diagnosis it follows:
  [evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md)
  (row S2).
- Step 0 and the build checks: [evidence/cdda-s2-prefix-sha](evidence/cdda-s2-prefix-sha/README.md).
- The base: K-UI `24e67e824a4c` with the CD music reader `75805fbde542`
  ([cdda-disc-check-a1-delivery.md](cdda-disc-check-a1-delivery.md)). Round 2b, S1 and group E are not in this
  K-UI.

## What changed

One behaviour change, in one source commit, K-UI only.

- `0b5abffe` under `KUI_NATIVE_ZERO_TAIL_MARKS` (Makefile.dc `GUI_ZERO_TAIL_MARKS ?= 1`, on `vmu_native_heap.o`
  and `games_retail.o`): a zero-tail row's prefix SHA-256 resumes from the whole-file pass's nearest 64 KiB state
  (`kui_sha256_prefix_digest`) instead of hashing the 3.3 to 3.7 MB prefix again. The answer, the cut, the record
  and every log line are the same. With host tests.
- `2fba4079` the reader-inputs record. No source change.
- `5e555cf7` merges the coordinator's line `98cae0f3` (AGENTS.md and a docs record), which
  `check_gui_lines.py` named. No source change.
- Before them, the branch already held remote Main `12bda8fa` (merge `01d86798`). Main changes K-UI's browser
  export paths and the VGA guard's spelling, not the launch path (admission, records, SHA-256 passes): see the
  evidence's `outputs/main-launch-path.txt`. So the console comparison against `24e67e824a4c` measures S2.

New file [count]:
- K-UI build `5e555cf70a86`: `runtime.kui` and `boot.kui` identical, 3,906,204 bytes, SHA-256
  `f1b41de771524c66cb91f1adf915ff41e617e3fedbcc5966cf66f7b8ad9717ad`, payload 3,906,140 bytes, memory 8,273,892,
  CRC32 `3A558CA4`.

Room [count], within the stop rule: code +224 bytes over the merged base (`50a471027a98`), `.text` ends
`8C21E2C0`, 7,488 bytes below `8C220000`; read-only and data +0; `runtime.kui` +0, no second 8 KiB step. The
merged base already crosses `8C21E000` (Main's +544 code bytes), so against `24e67e824a4c` the file is 8,224 bytes
larger and the read-only sections start at `8C220000`. Payload left 288,164 bytes; memory left 114,716.

## Checks

Step 0 and the spec's checks 1 to 9; details and outputs in the build record. In short:
- Step 0: the merged base's own K-UI built at `50a47102` (`26a3454b…`); it replaces `24e67e824a4c`'s bytes as the
  switch-off base, since Main's merge alone changes K-UI's bytes and layout.
- 1: switch off gives `26a3454b…` byte for byte at commits 1 and 2.
- 2: the flag on exactly `vmu_native_heap.c` and `games_retail.c`.
- 3: the exit-rule host tests in all 14 states with the new `marks` state; the prefix sweep (14 zero-tail
  prefixes at any 32-byte multiple, and the resumed digest for 1,066 prefix lengths against a plain pass); Dave
  Mirra PAL and US pass with their whole file's marks; `test_sha256_prefix.c` passes; the witness test stops only at
  its known statement.
- 4: the 426 with `75805fbde542`: 0 rows differ from A1's, byte-identical, READY 195.
- 5: two launches of the 426: no difference but the six zero-tail rows' SHA-256 bytes, each 3,342,336 to 3,735,552
  bytes fewer, first and repeat alike; identical to the spec's step 0 rows.
- 6: room, above.
- 7: every reader keeps its bytes (the installed CD music reader, the two duals, the physical root, 24 Windows CE
  recipes); `75805fbde542` and `be05b52800ec` rebuild to their bytes.
- 8: the K-UI delivery checks (`gui.sh`), the production admission of both installed readers, VGA.
- 9: `check_gui_lines.py` before the build (after the merge) and before packaging.

## Delivered

- `KUI-S2-prefixsha-14DEC2026-2022-CST-5e555cf70a86.zip`, 11,503,274 bytes, SHA-256
  `34eb352c37cce18356c0ef469666dc236f7ffa35ee6d7c86432c97bf80bdbd13`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/runtime.kui`, `KUI/boot.kui` | changed (Part B), identical | `5e555cf70a86` | 3,906,204 | `f1b41de7…ad9717ad` | `3A558CA4` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `F553685B097F0E104CCD912D1DB3638C` | | 154,112 | `6e0c5fa7…f6cb9c4e` | |
| `CONTROL/KUI/runtime.kui`, `CONTROL/KUI/boot.kui` | control and Part A, identical | `24e67e824a4c` | 3,897,980 | `ffe0156e…3f19b18c` | `AE031F93` |

- Retained, not in the archive: the CD music reader `75805fbde542`, the CART lease reader `be05b52800ec`, every
  other reader, adapter and helper under `KUI/apps`, the Windows CE and Smash Pack modules, banks and selection
  records, settings, virtual VMU cards, saves and games.
- No reader, no KUP, no updater catalog entry, no bank, no activation record, no user data.
- Before each part the owner checks the Diagnostics page's first line (no photo): Part A names `24e67e824a4c`,
  Part B `5e555cf70a86`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt` all OK, no extra file;
  `runtime_package verify` on all four K-UI files; boot = runtime in both pairs
  (`evidence/cdda-s2-prefix-sha/outputs/package-verify.txt`).
- Packager: `evidence/cdda-s2-prefix-sha/package.py`; copies of README, INVENTORY and SHA256SUMS there as
  `package-*`.
- `docs/gui-lines.json`: `installed` is now `5e555cf70a86`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; the same images, card and settings for every run; a cold
CD boot from the copied root before each launch (not Restart K-UI). One phone video per launch: one launch per game
in each part, by the owner's standing request of 15 December. Part A on the CONTROL K-UI first, then Part B on the
new K-UI, then C1. `STREAM.TXT` is copied once, before Part A. Bring back the videos (or the times),
`KUI/SURVEY/STREAM.TXT` and one line per run.

| Run | K-UI | Disc | `1ST_READ.BIN` CRC-32 |
|---|---|---|---|
| A1 | `24e67e824a4c` (CONTROL) | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` |
| A2 | `24e67e824a4c` (CONTROL) | Star Wars Demolition (PAL, T13010D-05) | `ED2B99ED` |
| A3 | `24e67e824a4c` (CONTROL) | Vigilante 8: Second Offense (PAL, T13002D) | `8B124A00` |
| B1 | `5e555cf70a86` | Dave Mirra Freestyle BMX (PAL) | `94735121` |
| B2 | `5e555cf70a86` | Star Wars Demolition (PAL) | `ED2B99ED` |
| B3 | `5e555cf70a86` | Vigilante 8: Second Offense (PAL) | `8B124A00` |
| C1 | `5e555cf70a86` | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` |

Marks on the video: M0, the owner starts the game in K-UI; M1, the reader's first screen ("LOADING OWNER IP AND
EXECUTABLE"). Per run: M1 − M0 (K-UI to the reader), and whether the game plays. M4 (the game's first picture) may
be noted; S2 does not change it.

- **Why the A runs:** no console timing of this phase exists; the measurement checkpoint asks for a baseline with
  the same settings in the same session.
- **Why C1 (the one control):** K-UI's layout differs from `24e67e824a4c` (the crossed layout: the read-only
  sections at `8C220000`) and every launch runs the new code. F1 Racing Championship is an ordinary, whole-file,
  late-route launch that played on `24e67e824a4c` with `75805fbde542`. Host checks 4, 5 and 7 cover every other
  program's route, record and the readers' bytes.
- Not run: the US discs of the three games (the same code path; check 5 shows their answers unchanged), and every
  other CD music game.

**Expected** [estimate]: M1 − M0 about 16 to 24 s on Dave Mirra in Part A and about 1.5 to 1.7 s less in Part B;
the time after M1 the same; all four games play.

The reading table is the spec's section 9 without the repeat launches, and the archive's README:
- M1 − M0 shorter by 1 s or more on all three and all play: S2 works; then S3 by its spec, with this K-UI as its
  CONTROL.
- The same within about 0.5 s: the owner's Diagnostics check names the K-UI that ran; if it was `5e555cf70a86`,
  one copied `launch-timing.txt` of a Dave Mirra launch on each K-UI (`phase.mde_extent`), diagnosis at medium
  effort.
- A zero-tail game refused before launch in Part B only: a build defect; check 5's harness names the path.
- A page, fault or hang after the reader's first screen in Part B only: not S2's code; run the same disc on
  CONTROL.
- C1 differs: stop; run it on CONTROL.
- A1 to A3 differ from the owner's earlier experience: not S2; note it.

## Not established

- Any console behaviour. **Every time is an estimate**; the SHA-256 rate is the median of earlier K-UI builds.
- A crossed K-UI on the console (unless round 2b's runs first).
- The owner's spread on M1 − M0 by video, with one launch per game; 1.5 s in 16 to 24 s may sit near it.
- Not measured, by the owner's request of 5 December: a copied `launch-timing.txt` per run; the base's other known
  failures; `make test-shared-game-launch` as a whole.
- The independent read of `0b5abffe`.

## Deviations from the spec

- The switch-off base is the merged base's K-UI `50a471027a98`, not `24e67e824a4c`'s bytes (the brief: Main's
  merge alone changes K-UI's bytes and makes it cross `8C21E000`).
- The coordinator's line was merged (`5e555cf7`) at check_gui_lines.py's request; the K-UI carries the merge's
  build ID.
- One launch per game (the owner's standing request of 15 December) in place of the spec's first and repeat pairs.
- The archive name follows the brief, `KUI-S2-prefixsha-…`, not the spec's form.
- The host tests add a prefix sweep (the brief: any prefix length, including lengths that are not multiples of 64
  or of 64 KiB) beside the spec's cases.
- Check 7 compares `04cab01c` with the delivered merge `5e555cf7`.

## Console result and acceptance (15 December 2026)

One launch per game on K-UI `5e555cf70a86` with S1's reader `84b6a23bde6c`
(the owner kept S1's reader on the card; S2 changes only K-UI, so S1 Part B
is the matching baseline). K-UI's phase: about 2 to 3 s shorter on Dave
Mirra, Star Wars Demolition and Vigilante 8 (PAL each); each reached its
game; F1 Racing Championship reached its intro.
[Console evidence](evidence/cdda-s2-prefix-sha/console-2026-12-14/README.md).
The owner: "Accept S2 and build S5 with Suzuki". **Accepted 15 December.**
