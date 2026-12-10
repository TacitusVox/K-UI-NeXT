<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music round 3, groups B and D: delivery (K-UI and CD music reader)

Status: **delivered 9 December 2026, 19:36 CST. Run on the console 9
December: 7 of the 9 new discs played music. MagForce Racing and F1
Racing Championship stopped before the game. Neither stop is its rule's
fault: MagForce moves its own stack, F1 Racing Championship sets up its
heap before its hardware. Both diagnosed on the host
([result](#console-result-9-december-2026)).**
Spec: [cdda-groups-b-d-after-e1-study.md](cdda-groups-b-d-after-e1-study.md),
"The spec: the next widening round (roadmap round 3)".
Evidence: `docs/evidence/cdda-bd-round/` (its [README](evidence/cdda-bd-round/README.md)
lists the commits, recipes and checks).

The owner, 9 December 2026 (CST): "Build the groups B and D round". That
took the study's recommended decisions:
- all six rules: g, h, i, census data words, D3 and D4;
- g without family 8's closure;
- no rule j.

Built on Opus at high effort, with ultracode off. Packaged and recorded on
Opus at medium effort.

Baseline:
- K-UI `2ef39f4e2f3c`, installed ([E1 round](cdda-e1-round.md)).
- CD music reader `116aa23527c4`, the low-keep build on the card
  ([class launch](cdda-class-launch-result.md)).

## What changed

| Commit | Change |
|---|---|
| `5508a5d2` | Families 18, 19, 20: shape rows; the reader publishes bits 6 to 8 |
| `c129192a` | The stage pre-arms the restart entry of families 19 and 20 |
| `9525c784` | Rule g, family 18; K-UI bit 0x40 |
| `d6e0a120` | Rule h, family 19; bit 0x80 |
| `7b22fd20` | Rule i, family 20; bit 0x100 |
| `46facb80` | Census data words (K-UI only) |
| `ab6bb1e9` | The binding takes raw buffers of any alignment; the reader publishes bit 30 (KUIXRL01 `0xC00001FF`) |
| `06a55c02` | Layout rule D3 |
| `2169b7ca` | Layout rule D4 (K-UI only; rides on D3's binding) |
| `1ea24df1` | The reader-inputs record `f2d44452…` |

Each rule is its own commit. The round was asked for as one build with
one console round, as the spec says.

## Delivered

`KUI-CD-Music-Round-3-Groups-B-D-09DEC2026-1936-CST-1ea24df141e9-2169b7ca8619.zip`:
11,820,175 bytes, SHA-256
`3ee8faa863929dda51e569e05a358d3b6f09a9bce30729906b1f7a572b0cac46`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `1ea24df141e9` | 3,865,720 | `27152435…7bad7a1` | `7A9B4F30` |
| `KUI/apps/games/retail-native-cdda.kui` | `2169b7ca8619` | 363,500 | `a53928f7…8b35b8da` | `A1C08D08` |
| `KUI/SURVEY/STREAM.TXT` (blank, ID `4674A9D6EE7CE450D0E3F565BEFF4666`) | | 154,112 | `838cfc29…3b5aaf8` | |
| `CONTROL/KUI/boot.kui`, `CONTROL/KUI/runtime.kui` | `2ef39f4e2f3c` | 3,857,552 | `2537a045…5426c0f6` | `615FFE6B` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `116aa23527c4` | 363,232 | `43bc1b89…7a363031` | `CFA8F7E1` |

- `CONTROL/` holds the files on the owner's card today. Both were rebuilt
  in clean worktrees and equal their delivered hashes: K-UI from E1's
  archive, the reader from the low-keep archive.
- The new files are also kept as `kui-runtime-1ea24df141e9.kui` and
  `retail-native-cdda-2169b7ca8619.kui`. The README, inventory and sums
  are `package-README.txt`, `package-INVENTORY.json` and
  `package-SHA256SUMS.txt`. The script is `package.py`.
- The ZIP was unpacked and checked: every sum, both K-UI files identical,
  every module's build and CRC by `runtime_package.py verify`.
- Before the copy, the README asks the owner to confirm that the
  Diagnostics first line names `2ef39f4e2f3c`, and after it
  `1ea24df141e9`. It asks for no photo of that line.
- **Not in it:** KUPs, banks, selection records, settings, cards, saves,
  games and every other module.

## Checks (host and linked only)

From the build's [evidence](evidence/cdda-bd-round/README.md):
- **The 426 programs** [count]. Each rule's bit off: every program as the
  baseline. All on: 20 admitted (12 soundtrack discs), Virtual-On (J) B
  to C, Max Steel D to B, 14 gate-only changes. That is the study's set.
- **Other readers** are the same bytes: the installed dual `f8807cb16561`,
  the Test 84 dual, the physical root and all 24 CE recipes. The six
  start-up-fix readers differ only in the build label.
- **Memory.** The worker's data stays at `AC10CA60`. The stage end moves
  from `8CED4E88` to `8CED4FA8`, which places every program as before.
  `stack_depth.py` passes. Room round 2 was not needed.
- **VGA.** `check_native_test_vga.py` and `make test-game-vga` pass.
- **K-UI.**
  - `check_gui_lines.py` passes from the clean checkout.
  - Production admission runs against these exact bytes: `--verify-gui`,
    and the CD music route test with the new reader.
  - K-UI `2ef39f4e2f3c` rebuilt gives its delivered bytes.
- **One test fails, and it is the test** [code]:
  - `tests/test_stage_tv60.py` reports "stage main does not read PDTRA"
    on the new reader. It passes on the control.
  - The PDTRA read is present. The instructions after both PCTRA loads
    are the same in both builds.
  - Stage main now starts 0xD4 bytes later, so its literal pool holds
    other addresses. One of them, `8CE3D524` at `8CE06004`, decodes as a
    PC-relative load pointing at `8CE06098`. That is the real
    `mov.w @r1,r2` that reads PDTRA. The test's literal filter therefore
    drops it as data.
  - The test is not changed in this round
    ([`tv60-check.txt`](evidence/cdda-bd-round/tv60-check.txt)).
- **Review.** Only the build's own review was done. No independent review.

## The console round

Settings:
- Virtual VMU Off, Background loading New, CD music On.
- Cold CD boot.

| # | Disc | Rule |
|---|---|---|
| 1 | KOF Dream Match 1999 (US) | Control |
| 2 | F1 World Grand Prix V2.002 (J) | Control (rule e) |
| 3 | Ms. Pac-Man Maze Madness (US) | Control (a 2.01 record) |
| 4 | Sega Extreme Sports (E) | g |
| 5 | EOS (E) | g |
| 6 | Sega GT (E) | g, with the data-word proof |
| 7 | Kao the Kangaroo (E) | h |
| 8 | MagForce Racing (E) | i |
| 9 | F1 World Grand Prix V1.011 (J) | Census data words |
| 10 | Soul Fighter (E) | D3 |
| 11 | F1 Racing Championship (E) | D4 |

Optional: Xtreme Sports (U), Conflict Zone (E), Magic the Gathering (J).

What an outcome means:
- **Starts and plays:** the rule holds for that disc.
- **The reader's page before the game:** with code 2/0x67 or 2/0x48, it
  is the pre-arm of h or i.
- **Page 0x100 in play:** the game reached an exit. The next step is the
  same disc with CD music Off.
- **A refusal on Diagnostics:** K-UI and the reader disagree on the bits.

Expected: about 4 stops among the 12 soundtrack discs [estimate: the
spec's base rate].

## Console result, 9 December 2026

K-UI `1ea24df141e9` (the owner's Diagnostics check; the saved log's first
line), CD music reader `2169b7ca8619` (every saved report). Virtual VMU
Off, Background New, CD music On. Evidence:
`docs/evidence/cdda-bd-round/console-2026-12-09/` (`STREAM.TXT`, then the
same file with one more slot, `STREAM-2.TXT`; `decoded.txt`,
`decoded-2.txt`, `diagnostics.txt`, `pages.txt`).

| Slot | Disc | Rule | Result |
|---|---|---|---|
| 000 | KOF Dream Match 1999 (US) | Control | 92.9 s of music, 0 dry, MANATEE 1.01.3B. As before |
| 001 | F1 World Grand Prix **V1.011** (J) | Census data words | 61.6 s, 0 dry, MANATEE 2.00.09. **First run of this program**. The owner had only this version: the V2.002 control was not played |
| 002 | Ms. Pac-Man Maze Madness (US) | Control | 57.8 s, 0 dry, MANATEE 2.02.04. **No music until the owner changed the volume**; the counters show no break (below) |
| 003 | Sega Extreme Sports (E) | g | 153.1 s, 0 dry, 4 channels taken |
| 004 | EOS (E) | g | 219.5 s, 0 dry |
| 005 | Sega GT (E) | g | 54.3 s, 0 dry, MANATEE 2 |
| 006 | MagForce Racing (E, program 697) | i | **Stopped before the game**, with only the build line on screen ("failed before it got out of bootstrap 2"): the low resident's failure page. Launch record only. Cause: the game's stack (below) |
| 007 | Soul Fighter (E) | D3 | 95.8 s, 0 dry, MANATEE 1 |
| 008 | F1 Racing Championship (E, program 425) | D4 | **Stopped on the stage's page**: PHASE 0xA (the CD music route's bind), DETAIL 7 (its structural check refused). The lease had been taken; `0C4DBF20` is its payload inside the pool, in the physical form the stage records. Launch record only (`pages.txt`). Cause: the start-up order (below) |
| 009 | Kao the Kangaroo (E, retail, program 629) | h | 102.4 s, 0 dry |

- **The Kao demo** (T0000M V0.800, program 628) was launched first by
  mistake. K-UI refused it ("SDK not recognized; the stage would stop"),
  as the study predicted: the demo has four exit shapes at once
  [record: `diagnostics.txt`; study, B's seven].
- **What holds** [console]: rules g (3 discs), h (retail Kao), census
  data words (F1 WGP V1.011) and D3 (Soul Fighter). The pre-arm of
  family 19 ran on the console with Kao.
- **Not yet shown** [console]: rule i's install path (MagForce, family
  20) and D4's binding (F1 Racing Championship). Neither was reached:
  both games stopped earlier, for causes of their own (below).
- **Ms. Pac-Man's silence** is the second of its kind (E1's run: a
  silence mid-play that came back when the owner changed the volume).
  This time the music was silent from the start. The report shows drive
  and output playing, CD mixers `0F1F` and `0F0F`, and every break
  counter 0 [record]. The cause lies in the level path, which the report
  does not keep. It is roadmap round 5's measurement, not this round's.

## The two stops, diagnosed (host, 10 December 2026)

Both read on Opus at max effort, read-only. Program bytes and disassembly
stay in the scratchpad.

### MagForce Racing: the game moves its stack [code; count]

- **The page.** Only the low resident's failure page shows the build line
  alone (`kui_vmu_observe_low_failure`,
  `src/loader/vmu_native_background_resident.c:223`). The stage's and
  worker's pages start with HYBRID.
- **What the game does.** Before its first heap call, its system set-up
  copies the stack into a 128 KiB array in the game's own uninitialised
  data and switches to it. At the heap call the stack is `8C15BD48`.
- **What the reader does.** The CD music reader's low heap hook accepts a
  stack only in `0C008100`–`0C00F400` or `0CFF0100`–`0D000000`. It
  refuses this one, and the failure page follows.
- **Rule i is not the cause.** The record (family 20, its four entries,
  the plain heap at `8C600000`, 10 MiB) matches the game. The stage's
  pre-arm passed: a failure there draws its own page 2/0x48. Family 20's
  install path was never reached.
- **The same failure as Unreal Tournament's round 1**
  ([cdda-unreal-stack.md](cdda-unreal-stack.md)), with the stack moved into
  the game's data instead of the top of RAM.
- **Reach.** No other family 19 or 20 program moves its stack before its
  heap call: Kao, Conflict Zone, Dragonriders and MoHo keep theirs near the
  entry [count]. MagForce U (698, not admitted) has the same routine. The
  routine's ending also appears in The Nomad Soul (833) and five Ready 2
  Rumble programs. Those were not followed.
- **Fix (design 1).** The reader accepts a stack in the game's own RAM,
  between the end of its image and the lower of its pool start and
  `0CE00000`, with bounds from K-UI's record. The places are those of UT's
  `TOY_TOP_STACK` fix plus one: the SCI low heap hook, both stage installer
  checks, the put-back window, and the heap-restart worker check. The hook
  has 4 bytes free; loading the existing second range's bounds from the
  control block would free 8 [estimate: the map, not every user of the
  layout]. Reader only, no K-UI change; one build, one console run
  [estimate]. Past the hook MagForce reaches code never run on a console:
  family 20's exit patches, a lease from a plain 10 MiB pool, the music.
- A run with CD music Off isolates nothing: every native reader's hook
  checks the stack the same way.

### F1 Racing Championship: the heap comes before the hardware [code; count]

- **The page** (`vmu_native_heap_probe_stage.c:399`): PHASE 0xA is the
  CD music route's bind (`vmu_native_sdk_sci_route_stage.inc:45-149`).
  DETAIL 7 (line 110): the exact check found no known game, and the
  structural check then refused. The second DETAIL repeats the phase.
- **What had already worked.** The lease was taken and checked, and the
  worker installed. `0C4DBF20` is the lease's payload (the pool start
  `8C4DBF00` plus its 32-byte header), in the physical form the stage
  records (`vmu_native_passive_stage.inc:647`). My first reading of this
  page as an allocator fault was wrong.
- **Why the bind refused.** The game's `main` makes its heap call
  (`8C0CCF66`) before the SDK hardware init (`8C1917E0`) that fills the
  interrupt vectors the route checks. The stage binds at the heap call,
  so the live table checks cannot pass. K-UI's header assumes the heap
  call follows the hardware init (`include/kui/vmu_native_heap.h:129`);
  its admission never checks it.
- **D3/D4 are not the cause.** The layout binding runs only at the first
  controller submit, which was never reached. D4 only let the program
  reach the stage. D4's "second root" is very probably the game's second
  system start [inference].
- **Reach** [count: a static heuristic over the 426]: four programs show
  this order. F1 Racing Championship is the only one admitted. UEFA Dream
  Soccer (very probably) and two WWTBAM files (possibly false positives)
  are refused today. All 8 discs that played in this round, and the other
  160 admitted programs with a heap call, have the usual order.
- **Fixes:**
  - **Design A (K-UI only, low risk):** K-UI proves the start order and
    otherwise refuses the combined reader with the existing "Set CD music
    Off" message. About 150–250 lines and a host run over the 426
    [estimate]. No music for this game.
  - **Stop-gap:** withdraw D4, which admits only this program.
  - **Design B (for its music, medium to high risk):** bind the route
    late and again after each refill of the table (the game's second
    system start empties it again). Speed Devils' fix F1 was the same idea,
    designed and not built. It needs a design study first.
- **Not measured:** which live check fired first; how the game behaves
  on the standalone reader with CD music Off.

## Not established

- **D4:** whether the game's second initializer call disturbs the bound
  controller was not read.
- **Family 20 (rule i):** its stage and worker paths were not run on the
  host for a real record.
- **Census data words:** for program 432, production keeps a data-word
  proof record (`data_words` 0). The study's prototype counted 1. The
  build agent read the spec as allowing this. Nobody else checked that
  reading.
- **Not built in this round:**
  - rule j (the Rush 2049 discs);
  - room round 2;
  - a fix for the TV 60 Hz test's literal filter.
