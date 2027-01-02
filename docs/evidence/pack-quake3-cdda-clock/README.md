<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Quake III with CD music, the silent round and the clock fix

For [pack step C](../../pack-quake3-cdda-spec.md), section 14. The first build is in
[pack-quake3-cdda-build](../pack-quake3-cdda-build/README.md).

## The console round, 1 January 2027

K-UI `62f1fa7166a0`, reader `80b31282e52c`, CD music On, New (X) (launch report 1467, `STREAM.TXT` slot 035). The owner's
words: a match "with 3 cpus" did not crash, "didn't hear any music", "All sounds effects were normal". Which arena was not
said. No launch with CD music Off was asked for afterwards, and none was needed for the cause.

The report the owner saved in the game:

| Row | Value | Meaning |
|---|---|---|
| `CD P P2 PA RE END LAP` | `D 0 A 0 0 0` | The game asked for 13 plays and 10 pauses |
| `CD ST RD KEEP REF LOST PJ` | `C0F0D04 0 0 0 D 0` | The last play: track 12, state 4, clock lost. **All 13 plays lost**, none refused |
| `CD O ...`, `CD C ...` | 0 | No music was read from the card and no sound channel started, so the sound driver was never looked at |
| `CD E OW ER WT BAD ST SRC` | `9 0 7 0 0 1` | 7 of 9 read-ahead windows given up after "a quarter second", which the reader measures on the same timer |

So the music volume had no part in it. The routine that plays a track (`8C053E7C`) does not test the volume either
[program].

## The cause [program]

The reader takes the music's time from timer 0 and checks its set-up at each play (`include/kui/toy_pilot_clock.h`): 781,250
counts a second and no interrupt. The library's own start sets exactly that (`8C0B6834`). But the disc library's routine that
closes a file (`8C119C80`) ends with a stretch, `8C119CB6..8C119E57`, that stops timer 0, gives it an interrupt at the highest
level with a handler it writes at `8C010040`, sets its rate from a word at `8C00C000`, and starts it again. With the word the
game's first instructions put there, the rate becomes 12,500,000 a second. The check fails from the first closed file on.
[close_timer.py](../pack-quake3-cdda-build/close_timer.py) runs the routine alone:
[close-timer.txt](../pack-quake3-cdda-build/results/close-timer.txt).

That the routine ran on the console before the first play is an inference: the game closes files while it starts, and the
report does not hold the timer's set-up at a play. No other place in the program writes timer 0's control: every address of
a timer register in the file was listed.

## The fix

One more halfword in the game's memory row: file offset `109CB6`, `9394` becomes `A0CF`, a branch over that stretch to the
routine's own end. The record of the file is closed as before. The program then has CRC-32 `70180E34`. What the left-out
stretch is for in the game is not known; its handler writes one display register.

| Commit | What |
|---|---|
| `d0c09f90` | Reader: the halfword |
| `e87ba30e` | The recipe `q3-clock`, the reader's build ID |
| `f5aae81c` | K-UI: the new reader file |
| `ce5e4a33` | The reader-inputs record |

## Files

| | |
|---|---|
| ZIP | `KUI-Pack-Quake3-CD-Music-2-01JAN2027-1805-CST-a7c675bbcd79.zip`, 12,399,932 bytes, SHA-256 `237bc5bbf463d6e35f180654c5ab74222f3a502723fa92675b7861f420f5aa1c` |
| `KUI/boot.kui` = `KUI/runtime.kui` | build `a7c675bbcd79`, 4,144,712 bytes (the same as `62f1fa7166a0`), SHA-256 `539b8129f589fb77b69756fd42e3a09b7cabe460a696d1f345fbbbf1f4c65244` |
| `retail-native-cdda-q3.kui` | build `e87ba30e1b83`, 378,792 bytes, payload 378,728, CRC-32 `A8EA3D72`, SHA-256 `e946d585d01f86092ce72adf2966fcc0fc0455b0f8fe3b237bc3835bb32cb0bd` |

## Checks

- Against `80b31282e52c` under one label only the start-up part differs, by 8 bytes
  ([same-parts-clock.txt](../pack-quake3-cdda-build/results/same-parts-clock.txt)).
- All 35 CD music readers rebuild to their delivered bytes ([other-readers.txt](results/other-readers.txt)). The Windows CE
  files were not rebuilt: the change lies inside the block of Quake III's own switch.
- `test_native_quake3.py`, `test_stage_memory_fit.py`, `test_native_b1_arena.py`, `check_native_test_vga.py` on the build;
  the route, switch, text and problem-report tests; `make test-native-direct-start`, `make test-game-vga`,
  `make test-shared-game-launch` ([shared-launch.txt](results/shared-launch.txt)); `check_gui_lines.py`;
  `stage_distribution.py --verify-gui`: all pass.
- The launch check on the owner's files gives the same launch record as before ([launch-check.jsonl](results/launch-check.jsonl),
  [stage-check.txt](results/stage-check.txt)). The whole launcher in the same 24 launches: only the four with CD music On and
  New (X) differ from `62f1fa7166a0`, in the reader's build, size and CRC alone.

Not done: a new independent read.

## The console result, 1 January 2027: pass

K-UI `a7c675bbcd79`, reader `e87ba30e1b83`, CD music On, New (X) (launch report 1474, `STREAM.TXT` slot 040). The owner's
words: "Quake 3 fix seemed to work. It did take an especially long time to quit a game and go back to the main menu, but I
think it's fine." And: "Big arena with 3 bots. Worked fine."

| Row | Value | Meaning |
|---|---|---|
| `CD P P2 PA RE END LAP` | `5 0 7 1 0 0` | 5 plays, 7 pauses, 1 resume |
| `CD ST RD KEEP REF LOST PJ` | `A0F0502 0 0 0 0 A` | No play lost and none refused (the first round lost 13 of 13) |
| `CD O KEY RST UND CLK DRP TK` | `6 0 0 0 0 0` | 6 starts of the two sound channels, no gap, no channel taken by the game |
| `CD C BLK RB RR` | `EF86 11A1 32` | 61,318 card blocks of music, 178.1 s; 4,513 rebuilt from the CRC, 50 read again |
| `CD E OW ER` | `5 0` | 5 read-ahead windows, none given up (7 of 9 in the first round) |

`178.1 s` is 61,318 blocks of 512 bytes at 176,400 bytes a second.

Not reported: a save to the memory card, and the page on leaving the game.

### Known issue: the slow return from a match to the main menu

Seen once, not timed. The report holds no times, so it does not say what took long. Read in the program [program]:

- The waits that run on timer 0, which the fourth halfword keeps at the slower rate, are short: 2 ms on closing a file, up
  to 128 ms at one drawing wait. The one long wait is the disc library's 20-second limit on a read that never ends, and the
  report shows no sign of such a read.
- The game's own music stop waits until the disc library accepts it, then until the drive is no longer busy.

Nothing found points to the reader, and nothing rules it out. The owner accepts it as it is. The check that would tell: the
same return with CD music Off, both counted in seconds. It is not worth a round of its own.
