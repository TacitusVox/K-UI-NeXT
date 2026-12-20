<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the Deep Fighter fix A spec (host only)

For [the spec](../../cdda-deep-fighter-fix-a-spec.md), written
19 December 2026, about 22:30 CST (20 December UTC).

- **Host only.** No source change. Nothing was built. Nothing was run on a
  console. The host model is the diagnosis's, with one more opt-in answer.
- **No game bytes.** The owner's programs were read in place with
  `python3 -I`. The outputs hold ids, addresses, counts and hashes.
- **One public file read.** Flycast's `core/reios/reios.cpp` at the commit
  the Windows CE record pins. Its git blob id matches the record. Two short
  excerpts are quoted in `outputs/flycast-case2.txt`; nothing is copied
  into K-UI.

## Inputs

| Input | What | SHA-256 or id |
|---|---|---|
| `cdaudio-20nov/games/` in the session scratchpad | The 426 corpus programs, each checked against the corpus record by size and SHA-256 (426 of 426 matched) | `../cd-audio-corpus-2026-11-20/games.json`, `61b58177…3617` |
| `../cdda-deep-fighter-ret-2026-12-20/` | The diagnosis's model patch (`patch_emu.py`), runner (`run_emu.py`), sites (`outputs/sites.json`) and corpus helpers (`corpus_header_readers.py`), used unchanged | as in its `SHA256SUMS` |
| `../cdda-f1-study-2026-12-11/emu.c` | The F-1 study's SH-4 model | `fe0915ad…74f59c` |
| `../cdda-f1-later-round-3/console-2026-12-14/diagnosis/fn2_reach.py` | Round 3's static scan of who names the function 2 routine, used unchanged (its `scan()`) | as committed |
| Flycast `core/reios/reios.cpp`, commit `04669ebe4164bb589e6a2050aa1559724aa94291` | The BIOS model's function 2 | git blob `0ecde7993bc546bd49f473c5ef40eabfe9b423ab`; SHA-256 `5622108341846a3b6884e0cf15de4cdec8abcf97013a801a615003493614d2b6` |
| `build/native-standalone-general/resident-sci.elf`, `.bin` (local, not tracked) | The standalone recipe built on 7 December at `f8988c28` (label `f8988c2878f0`), as the Speed Devils map delivery recorded | `b691ca8d…aefc7`, `51c2dc32…583b2` |
| `resources/distribution/apps/games/retail-native-standalone.kui` | Main's VGA standalone, build `5032d31d211d`, payload 72,784 bytes, payload CRC-32 `C3E5A00E` | `0b657f029ae7e95a0747eeee3c86748d4c9072b5cf804ba2c13881f0adfa8ffb` |
| `../cdda-combined-19dec/console-2026-12-19/launch-timing.txt` | The owner's log: the card's standalone is `5032d31d211d`, `metric.module_crc32: 0xC3E5A00E`, `metric.module_bytes: 72784` | as committed |
| Toolchains | `sh-elf-gcc (GCC) 15.2.0` from `.deps` (readelf, objdump); host `gcc 13.3.0` | |

## Files

| File | What it does |
|---|---|
| `rerun.sh` | Everything below, in order |
| `flycast_case2.py` | Checks the fetched Flycast file's blob id; prints its IP load and its function 2 |
| `model_fix_a.py` | `patch`: adds two opt-in options to the diagnosis's model (`EMU_KUI_IP`: K-UI's edit of IP byte `0xFC`; `EMU_FN2_FIXA`: fix A's answer, with two mutations). `run`: the identity check alone (disc 1 and 2) and the start from the entry, on all four Deep Fighter programs |
| `corpus_fn2_window.py` | Every program: its function 2 sites, and what it names in `8C008000`–`80FF`, `8C008100`–`81FF` and `8C008200`–`8C00B8FF` |
| `corpus_fn2_named.py` | Every program: round 3's scan of who names the function 2 routine (loads, branches, table words) |
| `room.py` | The standalone low resident's layout, and how much it can grow before its `.bss` meets the guarded stack. Checks that the installed module embeds this resident byte for byte apart from the build label |

## Outputs

| File | Holds |
|---|---|
| `outputs/flycast-case2.txt` | The blob check and the two excerpts |
| `outputs/model-fix-a.txt` | 24 identity-check runs (4 discs × disc 1, 2 × fix A and two mutations) and 4 start runs |
| `outputs/corpus-fn2-window.txt` | One block per program that has a function 2 site or names a window address, then the counts |
| `outputs/corpus-fn2-named.txt` | The programs that name their function 2 routine, the 13 B1 programs, then the counts |
| `outputs/room.txt` | The resident's layout and room |

## Limits

- **Names, not uses.** A program "names" an address when a PC-relative
  `mov.l` loads it. Reads and writes are not told apart. A computed
  address or a call through a table is not seen. Misread data that looks
  like a `mov.l` can be counted.
- **The model** is the diagnosis's (see its README): no interrupts, video
  or GD drive; made-up values are marked. The start runs skip the same
  three steps.
- **Route field.** `route_gui_4d4dcff77494` in the corpus record is an
  older K-UI's route (November). It is quoted as a record, not as the
  current K-UI's route.
- **Room** is read from the 7 December build of the same recipe. Its
  resident equals the installed one but for the 12-character label (11
  bytes differ), so the layout is the same. The build measures it again on
  its own tree.

## Rerun

From the repository root:

    S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad
    sh docs/evidence/cdda-deep-fighter-fix-a-spec-2026-12-19/rerun.sh "$S/cdaudio-20nov/games" "$S/dffixa/rerun"

It takes about a minute and fetches one file from GitHub. It prints the
SHA-256 of each output; they match `SHA256SUMS`. A third argument names
another standalone build folder for `room.txt`; without
`build/native-standalone-general`, `room.txt` is skipped.
