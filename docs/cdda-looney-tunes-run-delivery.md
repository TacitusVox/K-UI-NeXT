<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Looney Tunes Space Race (EU) on the reader with runs: delivery

Delivered 24 December 2026, 17:32 CST:
`KUI-CD-Music-Looney-Tunes-Runs-24DEC2026-1732-CST-5708ddc599b8.zip`
(458,552 bytes, SHA-256
`2cd674deb568933d6f025ba1fda0ddd44aa4647a8d92f93466ff2a2ff029bd5f`).
Evidence: [evidence/cdda-looney-tunes-run/](evidence/cdda-looney-tunes-run/)
(`package.py`, the README, inventory and sums). Host checks only; nothing in
it has run on a console.

The owner's go-ahead, 24 December: the button "Write six-game spec", on the
question "Should I write the spec for the six refused games and send the
Looney Tunes file with it?"

## What it is

| Path | Build | Bytes | Payload CRC | Status |
|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda-s.kui` | `5708ddc599b8` | 375,476 | `23B04C67` | added or replaced |
| `IF-NEEDED/KUI/apps/games/retail-native-cdda-s.kui` | `08d46058a9ed` | 380,164 | `8EA2F36E` | only if the first fails |

- **The new file** is reader S as [cdda-run-fix.md](cdda-run-fix.md) built it:
  the memory-fit row of [fix L1](cdda-looney-tunes-l1-delivery.md) with SCI3,
  runs and the runs' three fixes. That round left it out, because S had no
  console result.
- **Why this file first:** one launch then tests the reader that would stay.
  The file of 19 December is in `IF-NEEDED/` for one more launch, only to tell
  the card driver from the game's memory.
- **No K-UI.** The installed `9697e21d4a05` pins both files' build, size and
  CRC at this path; `check_gui_lines.py --installed-has d910a409` passes
  [host].
- **No control** [design]: only this game uses S.

## The run

One launch, Looney Tunes Space Race (EU, T15108D V1.001), `SPACERACE.BIN`
`BDDED551`. New (X), CD music On, RAM patches Off, Virtual VMU Off. Look for
`MEMORY FIT: T15108D`, a title with music, and one or two races. Bring back
`launch-timing.txt` first, then `STREAM.TXT` and a photo of page 2/2.

## Not established

- Anything on a console, for either file. The owner launched the 19 December
  file once (record 57); no result was recorded.
- The game's peak memory use in play with 2% less heap. If a race needs it,
  the game freezes with no page.
