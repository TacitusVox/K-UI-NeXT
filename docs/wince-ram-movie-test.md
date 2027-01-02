# RAM movie test: Maximum Pool's opening without our reader

29 December 2026. The owner: "we have alllll that extra ram. Can't we use it?", then "Build RAM movie test". **Status: dropped, 29 December.** On the console the game crashed at the SegaNet screen, before the first movie. The cause is
not known and was not studied. The owner: "This idea seems to be poorly conceived and would not apply across the entire library of WinCE games. I do not want a per-game fix". The code is out of the source again; it is in history at `25716576308a`.
**Whether our reading spoils these movies stays open. New Windows CE work must serve the whole library, with no table of titles.**

## The question

Does Maximum Pool's opening clip and stutter because of our card reading, or because the game's own movie player cannot do better? The owner has no original disc, so the test takes the reading away instead: each movie is
read into RAM before it plays. Nothing else of ours runs during it but a copy.

- **Smooth, clean sound:** our reading is the cause. RAM is the way for movies; a general design follows.
- **As before:** the movie player is the limit. No more work goes into these movies.

The faster block check freed about 3% of the processor and nothing was seen ([results](evidence/wince-fast-check-run/README.md#console-results)). This frees about four times that [estimate]. Sno-Cross is left out: without our reader
at all its movie would gain at most one picture a second.

## What it does

`KUI_CE_FILM=1`, a mode of the measuring reader (`KUI_WCE_PROBE=3`) and off by default. A test for one disc, not a feature: the table of movies is Maximum Pool's (US, T11010N V1.004).

| Movie | Sectors | Size | Load, at the measured 52.7 ms per 32 sectors |
|---|---|---|---|
| 533848 | 2,189 | 4.28 MiB | 3.6 s |
| 536037 | 2,127 | 4.15 | 3.5 |
| 538164 | 1,435 | 2.80 | 2.4 |
| 539599 | 1,435 | 2.80 | 2.4 |

The ends are exact: each movie's last read on the console stops there.

1. **RAM.** The stage lowers Windows CE's RAM end by 4,416 KiB more than the measuring record's 256 KiB, for this disc only. The game had 12,216 KiB free ([record](wince-data-session-1.md)). If CE would keep less than 4 MiB, the
   movies' part is not taken and the session measures as before. The stage writes nothing there, since it may lie over the stage itself.
2. **Loading.** The game's first read of a movie waits. The reader reads the whole movie as a request of its own: the same blocks, checks, retries and interrupts. The driver gives a request 15 seconds; the longest load takes 3.6.
3. **Playing.** Every read inside that movie is copied from RAM in the game's own calls, at most 16 KiB with interrupts masked, and the driver is woken for the next part, as for a reader without an interrupt. The card rests.
4. **Everything else** (other files, reads across a movie's end, raw sectors, other discs) goes the normal way.
5. The next movie takes the place of the last. A read error on the card that no retry cures ends the launch as it does today, with the reader's stop page.

It is not November's read-ahead: nothing is read that the game has not asked a part of, and nothing is read while the game plays.

The list of single lost bytes is left out of this build's record, for room; each read still counts its own.

## Checks

| Check | Result |
|---|---|
| The reader's whole suite with the switch on, movies off | passes, as without it |
| Movies: first read, every read size, streams of any pieces, virtual destinations, aborts, card errors, no interrupt, scattered image files, 2,048-byte images; every byte compared | pass |
| A driver that calls only when woken never waits for nothing | passes |
| Reservation: this kernel's shape, too little RAM, another disc; the movies' RAM is never touched by the stage | pass (5 cases) |
| Measuring session end to end, with the record decoded | passes |
