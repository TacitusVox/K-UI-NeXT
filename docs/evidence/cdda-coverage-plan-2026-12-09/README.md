<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Coverage plan recount and the libraries of groups E and F (9 December 2026)

Steps 3 and 4 of the planning answer of 8 December, done on 9 December
with the owner's go-ahead ("Knock yourself out, chief"). Counts only: no
design conclusion is drawn here. Nothing was built or run on a console.

| File | What it is |
|---|---|
| `banners.py` | Reads each of the 426 startup programs (the boot file named in `cd-audio-corpus-2026-11-20/games.json`) and keeps the SDK and middleware version banners, `<name> Ver <version> Build:<date>`, as short strings |
| `banners.json` | Its output: banners per corpus id. No game bytes |
| `tally.py` | The group table, the driver table, why E and F fail, the library counts by group, versions of the key libraries, the programs with no Shinobi banner, every E and F program, cross-counts, and every A to D disc |
| `tally.txt` | Its output (SHA-256 `b92d7e2b0489b388d771397109ffb6e627072c4b2042c25c5bebb0ffc6e6f76f`) |

Inputs:
- the programs of the bundle uploaded again on 5 December
  (`cd-audio-corpus-2026-11-20/reupload-2026-12-05.txt`), in the scratchpad,
  not in the repository. All 426 match `program_sha256` of `games.json`;
- `cdda-d1-round/corpus-on.json`: the gates of K-UI `945f4e0a836c` (round
  D-1) for each program. Groups are sorted from it exactly as the stops
  study's `tally.py` does (`cdda-d1-stops-study-2026-12-07/`), and give its
  counts: A 114, B 25, C 45, D 32, E 147, F 63;
- `cd-audio-corpus-2026-11-20/games.json`: tracks and sound drivers.

Run:

    python3 -I banners.py ../cd-audio-corpus-2026-11-20/games.json <games dir> > banners.json
    python3 -I tally.py <repository> > tally.txt

Limits:
- A banner shows that a library is linked into the program, not that it
  runs. A program can carry two versions of one library (Shenmue's discs);
  each is counted.
- Banners are read from the boot file only. Discs of several programs load
  others that are not read here.
- The gate codes are K-UI's: heap 0 = no heap family found, -2 = more than
  one candidate (ambiguous); sci 0 = neither the card-interrupt vector
  family nor the early family found, -1 = a candidate found and refused by
  one of the checks (which check is not recorded)
  (`src/core/vmu_native_heap.h`, `src/core/native_sdk_sci_family.c`).
