<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Deep Fighter on the New reader with runs

Written 24 December 2026 (CST). The owner chose this step from the evening's batch: "Deep Fighter, 4 discs", to move
its start-up fix into the new reader, with a page that names what stops it next. Host work only: nothing here has run
on a console. Evidence: [evidence/cdda-deep-fighter-run-reader/](evidence/cdda-deep-fighter-run-reader/).

Tags: [code]; [count] a host run; [console]; [record] an earlier document; [inference]; [estimate].

## In short

- Deep Fighter does not start on the everyday New reader, even with CD music Off: its disc check needs fix A
  ([fix A](cdda-deep-fighter-fix-a-delivery.md)), which was only ever built on the old card driver [record].
- On 19 December, on the old driver with fix A, three of the four versions stopped at the same read of TEXTURE.PAK.
  The page did not say why. France stopped on another request ([diagnosis](cdda-deep-fighter-gd-stop-diagnosis.md))
  [console, code].
- This reader is the everyday one (SCI3 with runs and the call rule) with two switches it already had: fix A, and the
  STEP word on the GD STOP page. **No reader source changed** [code].
- It reads the card in another way than the reader of 19 December. So the game may simply play. If it stops, the page
  names the step. One launch answers it.
- It brings no CD music to Deep Fighter. That is round B1's kind of work and comes after the game starts.

**27 December 2026.** The owner launched every version with CD music Off and got a page headed `BUILD 51494846B661` [console, photo].
That is the RAM map tool, still on the card in this file's place, so this reader has not run yet. The same reader went out again for K-UI
`5ea69e1572cb`: `KUI-Deep-Fighter-New-Reader-26DEC2026-2233-CST-f6419bb24044.zip`
([record](evidence/cdda-deep-fighter-run-reader/again-2026-12-27/)).

**Later on 27 December: it works.** The owner: "deep fighter works with that zip" [console, owner's word]. With CD music On it "fails to even enter bootstrap" [console, owner's
word]: that is K-UI's refusal, expected while no home for the CD music reader is known [inference; the text on the screen was not sent]. Which versions ran was not said, and
no timing file came back, so the reader's build in that run is not confirmed from a log. Next, each on the owner's word: fix A in the everyday
reader as its own round, and a RAM map of Deep Fighter for a home for the CD music reader. The map is [built](cdda-deep-fighter-map-round.md).

## The build

| | |
|---|---|
| File | `KUI/apps/games/retail-native-standalone.kui`, build `f6419bb24044` |
| Size | 76,040 bytes; payload 75,976, CRC-32 `DDF490DE` |
| SHA-256 | `0d791eb4c4987cb8139f31a95e3ed65db29d65fa28eac645bf019e295de014dd` |
| Source | `f6419bb2`: `Makefile.native-standalone-deep-fighter-test` (`KUI_BG_RUN=1`, `STANDALONE_DISC_HEADER=1`, `STANDALONE_STOP_STEP=1`) |
| Replaces for the test | the everyday reader, `8ba142e721b5`, 76,232 bytes, CRC-32 `BD31B1E7`; it is in the ZIP's `RESTORE/` |

- **Against the everyday reader:** the same source. The read timer is left out, because the two switches need its room
  [code]. The timer only measures [record: [bgcall-delivered.md](bgcall-delivered.md)].
- **Room:** 208 bytes free below the stack [count]. The deepest path is 220 bytes against 228 in the everyday reader;
  both keep the check's 64-byte margin [count].
- **The "Diag A" ZIP of 20 December is out of date.** It carries the old driver and would replace the everyday reader.
  This one takes its place.

## Checks on the host

All in [`outputs/`](evidence/cdda-deep-fighter-run-reader/outputs/), from `build_and_check.sh` in a clean checkout of
`f6419bb2` [count]:

- Two builds give the same bytes. The package verifies.
- Fix A's linked hook: function 2 copies 256 bytes to `8C008100` only behind "SEGA"; the other functions are as
  before. Every guard refuses its wrong build.
- STEP with runs: 12 cases on the card, SCI and DMA model, each compared exactly, in two sanitizer builds. The run
  reader's own proof runs first with the switch on.
- The linked page is run and drawn: its 16 lines equal the reference drawing for two sets of values.
- VGA stage present; `make test-game-vga` passes.
- K-UI `9697e21d4a05` admits the file with the same answers as the everyday reader. The installed K-UI contains
  `63b5e1f4`.
- The everyday reader still rebuilds to its delivered bytes from this commit. The reader-inputs hash is unchanged
  (`ec932bad…9725`).
- Two deliberate mistakes are caught: the STEP row showing another word, and a failure recorded without its result.

## The independent read

One read of the build, the switches and the tests, 24 December 2026, by a reader that did not build it. **Nothing
blocks the console run.** It ran no tests of its own.

- **No gap in STEP's recording.** Every way a read can end with an image error goes through one of the four steps.
- **The page is right as linked:** each row reads the word its label names, and nothing wraps.
- **Fix A and runs do not meet.** The hook touches no card, serial or DMA state, and a run writes only inside the
  current read's own destination.
- **No other difference from the everyday reader** was found, apart from the timer, the counters it needed and the page.
  One changed routine (`deliver`) was compared through the source, not instruction by instruction.
- **What it corrected:** the reading table (below), and two comments in the test that claimed more than it does.
- **What the tests do not drive:** a refused command, a busy channel, a last overrun, no extent for a later block, a
  port that will not open after a fault, a refused pin, and a fault latched where a DMA or a run ends. By reading, each
  gives the word in the table. The page check runs the page, not the routine that stores STEP; the reader checked that
  store in the disassembly.
