<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The everyday Windows CE readers, rebuilt together (1 January 2027)

**62 readers from one source, `d39d3920a6c8`. Checked on a PC; not run on a console, but for Resident Evil 2's file.** Nothing went to Main.

## What was built

`config/wince-readers.json` names every file, its game, its kernel and its recipe. `tools/build_wince_set.py OUT` builds them all
(2 min 43 s on four cores). Source: `683425f8`, the screen wait (`6cbe941d`), eight European and Japanese kernels (`fd120555`, `a23dced4`) and
Main `01039326`; no conflict. Settings as proposed in [the note](wince-everyday-reader.md):

| Recipe | Files | Besides `KUI_CE_SLOW_WINDOW=2 KUI_CE_SLOW_ADAPT=3`, which all have |
|---|---:|---|
| CD music Off, `ce-boot.kui` | 1 | the Quartz recipe |
| CD music | 53 | four Sega Rally 2 kernels: `KUI_CE_CDDA_SOUND_RESTART=1`; Resident Evil 2 only: `KUI_CE_SCREEN_WAIT=1 KUI_CE_REPORT_TICK=1` |
| CD music, 256 KiB | 8 | `KUI_CE_CDDA_QUARTZ=1 KUI_CE_CDDA_COMPACT=1` |

`KUI_CE_SOFDEC_CLOCK` is in none. Resident Evil 2's file is the one the owner accepted, `6cbe941db366`, byte for byte
(SHA-256 `0bca1c08e17a...`): the table pins its build ID and hash, and the tool refuses any other result.

Against the last reader given to the owner for each game:

| | Files |
|---|---:|
| The same file (Resident Evil 2) | 1 |
| Only the build label and its checksums differ | 42 |
| The slowdown: 2 blocks, 16 at most, for 16 and 64 (`ce-boot.kui`, KISS and Nightmare Creatures II, Europe) | 3 |
| The 256 KiB readers | 8 |
| New, no reader before | 8 |

The Makefile defaults stay at 16 and 2, so that the shipped files still rebuild.

## Checks

@CHECKS@

## Known issues

- **Resident Evil 2 with CD music Off: its movies can still stand still.** Not added, as it cannot be kept to this game: that launch runs on
  `ce-boot.kui`, which every Windows CE game with CD music Off uses. The change needs the music reader's controller, so it would put new code
  under all of them, and its search adds up to six seconds to each launch. It is a step of its own, with its own console round.
  Until then: play it with CD music On.
- KISS Psycho Circus (US) stops for lack of memory with CD music On. Use CD music Off.
- KISS Psycho Circus (Europe) asks for a 50 Hz picture and ends with a black screen.
- Wild Metal has no fitting CD music reader.
- `ce-armada-all-on.kui` (Armada with the virtual VMU) is not part of this set and keeps its slowdown.

## Open

- **Console.** The README in the ZIP asks for five launches: Super Runabout (Europe), which loses the most bytes; Sega Rally 2 (Europe)
  V1.001; Rainbow Six (Europe); 4x4 Evolution (US) with CD music On as the control, and Off for `ce-boot.kui`. A separate round, after the
  Quake III one.
- **`config/distribution.json` still lists the shipped files.** New ones take their place only when the owner accepts them.

## Evidence

[`docs/evidence/wince-everyday-set/`](evidence/wince-everyday-set/): `build.json` (size, SHA-256 and options of each file), `compare_older.py`,
`prepare_set.py` and their results, `package.py` with the ZIP's README, inventory and sums. The games' kernels are private and not in the
repository.
