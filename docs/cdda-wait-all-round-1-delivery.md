<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the fixed wait for every audio stream, round 1 (delivery)

Built and packaged 11 December 2026 (CST). Not yet run on a console.

- Study: [cdda-no-timer-stream-study.md](cdda-no-timer-stream-study.md),
  option A.
- Build checks: [evidence/cdda-wait-all-round-1](evidence/cdda-wait-all-round-1/).
- The owner's words: "yes, build the fixed wait on Opus high and package
  it".

## What changed

One file: the CD music reader. K-UI stays `70cec325e38a`; every other
reader keeps its bytes.

- Commits: `f44a296b` (switch `TOY_CDDA_WAIT_ALL`: every audio stream's
  take-over sets Test 101's fixed wait, 2.62 ms, with a spare timer or
  without; without one it is ended by TMU0 at a later visit; the movie
  window keeps its rule; host tests) and `9033488e` (the reader-inputs
  record).
- The new reader [count]: build `f44a296bc308`, 363,500 bytes, SHA-256
  `dc73195526d9288cf8ab27ca2866236447670cfeff89371db1632572466d60db`,
  payload CRC32 `224AC624`. Kept as
  `evidence/cdda-wait-all-round-1/retail-native-cdda-f44a296bc308.kui`.
- Recipe: `e6a7c70c3103`'s plus `TOY_CDDA_WAIT_ALL=1`.
- The auxiliary shrank 30,688 to 30,656 bytes (only the `w->mode` test
  went); the stage ends at 8CED4FA8 again (was 8CED4FC8). [count]

## Checks

From the build record [program, count]:
- Passed: host tests (under the switch the burst scenario's no-timer
  stream has its block rebuilt, waits at least 2,048 ticks, and no timer
  is armed or written; with it off the scenarios are unchanged); switch
  off gives `e6a7c70c3103`'s bytes before and after the change;
  `readers.sh` (four readers, 24 Windows CE builds identical);
  `parts_in_module.py` (label and the worker record's hash words only);
  VGA and `make test-game-vga`; K-UI `70cec325e38a`'s production admission
  and `runtime_package.py verify`; placement of the 426 programs the same
  at both stage ends; the decoder on the 17701D report unchanged.
- Known failures with the same text: `test_toy_wire_report.c:423`, the
  report tool's slot rows, `toy-wire-linked-check` at
  `test_toy_cdda_page_relocate.c:135` (remaining steps pass by hand).
- Changed by the stage moving back to 8CED4FA8 [inference]:
  `tests/test_stage_low_keep.py` passes again; `tests/test_stage_tv60.py`
  shows round 3's recorded false failure ("stage main does not read
  PDTRA"), as on `2169b7ca8619`; `test_toy_route_rebind_linked.py` fails
  with its built-in sizes (30,688, 8CED4FC8) and passes given the new
  ones (30,656, 2,688, 8CED4FA8). No test file was changed.
- Not run: mutation tests (the owner's word of 8 December); F-1's
  `admits` rows.

### The independent read

One read of `f44a296b` against the study's section 6, at high effort. No
defect found. Its notes:
- The take-over sets the fixed wait for every audio stream with the
  switch on; the old line stays with it off; the movie window is
  untouched.
- A no-timer wait arms no timer and writes no timer register. A TMU0 wrap
  counts right; a stopped TMU0 ends the wait at the next visit; a short
  reload can end it early (no hang: the audio stops when the clock
  leaves its profile); with no later visit the stream waits as today's
  ladder does, and a data request halts it.
- **Risk, as the study's section 4 names it:** a cut after a run of 128
  bytes or more used to resume in the same interrupt; it now waits for
  the next visit after 2.62 ms, often the next heartbeat (about 16.7 ms).
  POD SpeedZone is the case that could get worse; it is in the round.
- The host tests do exercise the wait; the run before the cut is about
  100 bytes, so the long-run case, a TMU0 stop and a wrap are not tested.
- The study's 6.2 asked for a mutation case under the switch; it was not
  added, by the owner's word against mutation testing.

## Delivered

`KUI-CD-Music-Fixed-Wait-Round-1-11DEC2026-1605-CST-f44a296bc308.zip`:
437,690 bytes, SHA-256
`44d2444f50d8193af7ca215c6bcbd225868fbeb8a035c02584c957cb8652532f`.
Kept outside Git at `build/cdda-wait-all-round-1/delivery/out/`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `f44a296bc308` | 363,500 | `dc731955…466d60db` | `224AC624` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `092910828673E588B42606B4BA3BD5B5`) | | 154,112 | `a072f8e9…6bc0a8d` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `e6a7c70c3103` | 363,532 | `3fc2e406…a6e844` | `37D7A327` |

- README, inventory and sums: `package-README.txt`,
  `package-INVENTORY.json`, `package-SHA256SUMS.txt` in the evidence
  folder; the script is `package.py`. The ZIP was unpacked and every sum
  holds.
- The README asks the owner to confirm the Diagnostics first line,
  `Running K-UI 3.0 RC1 SD runtime build 70cec325e38a`, as always, and
  asks for no photo.
- **Not in it:** K-UI, other readers, KUPs, banks, selection records,
  settings, saves, games. `docs/gui-lines.json` is unchanged.

## The round asked for

Background loading New, CD music On, Virtual VMU Off: KOF Dream Match
1999 (control with a timer), POD SpeedZone (control without one), Monaco
GP RS2 On-line (PAL) in a busy race, Monaco Grand Prix (US), and
optionally Racing Simulation - Monaco Grand Prix (PAL, 17701D). Compare
rings dry and blocks read again with the 11 December reports
([re-bind delivery](cdda-sci-route-rebind-round-1-delivery.md)).

## Not established

- Nothing has run on a console. `e6a7c70c3103` stays the accepted CD
  music reader until it does.
- Whether Monaco's busy spells are shorter than the wait.
- Whether POD SpeedZone gets worse (the long-run case).
