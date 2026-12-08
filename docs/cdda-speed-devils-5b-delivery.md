<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix 5b: delivery (CD music reader only)

Status: **delivered 8 December 2026, 06:18 CST.** Spec:
[cdda-speed-devils-5b-spec.md](cdda-speed-devils-5b-spec.md). Evidence:
`docs/evidence/cdda-speed-devils-5b/`. **Run on the console the same day
(US): races load; no music; the menus' car and track pictures garbled.
See the [result](cdda-speed-devils-5b-result.md).**

The owner, 8 December 2026: "Build 5b and drop driver resets". The second
half is H1's room choice (option (b), drop the DRIVER RESTARTS row). It is
recorded in [the H2 spec, section 1](cdda-h2-spec.md#1-h1-readiness) and
is not part of this build: this reader keeps S's row.

Baseline: K-UI `945f4e0a836c` (installed, not changed) with the CD music
reader `8e900dc4b1a8`, fix S ([record](cdda-d1-s-delivery.md)).

## What changed

- **`5aeb3aa0` (code):** the switch `TOY_MEMORY_FIT=1`
  (`-DKUI_GAME_MEMORY_FIT=1`, stage object only), in this build's recipe
  only. Off by default; with it off nothing is compiled in.
  - **The catalog** (`include/kui/game_memory_fit_catalog.inc`): the
    spec's three entries and five edits, in the VGA catalog's structures.
  - **Identification** (`include/kui/game_memory_fit.h`, called beside
    `native_tv60_identify` in `src/loader/retail_stage.c`): product,
    version, area slot, size and CRC-32 of the loaded program, then every
    expected halfword. It shows `MEMORY FIT: <product>`, or
    `MEMORY FIT: NOT APPLIED - <product>` and keeps no profile.
  - **Apply** (`kui_native_vga_handoff`, `src/loader/native_game_vga_stage.inc`):
    after the VGA and TV catalogs, by `kui_game_vga_apply_profile` with no
    SHA and no spans. It checks everything again and writes all or
    nothing. The handoff runs after the relay has installed the reader's
    hooks and before the cache publication (`src/loader/retail_stage.S`).
- **`9397ec6f` (tests):** the host test (`tests/test_game_memory_fit.c`,
  `.py`), the linked test (`tests/test_stage_memory_fit.py`), and a change
  to `tests/test_stage_tv60.py` (below). No mutants.
- **`fc964fe1`:** the reader-inputs record.
- **`f705c2f4` (test):** the review's fix to `tests/test_stage_tv60.py` (below).
- **Not changed:** K-UI, every other module and recipe, menus, start-up,
  branding and the updater. Manual copy only; no updater catalog entry.

### Where the build departs from the spec

- **One existing test changed.** With two catalogs calling the same apply
  step, GCC keeps one outlined copy (`_kui_game_tv60_apply.constprop.0.isra.0`)
  that both call. `test_stage_tv60.py` expected exactly two direct apply
  calls and failed on that shape, not on behaviour. It now accepts either a
  direct call or a call to a wrapper that itself checks the profile's CRC,
  SHA and span count, passes no SHA and calls the VGA apply. It passes on
  this reader and on S's recipe.

## Delivered

`KUI-CD-Music-Memory-Fit-08DEC2026-0618-CST-5aeb3aa09710.zip`: 430,318
bytes, SHA-256
`ff6f05a3ebd8471ca1c3e8772dda04e1367a175f082b7c7810b8850e88671e9d`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `5aeb3aa09710` | 360,940 | `4e491310…04a3d1fd` | `A82DCFB4` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `8e900dc4b1a8` | 360,344 | `72a4c7b6…19509938d` | `59BA5558` |

- `CONTROL/` is fix S's delivered file, checked against its recorded hash.
- The new reader's bytes are also in
  `docs/evidence/cdda-speed-devils-5b/retail-native-cdda-5aeb3aa09710.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 618a538c` passes.
  The README asks first for the Diagnostics first line.

## Room

- **The stage** ends at `8CED45A8` (S's: `8CED4348`, +608 bytes), below
  `8CF00000`.
- **The worker:** `native-worker.bin` and `worker.bin` are the same size
  as S's and differ only in the 12-character build label (24 and 12
  bytes). H1's room is as S left it: 16 bytes of code, 4 of data.

## Checked on the computer

The spec's checks 1 to 7 (`build.sh`, `build-output.txt`, `checks.txt`,
`sites.txt`), in a clean worktree at `9397ec6f`, whose build inputs equal
`5aeb3aa0`'s:

