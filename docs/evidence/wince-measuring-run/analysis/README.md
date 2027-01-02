# Analysis of the measuring sessions of 29 December 2026

The scripts behind the [console results](../console-results.md) and those of the [faster check](../../wince-fast-check-run/README.md#console-results), and findings not written down there.

The owner's two recordings are not in this repository: they hold game memory. SHA-256 of the unpacked `WCEDATA.BIN`: `260ac007...` (before the faster check) and `7de1da44...` (with it). Put them in
`meas-in/` and `meas2/` below one directory, set `KUI_SESSIONS` to it, `KUI_REPO` to the checkout and `KUI_ANALYSIS` to this directory, make a `dumps` directory in each, then run one script at a time with `python3 -I`.

| Script | Shows |
|---|---|
| `cmp.py` | both runs' cost of a block, losses and shares |
| `tl.py`, `pace.py` | the same movie stretches in both runs |
| `hot.py` | what runs while a read is open, and between reads |
| `spin.py` | the most frequent addresses, and the rhythm of new pictures |
| `ram.py` | what a store of recently read data would have saved |

## Findings [console data, calculated here]

**A store of recently read data** (least recently used goes first), had it existed:

| Session | Read | Reads open | Saved with 1 MB | with 4 MB |
|---|---|---|---|---|
| Maximum Pool, 114 s | 21.9 MB | 20.6 s | 1.0 s | 3.0 s |
| Maximum Pool, 50 s | 25.1 | 27.6 | 1.1 | 1.1 |
| Sno-Cross, 124 s | 27.7 | 30.1 | 0.3 | 1.0 |
| Bust-A-Move 4, 127 s | 10.3 | 8.9 | 1.1 | 3.0 |
| Maximum Pool, 61 s | 30.5 | 31.4 | 0.9 | 0.9 |
| Sno-Cross, 89 s | 20.9 | 22.1 | 0.3 | 1.0 |
| Bust-A-Move 4, 175 s | 10.3 | 8.9 | 1.1 | 3.0 |

Only reads found whole in the store count as time saved.

**Sno-Cross's movie:** 5,320 sectors took 45.54 and 45.55 s, with 1,016 and 1,011 pictures. New pictures come after 1 to 5 screen refreshes, most after 2 or 3. The program's time is spread over many places, the same during reads and
between them: it does not wait in one loop.

**Maximum Pool's movies:** a new picture at nearly every refresh (1,453 of 1,465 gaps), whatever has been decoded. The four play one after another, and no read of one falls among the reads of another.

**Not settled:** whether an open read also slows the game's own memory accesses. A first fit hinted at it, but longer pictures hold more reading by themselves, so it proves nothing. It is not kept here.
