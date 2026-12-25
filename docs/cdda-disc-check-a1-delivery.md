<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: fix A1, the disc check left to the reader's resident (delivery)

Built and packaged 14 December 2026 (CST; packaged 18:11 CST,
America/Chicago); records finished 15 December. **Not yet run on the
console.** The independent read of the source commit was not run here
(the coordinator arranges it).

- Spec: [cdda-disc-check-a1-spec.md](cdda-disc-check-a1-spec.md),
  approved by the owner: "Accept and build A1".
- The diagnosis it follows:
  [evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md).
- Step 0 and the build checks:
  [evidence/cdda-disc-check-a1](evidence/cdda-disc-check-a1/README.md).
- The round it follows: [cdda-f1-later-round-3-delivery.md](cdda-f1-later-round-3-delivery.md)
  (K-UI `24e67e824a4c`, reader `40a75f064390`).

## What changed

One behaviour change, in one source commit, the reader only.

- `75805fbd` under `KUI_NATIVE_DISC_CHECK_PASS` (recipe flag
  `TOY_DISC_CHECK_PASS`, the CD music reader only; an error on any other
  stage): `kui_vmu_native_exit_hooked()` in `vmu_native_exit.h`. The
  stage still compares every exit window (9/7) but patches no
  `entries[1]` (the BIOS disc check, which the low resident answers
  "unchanged") and no early pair's eight-byte head (families 7, 8, 10,
  11, 14). The worker witnesses no word of those windows. With host
  tests. With the switch off the reader rebuilds `40a75f064390`'s bytes.
- `e2779aa4` the reader-inputs record. No source change.

No report row, no screen line, no capability bit: the word stays
`0xFF8003FF`, so K-UI `24e67e824a4c` gives every one of the 426 programs
the same answer (READY 195). K-UI is not rebuilt or delivered.
`gui-lines.json` does not change.

New file [count]:
- CD music reader: build `75805fbde542`, 376,232 bytes, SHA-256
  `b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd`,
  payload 376,168 bytes, CRC32 `F3DC12C1`; word `0xFF8003FF`, lease
  0x47000; stage end `8CED8188`. Round 3's recipe with
  `TOY_DISC_CHECK_PASS=1` (`build.sh new`), at commit 1 and again at
  commit 2 to the same bytes.

Room [count], within the stop rule: stage +64 bytes (stop 128), end
`8CED8148` → `8CED8188` (163,448 bytes below `8CF00000`); worker +32
(stop 64); auxiliary, front page (2,236 of 4,096), low reader (label
replaced) and low hook unchanged.

## Checks

Step 0 and the spec's checks 1 to 8; details and outputs in the build
record. In short:
- Step 0: no merge needed; `--installed-has 40a75f06` passes; round 3's
  reader rebuilt to `9d66064f…316a`; the reach count equals the spec's
  (195 READY, hooked entries 478 → 232, 144 + 51, 12 named).
- 1: switch off, `9d66064f…316a` at commits 1 and 2.
- 2: 807 units of the installed recipes and K-UI preprocess equal to the
  base's without the switch; 74 open a changed file.
- 3: the exit rules in all 13 states with the originals (the new
  `disccheck` state included); the stage loop and the worker's witness
  table and free check on and off; `test-shared-game-launch` fails only
  at the witness test's known statement.
- 4: K-UI `24e67e824a4c` with the actual new file: 426 rows, none differ
  from round 3's; READY 195. Production admission on the CD music route
  (and the CART route on `be05b52800ec`): PASS.
- 5: every other module keeps its bytes (the installed CD music reader,
  the installed and Test 84 duals, the physical root, 24 Windows CE
  recipes); the CART lease reader rebuilt equals its packaged bytes.
- 6: VGA: handoff, catalog and packaged boot stage; `make test-game-vga`.
- 7: room, above; the stage end moved, so the stage check ran at both
  ends: 195 records, the same answers.
