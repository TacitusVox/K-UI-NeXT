<!-- SPDX-License-Identifier: GPL-3.0-only -->
# South Park Rally (US): the controller library's lock

27 December 2026. **The cause is found on the page and in the program. The fix is built and checked on a PC, not run on a console.**
It is in the same new reader file as [Mortal Kombat Gold](cdda-mk-gold-study.md), `retail-native-cdda-mk.kui`, build `8ad13adec18f`.

## In short

- **What the owner saw:** K-UI `34d0631a92ed` started the disc with reader `ff76b427d4c2`, and a page came up right away.
- **Why:** the controller library keeps a small lock, and a pointer to it. The game's own start-up changes that pointer from
  `8C012128` to `AC012128`: the same memory, but past the processor's cache. The reader expected the first form, saw the second,
  and stopped. Stopping was right; the expectation was wrong.
- **The fix:** the reader already plays Centipede and two Magical Racing Tour versions, which do the same thing. South Park Rally now
  counts as one of that kind.
- No other game is touched.

## The page and the program

| Page | Meaning |
|---|---|
| Code 5, at the first controller transfer | the check of the library's state (`src/core/vmu_native_runtime.c`) |
| Address `8C012124` | where the library keeps the lock's address |
| Value `AC012128` | what stood there |
| Result `FFFFFFFD` | -3: a pointer is not the expected one |

The routine at `8C0B5280` reads that word, sets the top bits (`A0000000`) and writes it back at `8C0B528C`. Its next call, at
`8C0B5298`, is the one the reader borrows to start. Mortal Kombat Gold has the same library and no such code, in either version.

## What changed

One row, pinned by size and SHA-256, names the program's library kind (`EARLY_P2_V1`) and the places it rests on: the pointer, the
write, the two constants, the borrowed call, and the controller start-up's call at `8C0ABC96`.

- **Reader:** `TOY_RALLY_LOCK=1`, off by default, in the start-up part only. For this kind the reader also puts its cache gate in
  front of the library's own start (literal `8C01C420`), as it does for the accepted games of the kind.
- **K-UI:** `GUI_RALLY_LOCK`, default as `GUI_B2_ARENA`. 0 refuses the disc, as before round B2.
- **The disc goes to the new file only.** `ff76b427d4c2` stays as it is for Reel Fishing Wild and Virtual-On.

## Checks (PC)

`tests/test_native_rally_lock.py --program 1ST_READ.BIN --build DIR`: K-UI makes the game's record and the reader's own code takes it.
After the start-up's change the pointer is the one the reader now asks for. The gate goes into the real program, and 425 changed
bits, each alone, are refused. The numbers are in [the build's record](evidence/cdda-mk-gold-build/README.md).

## Console, 27 December 2026: accepted

The owner: "South Park worked fine", on K-UI `bb1e4616e537` and reader `8ad13adec18f`. The [report](evidence/cdda-mk-gold-build/console-2026-12-27/STREAM-slot-071-south-park.txt)
has about 321 seconds of music and no dry buffer. The game took the music's channels 12 times and gave them back, about 0.7 s each; the owner heard nothing wrong.

## Not established

(As written before that run.)


- Quitting from the game's own menu: the game switches its controllers off there, and a request after that would show a page with code 46 or 47.
- Anything on a console. This stop came before the first controller transfer, so **nothing after it has ever run** in this game with the
  reader. A second, different stop is possible.
- **The kind and a fixed place together are new.** The accepted games of the kind lend the reader memory from their own manager.
- The European version: [built since](evidence/cdda-south-park-europe-build/README.md) on 27 December, in a reader file of its own. On the owner's US console it showed the game's own "cannot play" page; [the fix](evidence/cdda-deep-fighter-build/README.md#south-park-rally-europe) works on the console, 27 December.
