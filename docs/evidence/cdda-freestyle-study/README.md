<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Freestyle Scooter (Europe) with CD music, paper study

For [the study](../../cdda-freestyle-study.md). 24 December 2026 (CST).
Host work only. No reader or K-UI was built and nothing ran on a console.
The owner's program (`464-T40214D-50-FREESTYLE-SCOOTER`, 849,824 bytes,
CRC-32 `E3BBD1F1`) is read in place. These files hold addresses, sizes,
check sums and counts, never program bytes or disc data. The one edited
copy of the program that the model starts is made in a temporary folder
and deleted by the script.

Three commands make every file in `outputs/` except `route.txt` (2
minutes, 5 seconds, 1 second). With `LONG=1` in front, the first one also
makes `model-108-seconds.txt`, in 4 more minutes:

    B2_CORPUS=CORPUS bash run.sh TREE outputs
    B2_CORPUS=CORPUS bash patch_check.sh TREE > outputs/patch-check.txt
    python3 -I resident_zeros.py TREE > outputs/resident-zeros.txt

**Second reader, 25 December 2026 (UTC).** Every command was run again,
`route.txt`'s too, and every output came out the same. `patch_check.sh`
gave the same output on this thread's line at `691b5806`. Added then: the
108-second run (made three times, the same each time), the model's option
`-frees` with `model-leave.txt`, `resident_zeros.py`, and
`area_search.py`, the second reader's own search of the program. To test
that search, two more writes were put into a private copy of the program,
one with an address made by shifts and one with an unknown part. It named
both. The copy is deleted.

`CORPUS` is the unpacked 20 November bundle with `games/`. `TREE` is a
checkout of this repository; the reader's disc code is compiled from it.

| File | What it is | Output |
|---|---|---|
| `facts.py` | The program facts of the page: the two writes, the switch nobody uses, every low address the program loads, the disc library's requests, who starts what | `facts.txt` |
| `area_search.py` | Every place in the program that can form an address in the reader's area, or read, write or hand over one. It works the registers out along every branch | `area-search.txt` |
| `apply_check.c` | K-UI's own low-keep code (`include/kui/game_low_keep.h`) on the real program: today's list, the two-edit list, a wrong value | `apply_check.txt` |
| `model/fs_model.c`, `model/sh4.h` | The program's start-up on the PC, with the reader's own disc code (`src/core/retail_gd.c`) behind its disc calls, V-blank interrupts, a controller and the reader's 284 KiB taken from the bottom of its memory | the seven `model-*.txt` |
| `model/layout.txt` | The disc's tracks and files, by sector | |
| `tslib_scan.py` | The same library, the same write and the same sound driver file in the 426 folders of the corpus | `same-library.txt` |
| `low-keep-vblank.patch` | The reader's commit, ready to apply: the switch, the second edit, the corrected comment and the two tests. **Not applied to the tree** | |
| `patch_check.sh` | The patch in a temporary copy: the list's host test in both forms on the real program, and a dry run of the everyday reader's recipe with the switch off and on | `patch-check.txt` |
| `resident_zeros.py` | How many bytes of a reader's part in the area are zero already, in two reader files that this repository keeps | `resident-zeros.txt` |

| Output | What it shows |
|---|---|
| `model-no-edit.txt` | 5 s, the program as it is: the wipe (16,128 bytes) and 261 single writes |
| `model-todays-edit.txt` | 5 s, with today's list: the 261 single writes are still there |
| `model-start.txt` | 1.3 s, today's list: every disc call with its time and place, and 29 writes before disc request 22 |
| `model-both-edits.txt` | 12 s, with both edits: 0 writes, 720 V-blanks, 348 requests, none refused |
| `model-108-seconds.txt` | 108 s, with both edits: 0 writes, 6,480 V-blanks, 3,228 requests, none refused. The two changed places are never read. From 100 s on the game reads its check word `8C056228` at every V-blank (442 reads, 1 of them at the start) and goes on: neither mark of its way out is reached |
| `model-leave.txt` | The game is left with A+B+X+Y+Start after 1.5 s. It gives back two blocks of memory, one at its start and one on the way out. The reader's own test accepts both, and refuses a block of the reader's own part. The way out ends at the console's menu call |
| `resident-zeros.txt` | A zero at a random place changed a byte of December's reader in 90 cases of 100, and would change one of today's in 81 to 84 |
| `model-system-area.txt` | 6 s, with both edits: what the program touches from `8C000000` on. Only the system's call table and settings |
| `route.txt` | K-UI's own launch check with the everyday reader: READY |

**`route.txt`** comes from the six-game round's script. `MAKELOG` is the
output of a dry run (`make -n -B -f Makefile.dc BUILD_ID=0`) of K-UI's
objects:

    ../cdda-b1-build/routes.sh TREE MAKELOG \
      ../cdda-run-fix/retail-native-cdda-1897440c59f4.kui OUT.jsonl 464

**What the hits in `area-search.txt` are.** Each was read by hand:

| Place | What it is |
|---|---|
| `8C0AA350`, `8C0A476C` | The two writes of the page. The second hands the area to the routine that clears it |
| `8C0A24EE` to `8C0A24FE`, `8C0ADA00`, `8C0ADA04` | The two routines that only read there |
| `8C0478DE`, `8C047932` | Two calls to `AC004000`, for a debugger, inside the interrupt routines. The code before each of them jumps past it or returns, and nothing else leads there |
| `8C04770C` to `8C0477FA` | The start-up code copies those routines to `8C00F400` and up, with the word `AC004000` in them |
| `8C060C8A` to `8C060D02` | Reads of a table at `8C00F458`, above the area |
| `8C047CBC`, `8C047D96`, `8C047D9A` | A comparison, and a routine that rewrites an address and that nothing calls |

The 67 places left out read one block, `8C0400C0`, as it is in the file.
There it holds text. The program clears the block at its start, before it
uses it. One of them, `8C02D8A4`, is data and not an instruction.

**Limits of the model.** `SLIP.GRV` and the movies are not on hand and
read as zeros, so the game stays on its first, empty screen. A card read
takes a fixed, short time. The reader's program itself does not
run: only its disc code does. The model has no picture and no sound.

**Limits of `facts.py` and `tslib_scan.py`.** They see addresses loaded
from constants, and direct branches. A pointer built another way would
not show. That is the way the second write was missed in December, so
the model watches the memory itself. One read is built that way too and is
not in `facts.txt`: `8C0A24C0` looks at `8C004020` (2.5 of the page).
`area_search.py` sees both. What it cannot see is an address made from
something that memory holds only while the game runs.