- **One unlikely false reading:** if a read fails in the card's interrupt and the game's next call is an init or a
  reset, the error is cleared but STEP stays. A later refusal page could then show the old STEP.

## Reading the page

STEP is one word of eight digits. The last four are F, I, S and R: F = 1 when the card port had latched a fault, I = 1
when the step ran in the card's interrupt (0: in a game call), S the step, R its result. The two digits before them are
the serial port's status. This table is for this reader, SCI3 with runs; the one in the
[STEP spec](cdda-deep-fighter-diag-a-spec.md) was written for the old card driver [code; the independent read].
`xx` stands for any F and I.

| STEP ends in | What stopped the read |
|---|---|
| `0010`, `1010` | The card port was in use by something else, or it failed its first check |
| `0029` | No piece of the image on the card covers the first block |
| `1037`, `1137` | The card port latched a fault: a byte that came with a serial error or not at all, or a failed check of the port where a DMA or a run ended. Status `20`, `10` or `08` points to the byte; `84` does not say which |
| `0037`, `0137` | The serial pin did not take its setting before a DMA |
| `xx33` | Nine failures at one block, the last one: the card refused the read or the stop command, or stayed busy |
| `xx34` | The same: no data token, or a wrong one |
| `xx35` | The same: the data's check sum was wrong (expected with I = 0) |
| `xx36`, `xx32` | The same: data lost on the way in, or a busy DMA channel. From the third try only the read-ahead of the next block can show these |
| `xx4C` | A sector header in the disc image is wrong; the card gave the block whole |
| `xx49` | No piece of the image on the card covers the next block |
| `00000000` | The reader refused the request; no card read failed. France's stop looks like this, with LBA `0000AF0F` |

- **A run that meets a bad block** just ends, and the single-block stream reads that block again. "Nine failures"
  counts the single-block tries only [code].
- **`1037` with FN 0 can come from the read before.** A fault latched where a finished read's run is closed is not
  reported there. It ends the next read at its first block, and the LBA row names that next read [code]. FN 0 was also
  the pattern of 19 December [console].
- **`SD OVR` is not a warning by itself.** It also counts every run stopped before its last byte, which is how a read
  normally ends [code]. Healthy launches showed 1,113 to 2,382, with 1,461 to 2,293 runs started
  ([Dead or Alive 2](bgcall-result.md), [Star Wars Demolition and Vigilante 8](bgcall-games-result.md)) [console].
- **The other rows:** `SD DMA PIO CMD KEEP` counts blocks by DMA, blocks by programmed bytes, read commands and blocks
  served again from the buffer. `CRC` and `TOK` should be 0 or near it. `RUN ARM SHORT BLK SKIP` counts runs started,
  runs with fewer than four blocks, blocks they brought, and requests no run could serve. `RDR IRQ CALL WAIT` counts
  blocks taken in the card's interrupt, blocks taken in game calls, and calls that waited.

## The console round

New (X), CD music Off, Virtual VMU Off, RAM patches Off; cold boot; one launch per game.

| Run | Disc | Look for |
|---|---|---|
| 1 | Deep Fighter disc 1 (E, T17704D 05 V1.002, `A0CB8AAD`) | Does it get further than on 19 December? A photo of the whole page if it stops; then no more runs |
| 2, 3 | Only if run 1 plays: Germany (T17704D 18 V1.001, `2C76F727`), US (T17705N V1.002, `B30FAF5A`) | The same |

- **France (T17704D 09) is left out.** Its read at LBA `AF0F` lies in the gap between the disc's two areas. The reader
  refuses it, and this file does not change that [record].
- **Control: none.** Only if Deep Fighter fails with no page: Star Wars Demolition (US, T23003N, `9252350F`) with CD
  music Off, which played on the everyday reader on 22 December [console].
- **Bring back:** `launch-timing.txt` first, the photo, one line on how far it got, and any refusal text with
  `diagnostics.txt`.
- **Afterwards** the everyday reader goes back from `RESTORE/`.

## Delivery

- **ZIP:** `KUI-Deep-Fighter-New-Reader-24DEC2026-1837-CST-f6419bb24044.zip`, 94,945 bytes, SHA-256
  `64d98f7432a8e67d06ee628c51e4c0d81ecbecad35a71bb99a34dc8fc81fd85b`. The archive is not in the repository; its
  README, inventory and hashes are [here](evidence/cdda-deep-fighter-run-reader/).
- **No K-UI in it.** The Diagnostics line must name the installed `9697e21d4a05`.
- **One file name, three readers.** This reader, the everyday one and the RAM-map build all go to
  `retail-native-standalone.kui`. Only one can be on the card, so the everyday one goes back after the run.
- **Status:** sent to the owner on 24 December 2026. Not run yet.

## Next, by result

| Result | Next step |
|---|---|
| It plays | Fix A goes into the everyday reader as its own round, and Deep Fighter joins the games that need a home for the CD music reader (it needs a RAM map first; its map build failed before for want of fix A) |
| GD STOP, STEP ending in `1037` or `1137` | The card port latched a fault. The source already has a switch that clears it and goes on (`KUI_SCI3_REVIVE`), but not together with runs. A spec, high effort |
| GD STOP, LBA `0000AF0F`, STEP 0 | France's stop on another version: the reader must answer a read in the gap as a drive would. A spec, high effort |
| GD STOP, any other STEP | The table above names it |
| No page | The one fallback launch above, then a study |

## Not established

- Anything on a console, including whether the game reaches the same read.
- How far the game got on 19 December before its page.
- Why the three versions stopped there.
- Whether the STEP page is ever needed: the old stop may belong to the old driver alone.
