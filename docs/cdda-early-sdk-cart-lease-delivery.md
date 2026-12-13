<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: a 0x37000 lease for CART and Super Speed Racing (delivery)

Built and packaged 13 December 2026 (CST; packaged 09:40 CST,
America/Chicago). **Run on the console 13 December: CART (U) and Super
Speed Racing (J) play with music** ([result](#console-result-13-december-2026)).
**Accepted 13 December** ([below](#accepted-13-december-2026)).

- Spec: [cdda-early-sdk-cart-sound-buffer-study.md](cdda-early-sdk-cart-sound-buffer-study.md),
  "Spec: a 0x37000 lease for CART and Super Speed Racing" (F1).
- Build checks: [evidence/cdda-early-sdk-cart-lease](evidence/cdda-early-sdk-cart-lease/README.md).
- The round it follows: [cdda-early-sdk-cart-stop-page-delivery.md](cdda-early-sdk-cart-stop-page-delivery.md).
- The owner's words: "Alright, build F1 then for CART and Super Speed
  Racing only." and "I don't like shrinking the read-ahead. It risks
  slower gameplay and lag in games we have perfected." So only these two
  programs take the new route; every other program keeps its reader and
  its full read-ahead.
- The stop page: the title file keeps `TOY_GD_STOP_PAGE=1`, as reader
  `990176ee5645` did, so a later refusal shows which request. This was
  chosen at the build's start and told to the owner, who answered
  "Keeping the stop page in is fine".
- Going back: this ZIP has no CONTROL folder. K-UI `daa1ec0316e1` with
  reader `2e92c839c1aa` is in the 12 December archive
  `KUI-CD-Music-Early-SDK-12DEC2026-1930-CST-daa1ec0316e1-2e92c839c1aa.zip`.

## What changed

One behaviour change, in two commits that act only together with the new
file installed.

- `be05b528` reader: the switch `TOY_CART_LEASE`, off by default. With
  it on, the lease is 0x37000 (data `0x1A000`–`0x37000`, 232 blocks),
  34 read-ahead slots with the request limit 32, the stream state at
  79,968, block buffers at 81,920, kept counters at 84,992 and the
  unchanged 32 KiB ring at 86,016 (all pinned by asserts). The
  descriptor's lease word is 0x37000 with a title flag; the stage
  refuses any program but CART Flag to Flag (U) and Super Speed Racing
  (size, then CRC-32), with a page saying why. With the switch off every
  recipe rebuilds byte-identical.
- `520be5bf` K-UI: the title route. CD music On, Background New (X),
  Virtual VMU Off: a program with one of the two sizes, then (read only
  then) its CRC-32, takes `KUI/apps/games/retail-native-cdda-cart.kui`.
  0x37000 is reviewed only for a flagged file on that route; other routes
  refuse a flagged file, and the title route refuses an unflagged one. A
  missing or refused title file refuses the launch naming that file;
  Virtual VMU On is refused as on the CD music route. The quarter rule,
  stage window and pool overlap apply with the title lease. A repeat
  record made on the title route has its own key text.
- `d72ce8cb` the reader-inputs record; `e894d1f4` the build evidence.

New files [count]:
- CART lease reader: build `be05b52800ec`, 367,660 bytes, SHA-256
  `7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5`,
  payload CRC32 `248E4A31`. The CART round's recipe with
  `TOY_GD_STOP_PAGE=1 TOY_CART_LEASE=1` (`build.sh lease`), in a clean
  worktree at `be05b528`.
- K-UI: build `d72ce8cbc8c1`, 3,877,004 bytes, SHA-256
  `689a70ba4765f2f11184ce17cf714b3b233ff249c1211ca80b980cd72d15a802`,
  payload CRC32 `82D75FCF`; docs/gui-lines.md's recipe in a clean
  worktree at `d72ce8cb`.

Room [count]: worker 53,472 bytes, unchanged, 2,980 bytes free to its
stack; stage +232 bytes, binary end `8CE57BEC`, live end `8CED5FE8`.
The data area is used to its last byte (the ring ends at the lease's
end).

## Checks

From the build record; outputs in its folder. Exactly the brief's list.

| # | Kind | Result |
|---|---|---|
| 1 | linked | Pass. Switch off: `990176ee5645`, `8f3c7caca525` and `87b0cf7e4123` rebuild their delivered bytes; the `2e92c839c1aa` recipe gives the same bytes with the commit as at its parent |
| 2 | linked | Pass. The layout asserts; `module_parts`, stage sections and room as above |
| 3 | host | Pass. The study's model with the module's own lease (0x37000): CART's 0x8E0000 allocation gets `8C39D780`, SOUND.BIN's buffer `8C3E62C0`; Super Speed Racing the same |
| 4 | host | Pass. `test-native-cart-lease`; the CD music route test with synthetic modules, 142 cases (the ten title cases on FAT32 and exFAT) |
| 5 | linked | Pass. `make test-game-vga`; VGA handoff and catalog in the title module |
| 6 | linked | Pass. `runtime_package verify` on both new files; `--verify-gui` of the K-UI |
| 7 | linked | Pass. K-UI's production admission of the packaged bytes: the title module on the title route, `2e92c839c1aa` on the CD music route (140 cases) |
| 8 | linked | Pass. `check_gui_lines.py` for `d72ce8cbc8c1` |

Where the spec was read (build record, "Where the spec was read"): the
resume staging's 36-sector bound in the title build; the low readers'
title layouts; `tools/toy_cdda_report.py` needing no change; size plus
CRC-32 at the stage; the mapping-hint path left unchanged.

## Delivered

- `KUI-CD-Music-CART-Lease-13DEC2026-0940-CST-d72ce8cbc8c1-be05b52800ec.zip`,
  6,155,206 bytes, SHA-256
  `99f7acad2904954775123bb33765c046c3aee2427408653387e1b06c54ae89dc`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/boot.kui` | changed | `d72ce8cbc8c1` | 3,877,004 | `689a70ba…2d15a802` | `82D75FCF` |
| `KUI/runtime.kui` | changed, identical | `d72ce8cbc8c1` | 3,877,004 | `689a70ba…2d15a802` | `82D75FCF` |
| `KUI/apps/games/retail-native-cdda-cart.kui` | new | `be05b52800ec` | 367,660 | `7806f089…90c397f5` | `248E4A31` |
| `KUI/apps/games/retail-native-cdda.kui` | re-supplied | `2e92c839c1aa` | 366,120 | `2fa4d805…9a702865` | `0AFE03D3` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `A7C8AAA746A948F3F32D33CC7D6D185F` | | 154,112 | `420f3d6f…a1a3633f` | |

- Retained, not in the archive: every other reader, adapter and helper
  under `KUI/apps`, the Windows CE and Smash Pack modules, banks and
  selection records, settings, virtual VMU cards, saves and games.
- No KUP, no updater catalog entry, no bank, no activation record, no
  user data.
- `gui-lines.json` `installed` is now `d72ce8cbc8c1`. The README's first
  step: confirm the Diagnostics page's first line names `d72ce8cbc8c1`.
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK; every file's size and SHA-256 equal to `INVENTORY.json`; no
  extra file; `boot.kui` = `runtime.kui`; `runtime_package verify` on
  the three modules (`package-verify.txt`).
- Packager: `evidence/cdda-early-sdk-cart-lease/package.py`; copies of
  README, INVENTORY and SHA256SUMS there as `package-*`.

## The run

The spec's run, the owner's choice to make it.
- K-UI `d72ce8cbc8c1` (the owner checks the Diagnostics first line as
  usual), cold CD boot each time.
- Background loading New, CD music On, Virtual VMU Off.
- CART Flag to Flag (U) first, then Super Speed Racing, one launch each.
  Bring back `KUI/SURVEY/STREAM.TXT`.
- Optional control: Wetrix+ (U) or POD SpeedZone (US), on `2e92c839c1aa`.

| Result | Reading |
| --- | --- |
| The game plays past its start; music plays | The cause is confirmed and the fix works. |
| The same page, destination `00048B40` | The lease is still too big. Check the file's lease word and the stage's calls. |
| A page for another request | The pool is no longer the cause. A new question; read the page. [inference] |
| A hang later, with no page | A pool use the scan missed, or the exit diagnosis's nesting-mode question. A new study. |
| It plays, but loads slowly | The smaller window. Measure only if the owner asks. |

## Not established

- Any console behaviour: whether either game plays past SOUND.BIN, and
  loading time with 34 slots.
- The model shows start-up only (to just after the SOUND.BIN call).
- The title reader's SH code was not executed; its layout was checked
  by asserts and its admission on the host.
- The stage-end tests and the route re-bind linked test at the new live
  end `8CED5FE8`: not run; the brief's checks do not name them.
- Everything under "Not measured" in the study stands.

## Console result, 13 December 2026

The owner's run, two slots in `KUI/SURVEY/STREAM.TXT`
([file and decode](evidence/cdda-early-sdk-cart-lease/console-2026-12-13/),
SHA-256 `179f6ef9…0469754`), both from reader `be05b52800ec`. Only
K-UI `d72ce8cbc8c1`'s title route picks that file, so the K-UI that ran
is `d72ce8cbc8c1` [console, code]. The owner: "Seems that it worked".

| Slot | Program | CRC-32 | Music | Rings run dry | Card blocks rebuilt | Read-ahead windows |
|---|---|---|---:|---:|---:|---:|
| 0 | CART Flag to Flag (U), MK-51007 | `FAB286DD` | 51.6 s | 0 | 7.5% | 6, none given up |
| 1 | Super Speed Racing (J), HDR-0013 | `0F4FD98F` | 55.6 s | 0 | 6.6% | 7, none given up |

- [console] Both games passed SOUND.BIN and played their CD music:
  MANATEE 1.01.3B on channels 61 and 62, the ring at `0x015000`, the
  game's PLAY twice and PAUSE once in each, no ring begun again.
- [console] The card: 223 and 106 lost-byte stream ends, 0 windows given
  up, 0 segments refused; the reader's timer took TMU1 in every stream.
- [inference] The cause in the study is confirmed: with a 0x37000 lease
  the game's arena request is met, where with 0x47000 it was not.
- Not established: loading time with 34 slots (not measured; the owner
  did not report it as slow); play beyond these sessions; saves; Virtual
  VMU On (refused on this route). No control game was run.

## Accepted, 13 December 2026

The owner: "Yes accept it, and build round 2 on Opus high with the
PenPen memory check first". K-UI `d72ce8cbc8c1` with the CART lease
reader `be05b52800ec` is accepted; the CD music reader for every other
game stays `2e92c839c1aa` ([accepted-progress.md](accepted-progress.md)).
Next: pd 1.07 round 2 ([spec](cdda-early-sdk-pd107-spec.md)), with a
start-up model run on the three PenPen TriIcelon programs before the
build.
