<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: early SDK CART fix, syInt 1.05's nesting install routine (delivery)

Built, read and packaged 12 December 2026 (CST; packaged 21:29 CST,
America/Chicago). **Delivered; not run on a console. No result yet.**

- Spec: [cdda-early-sdk-cart-spec.md](cdda-early-sdk-cart-spec.md).
- Diagnosis: [evidence/cdda-early-sdk-cart-2026-12-12](evidence/cdda-early-sdk-cart-2026-12-12/README.md).
- Build checks: [evidence/cdda-early-sdk-cart-round](evidence/cdda-early-sdk-cart-round/README.md).
- The round it follows: [cdda-early-sdk-round-1-delivery.md](cdda-early-sdk-round-1-delivery.md).
- The owner's words: "Yes, package it on Opus medium".

## What changed

One behaviour change, in the CD music reader's stage only (spec 3.1).
Under its existing switch `KUI_NATIVE_SCI_EARLY_LOOP` (set by
`TOY_EARLY_SDK=1`), with the loop initializer, `early_nesting_common()`
takes syInt 1.05's install routine (its own fingerprint and nine role
loads) in place of the reviewed one. CART Flag to Flag (U) and Super
Speed Racing (J), which switch syInt to its nesting mode before the
start-up call, pass the table check with the nesting handler. K-UI
does not change.

- Commits:
  - `8f3c7cac` the stage change in `src/core/native_sdk_sci_family.inc`
    and its host test `tests/test_native_sdk_sci_early_family.c`.
  - `77142457` the reader-inputs record; `c650dd86` the build evidence.
- New reader [count]: build `8f3c7caca525`, 366,372 bytes, SHA-256
  `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d`,
  payload CRC32 `50288D09`. Built by
  `evidence/cdda-early-sdk-cart-round/build.sh new`: round 1's recipe
  (`TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1`) in a clean
  worktree at `8f3c7cac`.
- Room [count]: stage +252 bytes, stage end `8CED59E8` → `8CED5AE8`;
  worker byte-identical apart from the label, 3,940 free to its stack.
- On the model's memory at all 354 start-up calls: exactly 10 answers
  change, −1 to 1 (CART, Super Speed Racing, Sydney 2000 ×8). Sydney
  2000 stays refused by K-UI before launch (its exits).

## Checks

From the build record [program, count]; outputs in its folder.

| # | Kind | Result |
|---|---|---|
| 1 | original-backed, production code | Pass. The diagnosis's rerun with the new source: all eight outputs equal the stored ones; 10 answers from −1 to 1, 344 unchanged; switch off, 354 of 354 equal to the base |
| 2 | original-backed | Pass. `static_all.py` equal to the stored counts; on the live memory at the call, `early_family()` 1 with the nesting handler (CART `8C0DBDC4`, Super Speed Racing `8C0DBB44`) |
| 3 | authored model | Pass. The four named cases with the switch on; 827,803 existing checks with it off, equal to the base |
| 4 | linked | Pass. `TOY_EARLY_SDK=0` gives `971504bf…a702a701` (`87b0cf7e4123`); round 1's source gives `2fa4d805…9a702865` (`2e92c839c1aa`); the other readers and the 24 CE recipes do not differ |
| 5 | linked | Pass. `make test-game-vga` (64 profiles); VGA handoff, catalog and boot stage in the new module |
| 6 | linked | Pass. `runtime_package verify`; `--verify-gui` of K-UI `daa1ec0316e1`; K-UI's production CD music route admission of the exact new module (122 cases); `check_gui_lines.py --installed-has c0f17b54` |
| 7 | linked | Pass. Stage +252 bytes, under the 1 KiB stop; worker unchanged |

### Where the spec was wrong

From the build record (7 points). None opens a launch the spec did not
intend.
- The change has no switch of its own: it sits under
  `KUI_NATIVE_SCI_EARLY_LOOP`. So check 4's "switch off" gives
  `87b0cf7e4123`'s bytes; `2e92c839c1aa`'s come from round 1's source.
- The loop parameter, its argument and the fingerprint choice are
  macros, empty without the switch, so the preprocessed source without
  it is today's token for token.
- The nine-role table is a static 27-byte table in
  `early_nesting_common()`, beside today's four-entry table.
- Check 1's second build is named "prototype" by `compare.py`; here it
  is the new source.
