# Evidence: a smaller lease for the CD music reader

For [the design](../../cdda-small-lease.md), now a reader of their own for
Sakatsuku 1 and 2, and [the standing note](../../lease-starves-pool.md).
Documentation only: nothing here was built for this step.

| File | What it holds | How it was made |
|---|---|---|
| `lease_sizes.py`, `lease-sizes.txt` | The lease's worker and auxiliary, by part and by symbol, from the link maps | `python3 -I lease_sizes.py BUILD_DIR .deps/sh-elf/bin/sh-elf-nm`. BUILD_DIR is the CD music recipe's build of the pool-watch branch at `5b44639a2379`, with the recipe's defaults (watch off). The build directory itself is not kept |
| `pool_bands.py`, `pool-bands.txt` | Pool sizes and allocator families of the 154 programs the CD music reader admits. Background for the general version (commit `7509e451`) | `python3 -I pool_bands.py docs/evidence/cdda-sakatsuku-diagnosis/sweep.json` |
| `sakatsuku_programs.py`, `sakatsuku-programs.txt` | The two programs' sizes, CRC-32 and SHA-256; their three sound drivers; each disc's track table; how many of the corpus's boot programs share their size; MDK2's CRC-32 as the check that K-UI's CRC is the standard one | `python3 -I sakatsuku_programs.py GAMES_DIR`. GAMES_DIR is the private CD audio corpus, one folder per disc. It is not kept |

The lease's offsets come from `include/kui/native_readahead_layout.h` (the
`KUI_TOY_WIRE_STREAM` layout with `KUI_TOY_CDDA_ROOM` and
`KUI_TOY_CDDA_PAGE`). The arena's parts come from `src/loader/toy_wire_ahead.inc`
and the stream's structures in the auxiliary's debug information.

Kept out: the game-side reading was made in the two discs' executables:
- the failing call;
- the two entry stubs;
- the 15 call sites.

Only addresses and counts are kept, in the design. No game code is here.
`sakatsuku-programs.txt` holds digests, sizes and track tables only, not
the programs, drivers or disc data.
