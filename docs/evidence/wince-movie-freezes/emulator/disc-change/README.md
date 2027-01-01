<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The correction on the four discs' real files (host)

`mk.py` builds the stage's search and the controller's change from `tests/test_ce_program_change.c` into two programs that read a real
disc's file list, program and raw sectors; `go.sh DISCDIR SRCDIR` runs them and compares the program with the original.

| Disc | Places | Changed | Refused | Bytes of the program that differ |
|---|---|---|---|---|
| T1205N disc 1, 2 (US) | 1 | 1 | 0 | `f78b00e6` to `090001e6` at 12D8 |
| T7004D 50 disc 1, 2 (Europe) | 1 | 1 | 0 | the same at 12DC |

The independent reader joined the real low reader, the card driver and the controller in one host test with changes planted at random
places: 2,599 blocks changed and none refused over raw and cooked sectors, music and retries; 5,760 reads with errors on the changed
block itself, and 4,151 with the music's runs, all delivered changed.
