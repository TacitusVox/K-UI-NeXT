<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the serial route re-bind, round 1 (delivery)

Built and packaged 11 December 2026 (CST). Not yet run on a console.

- Spec: [cdda-sci-route-rebind-spec.md](cdda-sci-route-rebind-spec.md).
- Build checks: [evidence/cdda-sci-route-rebind-round-1](evidence/cdda-sci-route-rebind-round-1/).
- The owner's words: "Yes, build it on Opus high and package the ZIP";
  then, on the low-area keep test (below), "Yes, accept it, run the read
  and package the ZIP".

## What changed

One file: the CD music reader. K-UI stays `70cec325e38a`; every other
reader keeps its bytes.

- Commits:
  - `0e7f5554`: Main `2a1679b4` merged first;
  - `e6a7c70c`: the re-bind (switch `TOY_ROUTE_REBIND`, the routine in the
    auxiliary's front page, the two take-over call sites, the report bits,
    the decoder line, host tests, the linked check);
  - `d9fe5b06`: the reader-inputs record.
- The new reader [count]: build `e6a7c70c3103`, 363,532 bytes, SHA-256
  `3fc2e406729e292e3d7377002904cef95cba37b79441ea6ea218b4f9a02e6844`,
  payload CRC32 `37D7A327`. Kept as
  `evidence/cdda-sci-route-rebind-round-1/retail-native-cdda-e6a7c70c3103.kui`.
- Recipe: round 3's (`evidence/cdda-bd-round/build.sh`) plus
  `TOY_ROUTE_REBIND=1`, `BUILD_ID=e6a7c70c3103`.
- Room [count]: the front page uses 0x77C of 0x1000 bytes; the image
  grew to 30,688 bytes, past the 27-byte limit the spec named, and the
  record to 2,688 bytes. The stage now ends at 8CED4FC8, not 8CED4FA8.
  The spec's fallback ran: round 3's placement of the 426 programs is
  the same at both ends.

## Checks

From the build record [program, count]:
- Passed:
  - the routine's and the reader's host scenarios;
  - the decoder gives the 11 December report byte for byte;
  - the switch-off build gives `2169b7ca8619`'s delivered bytes, before
    and after the change;
  - `readers.sh`: the installed dual, Test 84's dual, the physical root
    and the 24 Windows CE builds are the same bytes;
  - `parts_in_module.py`: low readers differ in the label only, the
    worker's record in its hash words only;
  - VGA and `make test-game-vga`;
  - K-UI `70cec325e38a`'s production admission of this file and
    `runtime_package.py verify`;
  - F-1's `admits` rows as before;
  - the hook put-back, TV 60 Hz, memory-fit and distribution tests, and
    the stack depth.
- Known failures, unchanged by this round [record]: two host test runs
  stop at their known places (`test_toy_wire_report.c:423`, the report
  tool's slot rows); `toy-wire-linked-check` stops on the worker at
  `test_toy_cdda_page_relocate.c:135`, as it does at `0e7f5554` with the
  switch off. Its remaining steps were run by hand and pass, the new
  check included.
- **Accepted as a fault in the test:** `tests/test_stage_low_keep.py`
  fails on the new build. The stage moved 0x20 higher, and the literal
  word 0x8CE3D670 now decodes as a load aimed at 8CE05DF4; the test's
  filter then drops the real TV profile load at 8CE05DF6 and reports the
  start-up steps out of order. The stage's code is the same; the test
  passes on the control. It is the same kind of fault as the TV 60 Hz
  test's earlier false failure, which now passes. The test was not
  changed. The owner accepted this on 11 December.

### The independent read

One read of `e6a7c70c` against the spec's section 2, by a fresh agent at
high effort, of the source and the linked routine (8C4205EC). It found
no defect in the code: the rows' order, the descriptor's bounds, the two
writes with their write-backs and uncached read-back, the VERIFY and FULL
stops, what is never written, the two call sites, the report bits, the
decoder and the switch all match the spec. Its notes, all on the host
tests, not fixed here:
1. The "one entry does not read back" scenario returns the stuck value
   for both reads, so the case where ERI reads back and RXI does not is
   not run on the host (`tests/test_toy_wire_stream.c:1681`). The linked
   code compares both.
2. After a stop, the tests check that nothing is written, not that
   nothing is read.
3. The descriptor's upper bound is tested at limit − 16 and limit − 24,
   not at limit − 20.
4. When ERI does not read back, RXI is not read. The result is the same.

## Delivered

`KUI-CD-Music-Route-Rebind-Round-1-11DEC2026-1420-CST-e6a7c70c3103.zip`:
437,391 bytes, SHA-256
`0c4c8887fdf5f5b2a6ca702d212eb2df3dbba147c40d222d4fd8b73d5b2e3089`.
Kept outside Git at `build/cdda-sci-route-rebind-round-1/delivery/out/`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `e6a7c70c3103` | 363,532 | `3fc2e406…a6e844` | `37D7A327` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `6DF2D6E72119CA60BAE8E2C8A4DF2C2E`) | | 154,112 | `d9e8eb5c…a608ce2` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `2169b7ca8619` | 363,500 | `a53928f7…8b35b8da` | `A1C08D08` |

- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt` in the evidence
  folder; the script is `package.py`.
- The ZIP was unpacked and every sum holds.
- The README asks the owner to confirm the Diagnostics first line,
  `Running K-UI 3.0 RC1 SD runtime build 70cec325e38a`, as always, and
  asks for no photo. (The spec's section 6 gave that line's wording
  wrongly; the README uses the line the K-UI file holds.)
- **Not in it:** K-UI, other readers, KUPs, banks, selection records,
  settings, saves, games. `docs/gui-lines.json` is unchanged.
- The CD music reader stays manual-copy only, with no updater catalog
  entry.

## The round asked for

Background loading New, CD music On, Virtual VMU Off:
1. KOF Dream Match 1999 (US): the control.
2. Monaco Grand Prix (US): intro to the menu, a race, back to the menu.
3. Monaco Grand Prix Racing Simulation 2 (PAL, 17701D), if the owner has
   it: the same.
4. Optional: Boku Doraemon, a start again from a stage.

Skips in Monaco's music are expected (no spare timer). Reading a result:
the spec's section 7.3.

## Not established

- Nothing has run on a console. Until it does, `2169b7ca8619` stays the
  accepted CD music reader.
- Everything in the spec's section 9 still holds, apart from the sizes,
  now measured above.
- The independent read's four host-test notes are not closed.
