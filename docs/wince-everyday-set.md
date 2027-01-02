<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The everyday Windows CE readers, rebuilt together (1 January 2027)

**62 readers from one source, `d39d3920a6c8`. All three recipes have run well on the console (Sega Rally 2 Europe, 4x4 Evolution US with CD
music On and Off; Resident Evil 2's file before); no reader fault found** ([record](evidence/wince-everyday-set/console-2027-01-01/README.md)).
Super Runabout (Europe) stays black because it asks for a picture a US console on composite does not have. Nothing went to Main.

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

## The package

`KUI-WinCE-Everyday-Readers-01JAN2027-1804-CST-d39d3920a6c8.zip`, 10863081 bytes, SHA-256
`fd7c39cd425e6d49af71a0227bf0bc77a7c43526547dfdd989214e10883eca20`. 1-COPY: the 62 files. 2-BACK: 53 older
readers, the last given for each game. No K-UI, so the one on the card stays.

## Checks

All on a PC, at this source:

- **The table has the right options.** Without the later switches and with that day's build ID, the 51 CD music readers of 28 December come
  out as the same files, and `ce-boot.kui` at 16 and 2 as the Quartz reader `27923cdf4ae7` (`compare-older.txt`). The new `ce-boot.kui`
  differs from that one in its label, its checksums and the two slowdown numbers.
- **K-UI's own launch preparation** takes all 61 CD music readers, 51 of them with the game's real kernel, 10 with a stand-in
  (`launch-preparation.txt`). `ce-boot.kui` was not put through it; its Quartz form passed the boot audit of the 46 European and Japanese
  discs on 1 January.
- **Nothing accepted changed.** The 24 shipped Windows CE files, 35 CD music readers of regular games, Standard, New and the pack reader
  rebuild byte for byte; 26 of 26 other recipes give Main's files.
- **The Windows CE reader's suites** (`tests/run_sci3_ce.sh`) pass at 2 and 3.
- **The project's tests** pass, 1,900 Python tests among them (139 skipped here for want of private files or tools). One record had to be
  renewed first: the stage's text, for two includes that are off in every shipped reader (`tests/fixtures/toy-switch-production-text.json`).
- `check-gui-lines` does not pass on this branch: pack step C is not in it. That matters for a K-UI, and this package has none.

## In the release list

`config/distribution.json` ships 60 of the 62: 23 in place of the files shipped before, 37 new. **The two KISS Psycho Circus readers stay out**: the US
disc runs out of memory with CD music On, and the European one asks for 50 Hz only. Without the file K-UI does not offer CD music for
them, so the US disc always starts the way that works. `ce-armada-all-on.kui` is unchanged. One default in K-UI changes: Resident Evil 2
(US) starts with CD music On. Every other newly covered game starts with it Off until it is turned on.

## Known issues

- **Resident Evil 2 with CD music Off: its movies can still stand still.** Not added, as it cannot be kept to this game: that launch runs on
  `ce-boot.kui`, which every Windows CE game with CD music Off uses. The change needs the music reader's controller, so it would put new code
  under all of them, and its search adds up to six seconds to each launch. It is a step of its own, with its own console round.
  The US discs start with CD music On ([game defaults](game-defaults.md)), unless a choice was saved before; the European discs start Off.
- KISS Psycho Circus (US) stops for lack of memory with CD music On. Use CD music Off; its reader is not in the release list.
- **European discs that insist on 50 Hz** end with a black screen on a US console: KISS Psycho Circus with any cable, Super Runabout with a
  television cable (VGA should work [program]), and by its program The Next Tetris with any cable. The US discs are not affected.
- Wild Metal has no fitting CD music reader.
- `ce-armada-all-on.kui` (Armada with the virtual VMU) is not part of this set and keeps its slowdown.

## Open

- **Console.** Rainbow Six (US) and Super Runabout (US) with CD music On: the least memory and the most lost bytes. Neither has run with CD music.
- **Resident Evil 2 (Europe)** has not run on a console. Once it has, one row in `table.py` lets it start with CD music On too.

## Evidence

[`docs/evidence/wince-everyday-set/`](evidence/wince-everyday-set/): `build.json` (size, SHA-256 and options of each file), `compare_older.py`,
`prepare_set.py` and their results, `package.py` with the ZIP's README, inventory and sums. The games' kernels are private and not in the
repository.
