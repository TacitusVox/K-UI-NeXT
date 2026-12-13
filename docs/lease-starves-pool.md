# When a reader's lease starves the game's pool

A standing note, 6 December 2026. The owner asked for it after the
pool-watch run on Sakatsuku 2: "let's keep a note that specifies this exact
circumstance, as I'm sure it will come up again".

## What happens

- **The lease.** Two readers keep code running beside the game: Background
  loading New (the combined module: virtual VMU and read-ahead) and the
  CD music reader.
  - At startup, their stage takes a lease for that code: one block at the
    bottom of the game's own SDK heap pool.
  - The pool's allocator is the Katana 32-byte tail allocator, family
    `TAIL32` or `DIRECT32`.
  - The CD music reader's lease is `0x47000` (284 KiB), plus 64 bytes of
    headers.
- **The game is not told.** Later it may ask its pool for memory that only
  the lease's bytes could have given. The allocator then returns 0.
- **A game that does not check for 0 then fails.** Sakatsuku's wrapper
  prints "can't malloc size:%ld" to a debug output that is switched off,
  and returns 0.

## What it looks like

- The install runs as usual (COLD 45 and on), and the game starts.
- Seconds or minutes later, once the game's demand crosses the line, the
  screen goes black, freezes or shows stripes. For B1 on Sakatsuku 2 it was
  black for 2.7 seconds, then a white striped screen.
- No reader page appears: the failure is inside the game.
  - *Corrected 13 December 2026:* a page can appear when the game's first
    use of the 0 that reaches the reader is a disc read. CART Flag to Flag
    built SOUND.BIN's buffer on the failed block's 0 and asked to read it
    into `00048B40`; the reader refused the read and showed its GD stop
    page (code 0x100) ([study](cdda-early-sdk-cart-sound-buffer-study.md)).
- The same game runs with a reader that takes no lease:
  - CD music Off, on Standard or New (X);
  - Background Off.

## Two ways a pool runs out

| | All at once | Gradually |
|---|---|---|
| Example | Tokyo Xtreme Racer: asks for 458,480 of its 458,752 bytes at startup | Sakatsuku 2: holds 1.15 MiB of 1.5 MiB, then asks for a 272 KiB table |
| When it fails | At once | When the game's demand peaks |
| K-UI's quarter rule | Refuses it: the pool is under four leases | Passes it: no rule sees this case |
| Can a smaller lease help? | No: 272 bytes are spare | Yes, if the lease fits under the game's peak |

*13 December 2026:* "No" holds for Tokyo Xtreme Racer's pool. A large
pool taken all at once can still leave room: CART Flag to Flag leaves
226,112 bytes, so a 0x37000 lease fits. The quarter rule passes such a
pool; only a read of the game's start-up requests finds the case.

The quarter rule is in `native_cache_pool_small`
(`src/apps/games_native_cache.inc`). It refuses a lease larger than a
quarter of the pool. Its comment says the pools seen were 4 MiB or more, or
512 KiB or less. Sakatsuku's 1.5 MiB pool is in the band between, which
that comment did not foresee.

## Confirm it before anything else

1. **Look up the pool.** The placement tool prints each program's pool
   begin and bytes (`docs/evidence/cdda-sakatsuku-diagnosis/`: `placement.c`
   and `sweep.c`). K-UI logs "SDK pool … cannot spare the … lease" only when
   the quarter rule refuses.
2. **Suspect it first when all of these hold:**
   - the hang comes only with a reader that takes a lease;
   - the game runs without one;
   - the pool is under 4 MiB, or the game takes most of a large pool at
     once. Speed Devils takes 98.4% of its 12.5 MiB pool at each race
     start ([result](cdda-d1-s-result.md)).

   Do this before any stage, cache or timer study.
3. **Prove it with the pool watch** (`TOY_POOL_WATCH`,
   [spec](cdda-sakatsuku-pool-watch.md),
   [delivery and result](cdda-sakatsuku-pool-watch-delivery.md)).
   - At the first failed allocation it stops on a code-50 page. The page
     shows:
     - the bytes asked;
     - the largest free block and the free total;
     - the free block right after the lease;
     - the caller.
   - **The lease caused it when:** bytes asked ≤ the block after the lease
     + the lease with its headers + 32.
   - It costs nothing until the failure.
   - Its hook covers `TAIL32` only. `DIRECT32`'s failure tail is not
     reviewed.
