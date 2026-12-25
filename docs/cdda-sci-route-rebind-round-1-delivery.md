<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the serial route re-bind, round 1 (delivery)

Built and packaged 11 December 2026 (CST). Run on the console the same day:
[Console result](#console-result-11-december-2026).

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

## Console result, 11 December 2026

Report file ID `6DF2D6E72119CA60BAE8E2C8A4DF2C2E`, 4 of 100 slots, every
slot build `e6a7c70c3103` ([evidence](evidence/cdda-sci-route-rebind-round-1/console-2026-12-11/):
`STREAM.TXT`, `survey-read.txt`, `report-decoded.txt`, `owner-notes.txt`).
K-UI: `70cec325e38a`, by the owner's usual check.

| Slot | Disc | Music | Rings dry | Streams not begun | Timer | The serial route |
|---|---|---|---|---|---|---|
| 000 | KOF Dream Match 1999 (US) | 85.7 s | 0 | 0 | 111 with TMU1 | No line (no re-bind) |
| 001 | Monaco Grand Prix (US, 17701N) | 93.6 s | 1 (0.64 a minute) | 0 | 161 without | **Bound again 3 times; no refusal** |
| 002 | Monaco GP RS2 On-line (PAL, T-45006D50) | 69.6 s | 8 (6.90 a minute) | 0 | 453 without | No line |
| 003 | Boku Doraemon | none (asks for no track) | | 0 | 183 with TMU1 | No line |

[count]

- **Monaco Grand Prix (US) plays music.** On 11 December with
  `2169b7ca8619` it had 2,337 streams not begun and 1 KiB of audio; now
  0 not begun, first error 0000, 32,113 card blocks handed on, 4
  key-ons, the output playing. The reader bound the route again 3 times
  and was never refused. [count] The owner: "In US Monaco, audio cut out
  once or twice"; the report has one ring run dry. [count, inference]
- **The mechanism is confirmed on the console**: the re-bind acted, and
  only in the game that sets up twice. [count, inference]
- **KOF is unchanged**: no re-bind line, 0 dry, timer TMU1 as before
  (11 December: 92.4 s, 0 dry). The owner: "unchanged in KOF (which was
  fine)". [count]
- **The PAL disc run was On-line, not 17701D.** On-line sets up once
  (the Monaco study), so no re-bind is expected and none came. Its rate,
  6.90 dry a minute, lies between its two 11 December runs (9.52 and
  4.64) [count]. The owner: dropouts "somewhat infrequent - usually when
  a lot of cars had bunched together on the track". 17701D's double
  set-up is still untried on the console.
- **"Gameplay was a lot better in the Monaco games."** Not explained by
  the reports: On-line's reader behaviour did not change (no re-bind).
  Not measured; no timing was asked for. [inference]
- **Boku Doraemon** saved its report with no page. No re-bind line, so
  the start again either did not refill the two entries or no stream
  start followed it; the report cannot say which. [count, inference]

What it decides (spec 7.4): Monaco plays music, so `e6a7c70c3103`
becomes the CD music reader ([accepted-progress](accepted-progress.md)).
Next in the owner's order: the study of streams without a timer, for
the skips. Not started.

### Follow-up the same day: Monaco GP RS2 (PAL, 17701D)

The same report file, slot 004 ([evidence](evidence/cdda-sci-route-rebind-round-1/console-2026-12-11-17701d/);
slots 000 to 003 are the reports above, unchanged). The disc is "Racing
Simulation - Monaco Grand Prix (Europe)" in the owner's library.

- **It plays music**: 71.4 s, 0 streams not begun, first error 0000, 6
  key-ons, 24,518 card blocks handed on; **the route bound again 2
  times, no refusal**. [count] So the second disc with the double
  set-up confirms the re-bind. [inference]
- Rings dry 4 (3.36 a minute); 110 streams, all without a timer; 85
  blocks read again. The owner: "Audio cut a couple times". [count] The
  skips are the no-timer case of
  [cdda-no-timer-stream-study.md](cdda-no-timer-stream-study.md).
- The owner: "screen was shifted down by a third, but otherwise it was
  alright". The TV 60 Hz catalog has no entry for 17701D (only On-line,
  [pal-60hz-tv-catalog.md](pal-60hz-tv-catalog.md), entry 2), so this is
  the PAL picture on the owner's 60 Hz set, as the README warned, not the
  reader. [record, inference]

## Not established

- Why play felt better in the Monaco games.
- Whether Doraemon's start again refilled the table.
- Everything in the spec's section 9 still holds, apart from the sizes,
  now measured above.
- The independent read's four host-test notes are not closed.
