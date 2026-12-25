<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Freestyle Scooter (Europe) with CD music, paper study

For [the study](../../cdda-freestyle-study.md). 24 December 2026 (CST).
Host work only. No reader or K-UI was built and nothing ran on a console.
The owner's program (`464-T40214D-50-FREESTYLE-SCOOTER`, 849,824 bytes,
CRC-32 `E3BBD1F1`) is read in place. These files hold addresses, sizes,
check sums and counts, never program bytes or disc data. The one edited
copy of the program that the model starts is made in a temporary folder
and deleted by the script.

Two commands make every file in `outputs/` except `route.txt` (80 seconds
and 5 seconds):

    B2_CORPUS=CORPUS bash run.sh TREE outputs
    B2_CORPUS=CORPUS bash patch_check.sh TREE > outputs/patch-check.txt

`CORPUS` is the unpacked 20 November bundle with `games/`. `TREE` is a
checkout of this repository; the reader's disc code is compiled from it.

| File | What it is | Output |
|---|---|---|
| `facts.py` | The program facts of the page: the two writes, the switch nobody uses, every low address the program loads, the disc library's requests, who starts what | `facts.txt` |
| `apply_check.c` | K-UI's own low-keep code (`include/kui/game_low_keep.h`) on the real program: today's list, the two-edit list, a wrong value | `apply_check.txt` |
| `model/fs_model.c`, `model/sh4.h` | The program's start-up on the PC, with the reader's own disc code (`src/core/retail_gd.c`) behind its disc calls, V-blank interrupts, a controller and the reader's 284 KiB taken from the bottom of its memory | the five `model-*.txt` |
| `model/layout.txt` | The disc's tracks and files, by sector | |
| `tslib_scan.py` | The same library, the same write and the same sound driver file in the 426 folders of the corpus | `same-library.txt` |
| `low-keep-vblank.patch` | The reader's commit, ready to apply: the switch, the second edit, the corrected comment and the two tests. **Not applied to the tree** | |
| `patch_check.sh` | The patch in a temporary copy: the list's host test in both forms on the real program, and a dry run of the everyday reader's recipe with the switch off and on | `patch-check.txt` |

| Output | What it shows |
|---|---|
| `model-no-edit.txt` | 5 s, the program as it is: the wipe (16,128 bytes) and 261 single writes |
| `model-todays-edit.txt` | 5 s, with today's list: the 261 single writes are still there |
| `model-start.txt` | 1.3 s, today's list: every disc call with its time and place, and 29 writes before disc request 22 |
| `model-both-edits.txt` | 12 s, with both edits: 0 writes, 720 V-blanks, 348 requests, none refused |
| `model-system-area.txt` | 6 s, with both edits: what the program touches from `8C000000` on. Only the system's call table and settings |
| `route.txt` | K-UI's own launch check with the everyday reader: READY |

**`route.txt`** comes from the six-game round's script. `MAKELOG` is the
output of a dry run (`make -n -B -f Makefile.dc BUILD_ID=0`) of K-UI's
objects:

    ../cdda-b1-build/routes.sh TREE MAKELOG \
      ../cdda-run-fix/retail-native-cdda-1897440c59f4.kui OUT.jsonl 464

**Limits of the model.** `SLIP.GRV` and the movies are not on hand and
read as zeros, so the game stays on its first, empty screen. A card read
takes a fixed, short time. The reader's program itself does not
run: only its disc code does. The model has no picture and no sound.

**Limits of `facts.py` and `tslib_scan.py`.** They see addresses loaded
from constants, and direct branches. A pointer built another way would
not show. That is the way the second write was missed in December, so
the model watches the memory itself.
