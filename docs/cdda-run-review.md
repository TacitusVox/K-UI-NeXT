# The run code, read by others

24 December 2026. The owner, on taking the CD music line to Main: "Yeah let's push it to main. Great work!", and on
the review offered first: "definitely do Opus 5.6 MAX for this review". Readers who had not written the code read
[toy_cdda_run.inc](../src/loader/toy_cdda_run.inc) and everything else the merge brings, at `02321f27` against Main
`d4db8232`.

| Read | Subject | Verdict |
|---|---|---|
| 1 | the run code, first pass | found faults 1 to 3 below |
| 2 | what the game receives | fault 1 should be fixed before Main |
| 3 | the DMA and a run's life ([report](evidence/cdda-run-review/review-dma.txt)) | nothing stops the merge; faults 2 and 3 |
| 4 | everything else in the merge ([report](evidence/cdda-run-review/review-merge.txt)) | nothing for users stops it; two old host tests to repair |

Reports 1 and 2 were given in the work's own conversation; their findings are below. No reader had a console or game
files.

## The faults in the run code

1. **Wrong data for a moment** [host]. When the window gives a large read back part way (`toy_ahead_restart`), the read
   begins again from its first sector while the game has been told how far the window came. A run armed there stored raw
   card blocks over sectors the game already had. A game that uses a read before it ends could see them; every finished
   read was exact. It needs a sequential read of more than 60 sectors (32 on CART's and Expendable's readers) and a
   window that gives up inside it. None of the 17 console launches showed it.
2. **A load that never ends** [host]. A call that found the low reader's own single block still coming returned without a
   wait and without a limit. If the SCI is stopped inside that block (0.33 ms), nothing ever ends it. Very unlikely.
3. **Runs lost in scattered files** [host]. A file that goes on lower on the card counted as held off by the rate rule until the
   read ended, so the calls waited as they did before runs. Data right, speed lost.

The owner chose "Fix first, then Main". The fixes: [cdda-run-fix.md](cdda-run-fix.md).

## Noted, not changed

- A run's end sorts up to 64 blocks with interrupts masked: about 6.4 ms in the model.
- A game that asks less than about 15 times a second loads slower with runs (0.71 against 1.14 MB/s at 67 ms); most
  games ask every frame.
- Reads of 3 to 8 sectors, polled once a frame with no usable SCI interrupt, are slower (3 sectors 0.17 against 0.29 MB/s).
- An SCI stopped during a run is noticed after 256 visits, as in the original.
- Exit, fault and report pages do not stop a live run: up to 42 ms more DMA into the old game's buffer.
- Raw bytes lie at the end of a buffer before the read reaches it, and stay there after an abort.
- No test of the project drives the worker, the helper and the low reader together. The reviewers' two harnesses are kept:
  a model of the SH-4, SCI, DMAC, cache and card that runs the linked programs
  ([sim](evidence/cdda-run-review/sim)), and additions to the integration test
  ([integration](evidence/cdda-run-review/integration)). Both were scratch tools; their scripts name scratch paths.

## The rest of the merge

- Two host tests did not know the `KUI_NATIVE_STOP_STEP` blocks: repaired in `a94f5a36`, tests only.
- 19 games with a reader of their own were refused in the words of the C-L trials when the file was missing: reworded.
- A copy of Flycast's `reios.cpp` in the evidence: replaced by its address and hash.
- Open, small: a too-large SD game refused before the first menu song has loaded leaves the menu silent
  (`src/dreamcast/main.c:1042`); "Check launch" does not free the menu songs, as on Main.
- The distributed readers' code does not change with the merge, and no CD music reader is in the published software.
