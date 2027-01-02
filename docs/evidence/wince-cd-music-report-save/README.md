<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music, reports saved to the card (28 December 2026, evening)

**Status: console-run in part, 28 December 2026** ([results](#console-results-28-december-2026-late-evening)). It takes the place of
[the ZIP of 28 December 19:03](../wince-cd-music-rc2/README.md), which had not been run either and stays as the comparison.

`KUI-WinCE-CD-Music-Report-Saving-28DEC2026-2029-CST-fd3df5a0f801.zip`, 18,515,944 bytes, SHA-256
`5372e4cc23c1dbebbd74047fab6891d3359a799c7a7cb4cf70f35ce153082857`.

## What it is

- **One behaviour change:** [the report is saved to `KUI/SURVEY/STREAM.TXT`](../../wince-cdda-report-save-spec.md),
  `KUI_CE_REPORT_SAVE=1`, source `6b0714c9` and `227448f3` (the review's points).
- **49 CD music modules of `227448f3f7fa`**, 14,504 to 14,536 bytes larger than those of `3745ff510b53`. Built from
  the commit as it is, so their launch line also says `3.0.0-rc.2` where the last ones said `rc.1`.
- **`ce-boot.kui` of `3745ff510b53` and K-UI `fd3df5a0f801`** (4,134,424 bytes), the files of the last ZIP. K-UI is
  the same size as before: the change is in the readers alone.
- **`2-BACK/`** as in the last ZIP, and a blank `STREAM.TXT` with 100 slots for a card that has none.

## Checks

- **Switch off:** all 50 files built again from `6b0714c9` (with the version text of rc.1, as on 28 December) are the
  recorded bytes. `227448f3` changes only a source that is not compiled then, and a test.
- **The accepted readers** (same version text, same commit): 83 built again, all the same bytes: the 24 Windows CE recipes
  and 59 readers of the regular games, Mortal Kombat Gold's current `dfd2c53fd015` among them. Not rebuilt: Standard
  `9209cc9e1e42` and the older files of `f8807cb16561`, `5032d31d211d`, `cc81e63ca4d2` and `d3c8472d8302`, which stay on
  the card as they are.
- **Switch on:** all 49 modules pass the build's layout, instruction, stack and pinned-body checks. World Party: resident
  16,250 bytes, unchanged but for one moved address; upper block to `8CFB63F4` of `8CFBF000`; worst masked
  stack 584 of 2,000 bytes. No game gets less memory.
- **Launch preparation** by K-UI's own source: 49 of 49, raw and 2048-byte DATA, Nightmare Creatures II also with 89
  tracks, with the test's stand-in for the kernels (the real ones are not in this container).
- **Host tests** (`make test-wince-report-save`), on cards modelled byte by byte: the hold, the end of the game, the
  save (a card stopped at any point of a read, refused and lost writes, a dead card, a port that stops at any point, a slot
  no longer blank, a damaged seed), the text at every length, and the stage on FAT32 and exFAT.
- **`make -k test`:** all pass but the three known to fail the same way on Main: `test-ce-gd-completion-lifecycle`,
  `test-ce-virtual-vram-copy`, `test-toy-test-switches`, which compare old source text.
- **One independent review.** It found no way to write a sector other than the claimed ones and none to hang a running
  game. Its points, all taken: the data output's pin setting is given back before anything is sent (a possible failure on
  the console that the first host test could not see); a stopped port is taken anew; no part of a row is left when it does
  not fit; the README no longer says that every fault page is saved. One is left as it is and [written down](../../wince-cdda-report-save-spec.md#what-is-not-known):
  the hold cannot tell an old controller answer from a new one.
- **Not done before delivery:** a console run, and anything with the games' own programs.

## The console round

The [19:03 round](../wince-cd-music-rc2/README.md#the-console-round) on these files: six games and one control,
one launch each ([README of the ZIP](package-README.txt)). Only Greatest Arcade Hits 2 (CD music Off) needs a photo.
`python3 tools/toy_cdda_report.py STREAM.TXT` prints the saved reports with their values named.

## Console results, 28 December 2026, late evening

K-UI `fd3df5a0f801` (diagnostics log), modules `227448f3f7fa`. [The four saved reports](console-2026-12-28-slots-96-99.txt).

- **Saving works:** four games in a row left whole reports in slots 96 to 99, which filled the owner's file of 100. Which of
  the two presses saved each is not recorded.
- **Music:** no gap and no fault counted in any of the four.

| Launch | Music plays | Blocks | Lost bytes per 1,000 blocks | At 6.25 MHz |
|---|---|---|---|---|
| Sega Rally 2 (US) | 3 | 51,590 | 46 | 3% |
| Super Runabout (US) | 12 | 169,646 | 106 | 50% |
| Spirit of Speed 1937 (PAL) | 1 | 75,773 | 35 | 19% |
| Spirit of Speed 1937 (JPN) | 1 | 69,130 | 47 | 16% |
| Greatest Arcade Hits 2, CD music Off (photo) | - | 61,684 | 4 | not on the page |

- **Greatest Arcade Hits 2** started with CD music Off, on `ce-boot.kui` of `3745ff510b53`: guard 0, no CRC errors.
- **Spirit of Speed 1937:** the PAL and Japanese discs have the US disc's `0WINCEOS.BIN` (`7093D810`), so the US disc uses the same reader.
- **Worms World Party** (control): PAL and US played as normal [owner]. No report of either: the file was full.
- **KISS Psycho Circus: not a result for its reader.** The disc was the European T40506D, whose kernel
  `f75dcac5de8c` (1,202,176 bytes) has no reader; K-UI refused it by name. The US disc T41901N has not been run.
- **Nightmare Creatures II: not a result for its reader.** The disc was the PAL one [owner], whose kernel `1955aeed9d30`
  has no reader; K-UI wrote no launch record. The US disc T9504M has not been run, so the 96-slot map in K-UI is untested.
- **K-UI:** "Game launch settings collection full": the store holds 128 games. A new game's choices, CD music among them,
  are not kept until it has room.
- **Not told:** how the four games sounded and played.

For runs in the games' own reads (step 4 of the reader plan): a lost byte came every 9 to 29 blocks with music, 228
without. The plan's limit is 4. This is a bound, not a measured run length.

Packed by [package.py](package.py); [inventory](package-INVENTORY.json), [checksums](package-SHA256SUMS.txt).
