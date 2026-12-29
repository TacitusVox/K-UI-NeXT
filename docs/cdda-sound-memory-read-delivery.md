<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the reader delivers a game's disc read into sound memory, Roadsters (delivery)

Built and packaged 15 December 2026 (CST; packaged 00:17 CST,
America/Chicago). **Console result 15 December: both Roadsters still
crash; shelved** (see the section at the end). The independent read
(15 December) is clean; nothing blocks delivery:
[independent-read.md](evidence/cdda-sound-memory-read/independent-read.md).

- Spec: [cdda-sound-memory-read-spec.md](cdda-sound-memory-read-spec.md),
  approved by the owner ("Build Roadsters fix").
- The diagnosis it follows:
  [round 2b's console diagnosis](evidence/cdda-f1-later-round-2b/console-2026-12-14/diagnosis.md).
- Step 0 and the build checks:
  [evidence/cdda-sound-memory-read](evidence/cdda-sound-memory-read/README.md).
- The base: round 2b's reader `9d30e9155a1e` with round 2b's K-UI
  `fdec3387be2a` ([record](cdda-f1-later-round-2b-delivery.md)). The
  baseline is round 2b's console run of 14 December
  ([result](evidence/cdda-f1-later-round-2b/console-2026-12-14/README.md)):
  both Roadsters stopped on the 0x100 page; Suzuki Alstare US played.
  Nothing is stacked on S5.

## What changed

One behaviour change, in one source commit, the CD music reader only.

- `75d195c7` under `KUI_NATIVE_GD_SOUND_READ` (recipe flag
  `TOY_GD_SOUND_READ`):
  - the low resident: `guest()` hands a VALIDATE outside main RAM to the
    service's map with access `0x40 + align` (4.1 a); the start rebase is
    `(d & 0x1FFFFFFF) | 0x80000000` (b); `write_out` passes the piece's
    source as the map's first argument (c);
  - the worker: the sound map `kui_native_gd_sound_map`. It admits sound
    memory clear of the CD music ring's spans `[0xD040, 0x10000)` and
    `[0x15000, 0x18000)`, writes each piece through the G2 bus under its
    rules (FIFO wait, 8-word bursts, no G2 DMA busy, SR restored), and
    stops with R8 = `0x534D0000 | reason`, R9 = the address. Every other
    request goes to the resident's `native_background_map` unchanged;
  - the stage: binds descriptor KSM1 (trace table + 84) after
    `native_restart_bind`, before the worker call, checking the old map
    value and reading it back;
  - the room trades T1 (`++s->diag.exec_calls`) and T2
    (`++s->diag.requests`); T3 was not needed;
  - with host, mutation and linked tests.
  With the switch off the reader rebuilds `9d30e9155a1e`'s bytes.
- `0c299fc3` the reader-inputs record. No source change.

No report row, no capability bit: the word stays `0xFFC003FF`, so K-UI
gives the 426 programs the same answers (READY 198). K-UI is not
rebuilt. `gui-lines.json` does not change; `installed` stays
`5e555cf70a86` until the owner's run says which K-UI ran.

New file [count]:
- CD music reader: build `75d195c74fd5`, 378,152 bytes, SHA-256
  `b8578e68812111521636742608a9cf2b69bd1e77fd4e96fc8509c7076d0b7ddf`,
  payload 378,088 bytes, CRC32 `1ED8FEB3`; word `0xFFC003FF`, lease
  0x47000; stage end `8CED8908`. Round 2b's recipe with
  `TOY_GD_SOUND_READ=1` (`build.sh new`), at commit 1.

Room [count], within the stop rules: the low resident's image ends at
`8C007E00` (0 bytes free) after T1 and T2; worker +608 bytes (stop 640);
the stage's own +240 (stop 384), stage.bin +880 with the worker blob and
its relocation table; end `8CED8588` → `8CED8908` (161,528 bytes below
`8CF00000`); auxiliary, front page (2,236 of 4,096) and low hook
unchanged; `resident-legacy.bin` equal with the label replaced.

## Checks

Step 0 and the spec's checks 1 to 10; details and outputs in the build
record. In short:
- Step 0: Main `12bda8fa` already contained, no merge; round 2b's reader
  rebuilt to `ed8915b1…d03c`; two VALIDATE callers (the REQUEST's
  destination, GETSCD); no stream code compiled; no `ops.map` writer
  after the bind; `execute()` returns before writing.
- 1: switch off, `ed8915b1…d03c` at commits 1 and 2.
- 2: 2,410 preprocessing units; 0 differ without the switch; 102 open a
  changed file, all equal (one rerun with its generated header); 27 fail
  alike in both trees.
- 3: the new host test (1,780,062,919 assertions), 16 of 16 mutations
  caught; the existing `retail_gd`, `retail_pace`, output and heap tests
  pass.
- 4: the linked pins: only `guest`, the two dispatchers and `write_out`
  change in the resident; the rebase literals, the source argument, the
  map's chain, the stop stub, KSM1 and its relocation, the bind's order,
  the low stack (324 of 352).
- 5: K-UI `fdec3387be2a`'s source with the actual new file: 426 rows,
  none differ from round 2b's; READY 198, Roadsters READY. Production
  admission on the CD music route (and the CART route on
  `be05b52800ec`): PASS, 140 cases.
- 6: the stage check at both ends (`8CED8588`, `8CED8908`): 198 records,
  the same answers.
- 7: every other module keeps its bytes (the installed CD music reader `2169b7ca8619`, the installed and Test 84 duals, the physical root, 24 Windows CE recipes); the CART lease reader rebuilt equals its packaged bytes. Within the new reader: auxiliary, front page and low hook byte-identical, `resident-legacy.bin` equal with the label replaced.
- 8: VGA: handoff, catalog and packaged boot stage; `make test-game-vga`.
- 9: room, above.
- 10: gui-lines, before the build and before packaging: the installed
  `5e555cf70a86` lacks `9d30e9155a1e`, so the archive brings
  `fdec3387be2a`.

## Delivered

- `KUI-CD-Music-soundread-15DEC2026-0017-CST-fdec3387be2a-75d195c74fd5.zip`,
  6,209,209 bytes, SHA-256
  `49161293c1b5b12d7beb2ed5f300fcceb52ec6f5d7665a78e97dcde174a363e5`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | changed | `75d195c74fd5` | 378,152 | `b8578e68…6d0b7ddf` | `1ED8FEB3` |
| `KUI/boot.kui` | retained, exact copy of round 2b's delivered file | `fdec3387be2a` | 3,906,576 | `ed78eb95…6fdd1a00` | `61CF2061` |
| `KUI/runtime.kui` | retained, exact copy of round 2b's delivered file (= `boot.kui`) | `fdec3387be2a` | 3,906,576 | `ed78eb95…6fdd1a00` | `61CF2061` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `8909B2D9F18ED6CE58597D73A102E4C0` | | 154,112 | `52d5705a…d65c0765` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, round 2b's reader | `9d30e9155a1e` | 377,272 | `ed8915b1…8e30d03c` | `AA7728D9` |

- The K-UI files: the owner's card runs S5's K-UI `5e555cf70a86`, which
  does not admit Roadsters. The archive carries round 2b's K-UI, copied
  byte for byte from
  `KUI-CD-Music-f1later2b-14DEC2026-2035-CST-fdec3387be2a-9d30e9155a1e.zip`
  and equal to round 2b's evidence copies, not rebuilt.
- Retained, not in the archive: the CART lease reader `be05b52800ec`,
  every other reader, adapter and helper under `KUI/apps`, the Windows
  CE and Smash Pack modules, banks and selection records, settings,
  virtual VMU cards, saves and games. S5's reader `713ffc33dbcf` and
  K-UI are not in it; the README names their own archive as the way
  back to S5.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- The README's first step: confirm the Diagnostics page's first line
  names `fdec3387be2a` (no photo); if it names another build (S5's
  `5e555cf70a86`), say so before running.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `runtime_package verify` on the three modules;
  `boot.kui` = `runtime.kui` = round 2b's archive members; no model names
  in the text files (`evidence/cdda-sound-memory-read/outputs/package-verify.txt`).
- Packager: `evidence/cdda-sound-memory-read/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each launch (not Restart K-UI). One launch
per game, no videos. Bring back what happened per game and
`KUI/SURVEY/STREAM.TXT`; on a stop page, a photograph of both pages.

| Run | Reader | Disc | `1ST_READ.BIN` CRC-32 | Role |
|---|---|---|---|---|
| R1 | `75d195c74fd5` | Roadsters (PAL, T22901D 50) | `702D56A6` | target |
| R2 | `75d195c74fd5` | Roadsters (US, T22901N), if at hand | `F918AAE8` | target |
| C1 | `75d195c74fd5` | Suzuki Alstare Extreme Racing (US, T17703N) | `3F0D3574` | the one control |

- **Why C1:** after the bind every read of every game goes through the
  changed code (the rebase, the new first argument, the sound map's jump
  to the resident's map). Suzuki US is round 2b's control on the same
  K-UI, reader line and settings, and played with CD music on 14
  December. It shows RAM reads and the CD music ring as before with the
  sound map in place. Host checks 4 to 7 cover every other program's
  route, record and bytes.
- Not run: Rippin' Riders, other CD music games, repeat launches.

**Expected** [estimate], as the spec's section 9: R1 and R2 past the
bootstrap with no page, start-up about 0.2 to 0.8 s longer than a RAM
load of the same bytes, the game's own sounds, the menus and a race; C1
as on 14 December. The reading table is the spec's section 9 and the
archive's README.

## Not established

- Any console behaviour. The start-up cost is an estimate.
- The G2 bus rules are modelled on the host (the mutation check rejects
  each rule's removal); that the console's sound memory takes the bytes
  as modelled, with the sound driver running, is for the run.
- Check 5 compiles K-UI's sources at `fdec3387` in the route harness;
  the K-UI binary itself does not run on the host. The delivered K-UI
  bytes are checked as exact copies of round 2b's.
- Check 2: 27 units fail alike in both trees and were not compared, but
  for the one that opens a changed file (rerun, equal).
- `make test-shared-game-launch` was not run as a whole; the step named
  the spec's checks only.

## Deviations from the spec

- KSM1 sits at trace table + 84, not + 80: the table's KHR1 entry is 16
  bytes.
- The resident's switch is set by a resident-only `private FLAGS` line in
  the recipe, and the stage's sound symbols come from a generated
  `gd_sound_symbols.h` (`tools/gd_sound_symbols.py`).
- The worker grew +608 and the stage's own code +240, above the spec's
  estimates (+312 to +462, +120 to +200) and within its stop rules.
- The stop is a short assembly stub that jumps to the low failure, so the
  page's PR shows the call site in `sound_write`.
- The low stack check follows `check_native_session_controls`' method;
  `check_vmu_native_background.py`'s constants do not fit this layout.
- Check 2 adds round 2b's and S5's dry runs to the spec's `recipes.sh`,
  and reruns the one alike-failing unit that opens a changed file.
- Check 6's reader tree is commit 1 (a clean clone); its K-UI tree is
  `fdec3387`. A first attempt stopped early with no output and was rerun
  unchanged; the rerun is recorded.
- The `resident-legacy.bin` comparison of check 7 is equal with the build
  label replaced (12 bytes), as S5's room check compares it.
- Check 7 used a copy of `readers.sh` with local clones instead of
  `git worktree add`.
- The archive name follows the spec, `KUI-CD-Music-soundread-…`.

## Console result (15 December 2026) and shelving

The owner ran the ZIP (reader `75d195c74fd5`, K-UI `fdec3387be2a`):
"So BOTH Roadsters crash right now." [console]
- Roadsters PAL: "seems normal until it's almost to the main menu and
  just hard reboots."
- Roadsters US: "goes through the intro company logos at about 5 frames
  per second and is horribly slow, until it gets to where I assume is
  right before the main menu is and hard reboots."
- Both now pass the bootstrap, where round 2b stopped them on a fault
  page; both still hard reboot (no stop page) near the main menu.
- The control (Suzuki Alstare US) was not reported. No STREAM.TXT was
  sent.

The owner: "Put a pin in Roadsters for now. We'll fix it later if we
have time." Shelved in [shelved.md](shelved.md). Not diagnosed.
A lead to check first when it is picked up [inference]: the independent
read's N2, the copy into sound memory runs with interrupts masked for
up to tens of ms per visit, which could slow the US intro; and N1, a
wait for the sound bus with interrupts masked. Neither is established.

*Corrected 25 December 2026:* neither lead explains the slow logos. Both sit
in the sound read, and that read is over before the logos
([study](cdda-sound-memory-games-study.md)).