- Check 3's loop fixture takes the loop initializer and syInt 1.05's
  routine from CART (`--loop PATH`); "one of the nine loads naming
  another word" runs for each of the nine loads in turn. The test has
  no make target.
- Check 6: the CD music reader is not in the staged distribution, so
  the exact module's admission is
  `make test-games-native-cdda-route CDDA_READER_MODULE=...`.
- Room: +252 bytes measured against +0.2 to 0.4 KB estimated.

### The independent read

One read of the change against the spec. All four of its questions
hold. No blocking finding. Findings:
1. **The stage-end tests were not run.** `tests/test_stage_tv60.py`,
   `test_stage_memory_fit.py` and `test_stage_low_keep.py` require only
   a stage end below `8CF00000`; the discovery-scope test requires one
   below `8CFE0000`. The new end `8CED5AE8` is below both. The route
   re-bind linked test needs the stage end `8CED5AE8` passed
   explicitly: its default `8CED4FC8` is stale. The owner chose to
   package without running them.
2. Low, latent: the image-only finder would report the nesting handler
   if it were ever compiled with the loop switch. No build does.
3. Low: the new host test has no make target and needs the private
   originals.

Nits: one overlong comment line; the test's "another word" case shifts
the literal only; a 0x32-byte restore over a 0x2E-byte initializer is
harmless.

Not checked by the read: the nesting stack's depth, nested interrupts,
and the games' sound driver.

## Delivered

- `KUI-CD-Music-Early-SDK-CART-12DEC2026-2129-CST-8f3c7caca525.zip`,
  441,016 bytes, SHA-256
  `fa7f7803c71e61eb66362b811afa07bd7b40dca4ef1d281818a5186e9caa6b98`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | changed | `8f3c7caca525` | 366,372 | `8af84653…8620c49d` | `50288D09` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `D78737637878C88594BF7413328DD1C8` | | 154,112 | `61ee5124…2e9f0dbb` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | to go back | `2e92c839c1aa` | 366,120 | `2fa4d805…9a702865` | `0AFE03D3` |

- Retained, not in the archive: K-UI `daa1ec0316e1` (`KUI/boot.kui`,
  `KUI/runtime.kui`), every other reader, adapter and helper under
  `KUI/apps`, the Windows CE and Smash Pack modules, banks and
  selection records, settings, virtual VMU cards, saves and games.
- No K-UI, no KUP, no updater catalog entry, no bank, no activation
  record, no user data.
- K-UI: `python3 tools/check_gui_lines.py --installed-has c0f17b54`:
  PASS, the installed K-UI `daa1ec0316e1` contains `c0f17b54d131`
  (`evidence/cdda-early-sdk-cart-round/gui-lines.txt`). The README's
  first step: confirm that the Diagnostics page's first line names
  `daa1ec0316e1`. `gui-lines.json` is unchanged: no K-UI delivered.