- 8: the worker's linked exit loop ran on `sh4_mini` for families 7 and
  4 at both alignments: family 7 witnesses nothing, family 4 only its
  `entries[0]` words, equal to round 3's; no word in a dropped window.
  The whole arm function was not run (it needs a game's memory); the
  stage's linked loop was read.

## Delivered

- `KUI-CD-Music-a1disc-14DEC2026-1811-CST-24e67e824a4c-75805fbde542.zip`,
  456,092 bytes, SHA-256
  `35288af7118942cb64dc65832c08ead403c18a68fd49cea10b72b05563d86278`.

| Path | Status | Build | Bytes | SHA-256 | CRC32 |
|---|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | changed | `75805fbde542` | 376,232 | `b284a4a3…361443dd` | `F3DC12C1` |
| `KUI/SURVEY/STREAM.TXT` | changed, blank, 100 slots, ID `4606CFD5F90053B2A8DFAC650C352A6D` | | 154,112 | `bd3bfe83…310c0c14` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | control, round 3's reader | `40a75f064390` | 376,168 | `9d66064f…5ea0316a` | `DEB0FCA8` |

- Retained, not in the archive: K-UI `24e67e824a4c` (`KUI/boot.kui`,
  `KUI/runtime.kui`), the CART lease reader `be05b52800ec`, every other
  reader, adapter and helper under `KUI/apps`, the Windows CE and Smash
  Pack modules, banks and selection records, settings, virtual VMU
  cards, saves and games.
- No K-UI, no KUP, no updater catalog entry, no bank, no activation
  record, no user data.
- The README's first step: confirm the Diagnostics page's first line
  names `24e67e824a4c` (no photo).
- Verified: extracted to a fresh folder, `sha256sum -c SHA256SUMS.txt`
  all OK, no extra file; `runtime_package verify` on both modules; no
  model names in the text files
  (`evidence/cdda-disc-check-a1/outputs/package-verify.txt`).
- Packager: `evidence/cdda-disc-check-a1/package.py`; copies of README,
  INVENTORY and SHA256SUMS there as `package-*`.

## The run

Background loading New (X), CD music On, Virtual VMU Off; a cold CD boot
from the copied root before each disc (not Restart K-UI). Bring back
`KUI/SURVEY/STREAM.TXT` and one line per run.

| Run | Disc | `1ST_READ.BIN` CRC-32 | Round 3 | Look for |
|---|---|---|---|---|
| 1 | Dave Mirra Freestyle BMX (PAL, T8120D-50) | `94735121` | 0x100 page, GAME PR `8C087DDA` | "VERIFIED ZERO TAIL", "SDK SCI ROUTE WAITS", then no page: title, menus, a session; music |
| 2 | Dave Mirra Freestyle BMX (US, T-8120N) | `77D187B2` | 0x100 page, GAME PR `8C08BBDA` | The same |
| C1 | Suzuki Alstare Extreme Racing (PAL, T17703D-50) | `5EF8662C` | Played with music | As before |
| C2 | F1 Racing Championship (PAL, 17706D-50) | `69A8D955` | Played with music | As before |

- **Why C1:** family 7: neither exit is patched and the worker witnesses
  no exit window; it frees often from the start, and every free runs the
  changed witness table.
- **Why C2:** family 4, the ordinary pair and the largest family on the
  route: `entries[1]` dropped, `entries[0]` kept.
- Not run: every other CD music game. Check 4 shows K-UI's answers
  unchanged; check 5 the other modules' bytes.
- Dave Mirra's zero-tail start is still slow (its record is not stored).
- The reading table is the spec's section 8 and the archive's README.

## Not established

- Any console behaviour. Whether Dave Mirra plays past its start is not
  known: the model stops before that point (spec section 11).
- The linked stage loop was read, not run.
- Check 8 ran the worker's linked exit loop, not the whole arm function
  (it needs the heap lease, SDK image and card), and compared with round
  3's linked loop rather than the host build's table.
- The base's other known failures were not rerun, as in round 3.

## Deviations from the spec

- The archive name follows the brief, `KUI-CD-Music-a1disc-…`, not the
  spec's `discA1` form.
- Check 8: as above.
- The worker host test's A1 case covers families 1 to 20 except family 5
  (correction from the independent read: `tests/test_vmu_native_persistent.c`
  :935/:963 skip family 5 too). No PD107 build of the worker host test
  links. Families 5 and 21 are covered by the predicate test and the
  stage loop test only.
- Under the switch, the worker host test's existing exit-witness cases
  are replaced by the A1 cases (they assert witnesses that A1 removes);
  without the switch every existing case runs as today.
- Added `tests/run_disc_check_pass.sh` and
  `tests/test_disc_check_pass_stage.{py,c}` to run the stage and worker
  cases, beside the existing tests.

## Independent read (15 December 2026)

One read-only read of `75805fbd` against the spec. Verdict: no high or
medium defects. The stage and the worker skip the same entries through
the same rule over the same record, and alignment plays no part. Only the
intended checks still read the skipped windows, so no hook is left
without its witness and the 0x30/0x45 checks cannot trip on a dropped
window. Nothing leaks outside the switch. Three low notes:

1. The worker host test's A1 case skips family 5 (6 READY programs) as
   well as family 21 (10). Both go through the shared loop and rule.
   `disc_check_record()` would give family 21 the wrong shape if a PD107
   build of that test ever linked. Not fixed this round.
2. The deviation note above said families 1 to 20; corrected above.
3. Reading the console result: a function 1 exit from a family 7, 8, 10,
   11 or 14 game now takes the resident's RET page (about 15 s, then a
   restart), not the worker's terminal. CD music is not explicitly
   stopped first, so sound may carry on over that page (inference, by
   code). That is the spec's accepted path (section 2), not a new fault.
   *Corrected 25 December 2026:* this does not hold on the CD music reader.
   There a game that quits by itself restarts at once, with no page
   ([study](cdda-sound-memory-games-study.md)).

## Console result and acceptance (15 December 2026)

Dave Mirra PAL and US went past their start with music (92.1 s and 115.4 s,
0 dry); both controls played as in round 3. [Evidence](evidence/cdda-disc-check-a1/console-2026-12-15/README.md).
The owner: "Accept Dave Mirra". **Accepted 15 December for Dave Mirra ×2.**