4. **Know where the calls come from.** The allocator can have more than
   one entry stub. Sakatsuku's has two, with 15 call sites between them.
   The pool-watch spec first listed only the four of one stub
   ([correction](cdda-small-lease.md#what-the-game-asks-for)). A hook in
   the allocate body sees all of them.

A stage that meets the pool is a different fault, with its own signs:

- K-UI refuses the disc before launch (A2's rule);
- or the stage's own placement check stops on a page
  ([diagnosis](cdda-sakatsuku-diagnosis.md)).

## Known cases

| Game | Pool | What is known |
|---|---|---|
| Tokyo Xtreme Racer, Shutokou Battle, Tokyo Highway Challenge | 448 KiB at `8CDB0000` | All at once. Refused by the quarter rule. K-UI's comment records that Tokyo Xtreme Racer stays black once a 284 KiB lease is gone |
| Sakatsuku 2 | 1.5 MiB at `8CE80000` | Gradual. Confirmed on 6 December 2026 by the pool watch: 278,560 bytes asked, with 100,288 free right after the lease. For that request the lease could be at most 112,608 bytes with its headers |
| B1's run on Sakatsuku 2, same day | Same | The same reader without the watch, which hung. Strongly supported as this case; not proved separately |
| Sakatsuku 1 | Same layout | Not run |
| Speed Devils E, J and U | 12.5 MiB at `8C3763E0` (US) | All at once, at each race start. Read in the program on 7 December 2026: three blocks take 98.4% of the pool, and the lease is 77,952 bytes too many (US). On the console, US and PAL stopped as a race began to load; with CD music Off the race loads. Not proved by a pool watch: the game's allocator is `DIRECT32` ([result](cdda-d1-s-result.md)). No RAM outside the pool; a RAM-map run is specified ([spec](cdda-speed-devils-ram-map.md)) and run once (8 December 2026): R = 31,776 bytes, two unwritten RAM pages; by the spec's table, neither option 3 nor option 2 ([delivery](cdda-speed-devils-ram-map-delivery.md#console-result)). A study the same day finds a fix in the game's own requests: channel 0 and channel 1 ask for 288 KiB less (fix 5b), and the lease stays as it is ([study](cdda-speed-devils-fix-study.md)). Its spec corrects the amounts to 258 KiB less, because the study's channel 0 cut would stop the game at boot. Not built ([spec](cdda-speed-devils-5b-spec.md)) |
| CART Flag to Flag (U), Super Speed Racing (J) | 12.6 MiB at `8C366420` (CART) | All at once, at start-up: a 0x8E0000 arena after a 0x382860 buffer. The 0x47000 lease is 64,736 bytes too many; the arena's request returns 0, and SOUND.BIN's read into `00048B40` stops on the reader's GD page (13 December 2026, [study](cdda-early-sdk-cart-sound-buffer-study.md)). **Fixed by a smaller lease** for these two programs only: their own reader with a 0x37000 lease and 34 read-ahead slots. Both played with music on 13 December 2026 ([result](cdda-early-sdk-cart-lease-delivery.md#console-result-13-december-2026)) |
| L.O.L. | 2.2 MiB | In the middle band. Refused today for another reason: K-UI cannot check its 5.5 MB program whole |
| Buzz 2000 (four programs), three Pro Yakyuu programs | About 200 KB; 512 KiB | Refused by the quarter rule. How they use their pools is not known |

[Pool bands of the 154 programs the CD music reader admits](evidence/cdda-small-lease/pool-bands.txt).

## What to do

- **Today:** CD music Off, or Background Off, for such a game. From a
  pool's size alone, K-UI cannot tell whether the game fills it gradually.
- **Do not grow a lease or put more into one** without checking every pool
  band in the sweep.
- **Changing a lease size or the pool rules:**
  - K-UI admits only reviewed lease sizes
    (`include/kui/native_dual_reader.h`).
  - A lease of about 100 KiB would pass the quarter rule for the 448 KiB
    pools that are taken all at once, so they need a rule of their own.
- **For Sakatsuku 1 and 2,** a reader of their own is designed, not built
  ([design](cdda-small-lease.md)).
  - K-UI would send only those two exact programs to it.
  - Its lease would go to RAM outside the pool that the game never writes,
    if a RAM map finds some. Otherwise it would be a small lease in the
    pool.
- **For another game,** take the same steps. The design's earlier version
  (commit `7509e451`) has a rule by pool size and a way to give memory back
  at the first failure. Neither is built.
