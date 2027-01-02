<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Scripts and results behind the Sofdec sound study (31 December 2026)

For [the study](../../wince-sofdec-sound-study.md) and [its spec](../../wince-sofdec-window-spec.md). Nothing here was built for or run on a Dreamcast. **No game program, disc data or capture is included.**
The signatures in `player/find.py` and the addresses in `model/games/` are all that comes from the programs.

| File | What it is |
|---|---|
| `counters.py`, [result](results/counters.txt) | the console's saved counters, turned into time per movie and into what a shorter slow spell would do. Needs nothing else |
| `player/compare.py`, [result](results/player.txt) | the player's functions in Surfer, Tomb Raider Chronicles and Armada against each other |
| `player/find.py`, [result](results/find.txt) | the player found by its code on a disc |
| `player/disc.py` | lists or copies a disc image's files |
| `model/`, [result](results/model.txt) | Flycast with a model of our card reader, and every run of the study with its settings |

## The programs looked at

| Disc (US) | Program | Bytes | SHA-256 begins |
|---|---|---|---|
| Championship Surfer T41403N V1.002 | `SURF.EXE` | 786,944 | `763d1734ad15a798` |
| Tomb Raider Chronicles T36812N V1.000 | `WINCE.EXE` | 989,747 | `c0ea1711` |
| Armada T40301N V1.000 | `WINCE/ARMADA.EXE` | 958,976 | `168b0764` |

## The reader model

It replaces Flycast's answer to the movies' reads, block by block, by the rule and the costs of our reader:

- 352 us of card time and 77 us of processor time a block; 1.05 ms and 0.9 ms for a lost byte; 0.33 ms more for a block at half speed [console, [29 December](../wince-measuring-run/console-results.md)].
- After a lost byte 16 blocks at half speed, up to 64, as `slow_overrun()` in `src/experimental/sci3/sci3.c` does.
- Windows CE is woken by the drive's interrupt at a read's end, as `src/core/retail_gd.c` does. `KSIM_TICK=1` gives the emulator's own answer instead.
- **A byte is lost** when the game's sound driver reads the sound chip's memory during a block (`KSIM_PF`, at half speed `KSIM_PS`), when a picture is copied to the graphics chip (`YF`, `YS`), and at a steady rate a second (`XF`, `XS`).
  The first is measured; the other two are there because the console's counts per movie cannot be met without them. `fit.py` finds values that meet Surfer 4's counts.
- `KSIM_ALL=1.6` makes the game's own code take 1.6 times Flycast's time. That gives about as many late pictures as on the console.

| To run it | |
|---|---|
| Flycast | `fca27f0acddac84e997ecf4bfb2e6e12a8df8ecc`, libretro core, Ninja, Release, OpenGL |
| The harness | the archived kit `KUI-WinCE-CD256-Surfer4-Source-Checks-31DEC2026-1500-CST-e99469d31003.zip` on `codex/wince-reader-handoff`; its `live/host.c` is the program that runs the core |

```bash
python3 -B model/link.py "$FLYCAST_BUILD" "$CORE" "$KIT/live"
cc -O2 -I "$FLYCAST/core/deps/libretro-common/include" "$KIT/live/host.c" -L"$CORE" -l:flycast_libretro.so -l:libEGL.so.1 -l:libGL.so.1 -lpthread -lz -lm -ldl -o "$CORE/host"
export CORE KIT RUNS=/a/private/directory SURF=surfer.chd TOMB=tomb.chd ARMADA=armada.chd      # absolute paths
P1="KSIM_ALL=1.6 KSIM_PS=0.15 KSIM_YF=1 KSIM_YS=1 KSIM_XF=30"
model/batch.sh 2700 "base s3 $P1 KSIM_SEED=1" "short s3 $P1 KSIM_SEED=1 KSIM_WIN=2 KSIM_ADAPT=3" "game stock $P1 KSIM_SEED=1 KSIM_WIN=2 KSIM_ADAPT=3"
PYTHONPATH="$KIT/qvu1" python3 -B player/find.py surfer.chd tomb.chd armada.chd
```

2,700 frames (45 s of the game) are both logos and 11 s of the intro; 7,300 the whole intro. The same settings repeat exactly: four runs made again with these tidied scripts gave the same numbers.

**Left out of the results:** runs made before the model answered with the interrupt, one in which the emulator itself crashed, one whose free card took the whole processor, and the trials of reading ahead, in which Windows CE hung.
