<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The everyday Windows CE readers: source and settings for the joint rebuild

1 January 2027. Answers the coordinator's question after Resident Evil 2 passed. A proposal from the records and six trial builds; the whole
set is not built, and nothing went to Main.

## Source

Start from `683425f8`, the head of `claude/project-thread-1og1n7`, and add in this order:

| Add | From | What |
|---|---|---|
| merge `6cbe941d` or later | `claude/project-thread-n1quic` | the screen wait, the report at any time, both off by default |
| cherry-pick `fd120555`, then `a23dced4` | `claude/project-thread-0xmt9h` | eight more PAL and Japanese kernels. **Not the whole branch:** it carries the handoff's Surfer 4 source and conflicts |
| merge Main `01039326` | `main` | the larger settings store |

Tried here: all four go in without a conflict. Pack step C (`claude/project-thread-cm51px`, `99b01a0e`) was not part of the trial.
Resident Evil 2's reader, built from that tree with the delivered build ID, is the console-tested file byte for byte
(SHA-256 `0bca1c08e17a...`). With the switches off, it and KISS (US) are the files of `96caf34c4214`, byte for byte.

## Settings

**In every Windows CE reader: `KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`** (2 blocks at half speed after a lost byte, 16 at most), for 16 and
2 today. It is cleared: neither freeze came from it. Resident Evil 2 passes with it, Championship Surfer passes with it, KISS (US) runs out
of memory, and KISS (Europe) had 16 and 2. It goes in as a commit of its own.

There is no single reader. Three recipes, one source:

| Files | Settings besides the window |
|---|---|
| `ce-boot.kui`, every game with CD music Off | the Quartz recipe: `KUI_RETAIL_CE_ASYNC_SLOTS=96 KUI_RETAIL_CE_MAP_RECORD=1 KUI_CE_READER_FIXES=1 KUI_CE_VRAM_DMA=1 KUI_CE_VRAM_READ=1 KUI_WCE_PROBE=0 KUI_CE_READAHEAD=0 KUI_CE_POOL_KIB=64 KUI_CE_SCI3=1 KUI_CE_FAST_CHECK=1 KUI_CE_QUARTZ=1` |
| CD music, all kernels but the next row's | `KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1 KUI_CE_CDDA_VRAM_READ=1 KUI_CE_REPORT_SAVE=1`, and the kernel's own options as in the 28 December set. The four Sega Rally 2 kernels (US, Japan, two European) also need `KUI_CE_CDDA_SOUND_RESTART=1` |
| CD music, 256 KiB: 4x4 Evolution, Taxi 2, Sno-Cross (US, Europe), Spirit of Speed 1937, Championship Surfer, Arcade Hits 2, Railroad Tycoon II | the same and `KUI_CE_CDDA_QUARTZ=1 KUI_CE_CDDA_COMPACT=1` |

**Only in `ce-cdda-65807058c3fb.kui` (Resident Evil 2, US and Europe): `KUI_CE_SCREEN_WAIT=1 KUI_CE_REPORT_TICK=1`**, with
`KUI_CE_CDDA_OUTPUT=manatee`. The change is found by the program's code, so it would be safe to look for elsewhere. But none of the other
programs at hand has the loop, and the search adds up to six seconds to a launch.

**Nowhere: `KUI_CE_SOFDEC_CLOCK`.** It failed on the console.

`KUI_CE_REPORT_TICK=1` without one of the two program changes is refused by `tools/check_armada_ce_excerpt.py`, a false alarm. Fix that
check first if the report at any time is wanted in every reader.

## What is still open

- **KISS (US) with CD music On stops** with any of these readers; its music needs a much smaller one. KISS (Europe) needs a 50 Hz picture
  or a change of its own. Neither holds up the rebuild.
- **Resident Evil 2 with CD music Off** runs on `ce-boot.kui`, which has no screen wait. Its movies can still halt. Carrying the change
  there is a step of its own, as the switch needs the music reader's controller.
- **No console run yet** of this `ce-boot.kui` recipe as built, of the 256 KiB readers at this window except Surfer's test build, or of a
  full set from one source. Super Runabout has never run at 2 and 3, and it loses the most bytes: it is the control to take.
- **The 24 accepted files:** keep their own recipes at 16 and 2 so that they still rebuild. New files take their place in
  `config/distribution.json` only when accepted; `reader_inputs_sha256` is refreshed then.

## Trial builds

All six link and pass the recipe's own checks: Resident Evil 2 (new and as `96caf34c4214`), KISS (US), Championship Surfer at 256 KiB (170,892
bytes), Giant Killers (152,284), `ce-boot.kui` (104,552). Host build only.