- CONTROL bytes: round 1's accepted reader from
  `evidence/cdda-early-sdk-round-1/retail-native-cdda-2e92c839c1aa.kui`.
  Nothing rebuilt.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK; every file's size and SHA-256 equal to `INVENTORY.json`; no
  extra file; `runtime_package verify` on both readers
  (`package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-cart-round/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`; its run in
  `package-run.txt`.

## The round

Spec 5.2. Background loading New (X), CD music On, Virtual VMU Off; a
cold boot each time; the report saved at the end of each run. The owner
checks the Diagnostics first line names `daa1ec0316e1` first.
- Run 1: CART Flag to Flag (U, MK-51007), a race. Before: page 0A, 07.
- Run 2: Super Speed Racing (J, HDR-0013), a race. Not run before.
- Controls, optional and quick (this fix changes only the stage's
  table check): C1 KOF Dream Match 1999 (US), C2 POD SpeedZone (US), C3
  Toy Commander (PAL); optionally Wetrix+ again.
- Bring back `KUI/SURVEY/STREAM.TXT`. What to note: if a game stops on
  a page, its phase and detail; if the music stops while play goes on.
  To go back: the CONTROL reader over the card's. What each result
  means: spec 5.2's result table.

## Console result, 12-13 December 2026

Owner's run of reader `8f3c7caca525` on K-UI `daa1ec0316e1`. Background
loading New, CD music On. Evidence:
`evidence/cdda-early-sdk-cart-round/console-2026-12-13/` (STREAM.TXT,
its decode, the pages copied from the photos; photos not committed).

- [console] Both round games stop on the reader's fault page, code
  `00000100`, at `A05F6C18`, value 0, expect FFFFFFFF. Neither plays.
  - CART (U, MK-51007): game PR `8C005644`, R13 `00000011`, SP
    `8C007F7C`, FROM `8C008224`.
  - Super Speed Racing (J, HDR-0013): game PR `8C006D8A`, R13
    `00000001`, SP `8C007F7C`, FROM `8C005A54`.
- [console] STREAM.TXT (ID D78737637878C88594BF7413328DD1C8): both
  launches record build `8f3c7caca525`; "no report saved" for either.
- [code] The table check (round 1's 0A/07) passed in both games.
- **Corrected 13 December** (first written 12-13 December as "the game
  reached the system exit and the low resident's hook caught it"; that
  was wrong). [code] Code 0x100 is only the page's default when the
  worker holds no error (`vmu_native_passive.c:1945`). SP `8C007F7C`
  fits one caller only: the reader's own GD service stop,
  `report_fault()` in `kui_retail_resident_dispatch` (`jsr` at
  `8C006EA6`). A real caught exit shows SP `AC007FB8`. So the reader
  stopped both games on a failed image read or a refused disc request;
  the page cannot say which. The register row and dump are stale RAM.
  Diagnosis: [cdda-early-sdk-cart-exit-diagnosis.md](cdda-early-sdk-cart-exit-diagnosis.md).
  `docs/freestyle-low-keep-result.md` decoded the same page shape on
  9 December.
- [inference] The nesting-mode lead given at first is refuted as stated
  (no exit was taken). Whether nesting mode causes failed card fetches
  is neither shown nor excluded.
- Controls: not run this round.
- Not accepted. The accepted pair stays reader `2e92c839c1aa` with
  K-UI `daa1ec0316e1`; the CONTROL reader in the ZIP puts it back.
- Process note: the host emulator stops at the memory set-up call and
  has no interrupts, controller transfers or drive. This record's "Not
  established" list named nesting and nested interrupts, but the round
  was asked for without saying plainly that CART could stop at this
  step.
- [console] 13 December, CART with CD music Off and Background loading
  New: K-UI's New reader `retail-native-dual.kui` refused before launch
  ("SDK not recognized ... Set Background loading Off"). Expected: only
  the CD music reader knows the early SDK. The diagnosis's Run 1 had
  wrongly said K-UI would pick the Standard reader by itself; the run
  needs Background loading Off
  (`evidence/cdda-early-sdk-cart-round/console-2026-12-13-run1/`).
- [console] 13 December, CART with Background loading Off, CD music Off:
  the standalone New reader (build `9e2427c951f6`) stops before the game,
  "NEW STANDALONE NEEDS SDK SCI FAMILY", detail `FFFFFFFF`. No reader but
  the CD music reader can start CART today
  (`evidence/cdda-early-sdk-cart-round/console-2026-12-13-run1b/`).
- Next: the no-build run cannot be made (above). The follow-up study
  ([cdda-early-sdk-cart-disc-stop-study.md](cdda-early-sdk-cart-disc-stop-study.md))
  narrows the cause but cannot settle it on the host; its page spec
  ([cdda-early-sdk-cart-stop-page-spec.md](cdda-early-sdk-cart-stop-page-spec.md))
  is the one build that settles it. Not built yet.
- Built and delivered 13 December: reader `990176ee5645`, [record](cdda-early-sdk-cart-stop-page-delivery.md).
- F1, a 0x37000 lease for CART and Super Speed Racing: built and delivered 13 December, K-UI `d72ce8cbc8c1` and reader `be05b52800ec`, [record](cdda-early-sdk-cart-lease-delivery.md).

## Not established

- Any console behaviour. Whether CART and Super Speed Racing start,
  keep their pad and play their music on the nesting handler is the
  round's question.
- The stage-end tests and the route re-bind linked test at the new
  stage end (the read's finding 1): not run, by the owner's choice.
- The nesting stack's depth on CART (top `8C312370`), nested
  interrupts, and whether the games' embedded sound driver plays
  through the reader.
- The stage's own SH code was not executed; its route code was, on the
  host.
- Everything under "Not established" in the spec and the build record
  stands.