| Check | Result |
|---|---|
| 1. Host test, on the three originals | Each matches only its own entry. Only the listed halfwords change; the words read 417,792 and 9,175,040 (US, JP), 419,840 and 9,175,040 (PAL), from 0x00066800 and 0x00900000. One wrong expected value, or another product, version, area slot, size or CRC, writes nothing |
| 2. VGA | `make test-game-vga` and `tools/check_native_test_vga.py` pass |
| 3. Linked | `test_stage_memory_fit.py`: the table, edits and both line texts are in the stage and the module; the handoff applies VGA, TV, then memory fit, with no SHA and `boot_crc`. `test_stage_tv60.py` (this reader and S's recipe) and `test_stage_hook_putback.py` pass. Stage end above |
| 3. Sites | `sites.c` runs the stage's own discovery (driver, allocator, guarded exits) on each original and lists every window the reader patches and every word it records (21 sites). No edit overlaps one; the nearest is 2,456 bytes away (US, JP; PAL 2,878), the allocator's slot at `8C01D7FC` |
| 4. Base recipe | Without the switch, at `8e900dc4b1a8`'s label: S's delivered bytes (`72a4c7b6…`) |
| 5. Reader inputs | `fc964fe1`; `tests/test_stage_distribution.py` (7) passes |
| 6. K-UI | `check_gui_lines.py --installed-has 618a538c`: PASS (`945f4e0a836c`) |
| 7. Review | One, at medium effort, on the session's model: below |

### The review

No bugs found. It read the catalog against the spec, identification and
apply, the line buffer (36 characters at most; PAL shows
`MEMORY FIT: T17702D 50`), the switch at 0, and the order in the stage.
Its findings on the tests:
- **Fixed (`f705c2f4`):** my change to
  `test_stage_tv60.py` read from the TV profile's load to the end of the
  handoff, so the memory-fit block could meet the TV checks. It now stops
  at the TV apply's call and delay slot, as before 5b. Both readers pass.
- **Recorded, not fixed** (limits the TV test already had, outside this
  round): the linked tests do not check which register carries `boot_crc`
  or that the wrapper passes adler 0; the memory-fit linked test checks
  only that the stage main loads the table and the profile, not that the
  expected-halfword check gates the store. The host test covers that
  logic on the C source.

## Inputs

The originals were read in place; none is in the repository.

| Input | Bytes | SHA-256 | Used for |
|---|---|---|---|
| Speed Devils US `1ST_READ.BIN` (T-17702N) | 3,564,486 | `622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd` | Host test, sites |
| Speed Devils PAL (T-17702D-50) | 3,565,030 | `4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a` | The same |
| Speed Devils JP (T-17702M) | 3,564,678 | `ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7` | The same |
| Each one's `IP.BIN` | – | – | Host test identification |
| CD music reader `8e900dc4b1a8` (delivered) | 360,344 | `72a4c7b6c209af568fa168ccd65497f637bd485e493fe08f973e50719509938d` | CONTROL; rebuilt to the same bytes |

**Kinds of evidence:**
- **On the originals:** the host test's apply and refusals, and the sites.
- **Authored:** the host test's synthetic programs (the catalog's CRC
  stands in; without the owner's files only these run).
- **Linked admission:** the linked tests and VGA checks on the packaged
  module.
- **Console:** none yet.

## On the console (asked for in the README)

The spec's run sheet, US first: the Diagnostics first line; the stage
screen's `MEMORY FIT: T17702N`; the intro, the menus, then Nevada, Aspen
winter, Canada Autumn and Hollywood, each to its end, with the car, time
of day and direction; the attract demo; music and any stop for each part;
`KUI/SURVEY/STREAM.TXT`. PAL and JP only after the US result.

**Reading the result:** as the spec's table: every race with music, 5b
works for those races; a stop before any race, not expected (fix 5a); a
stop as a race loads or during one, CD music Off stays and the owner
chooses.

## Not measured

- **No console run.** Every margin is still the spec's reading, not a
  measurement (spec, "Not measured").
- **Other readers not rebuilt.** The spec's checks do not include them.
  Their sources gain only code under this switch, and the stage sources
  use no `__LINE__` or `__FILE__` [inference].
- **The line on screen:** whether `MEMORY FIT` is visible long enough to
  photograph is not known until the console run.

## Console result

8 December 2026, US [console]:
- races load and play;
- no music;
- the Select Car and Select Track pictures are garbled.

The diagnosis is in [cdda-speed-devils-5b-result.md](cdda-speed-devils-5b-result.md):
- **The music:** the reader's SCI route is lost at the game's second mode
  change. This was already so under S; it is not 5b.
- **The pictures:** the cause is not established.
- **Recommended:** shelve Speed Devils with CD music On.

## Next (not started; the owner decides)

Reading the console result: medium effort if as expected; a failed run's
diagnosis would merit the strongest model at max effort, with the owner's
go-ahead first. H1 waits, with the row removed in a commit of its own.
