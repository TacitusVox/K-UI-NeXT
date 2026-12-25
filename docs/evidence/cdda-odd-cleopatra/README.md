<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Cleopatra Fortune (T16603M) and the pd 2.02 controller driver

Read with [the study](../../cdda-cleopatra-study.md). Host work only. The
programs are read where they are; nothing here holds program words.

Rerun, from any place (about one minute, one core):

    B2_CORPUS=<the corpus folder> bash docs/evidence/cdda-odd-cleopatra/run.sh <scratch folder>

The checkout needs `.deps` (the make line gives each core file K-UI's own
switches).

| File | What it is |
|---|---|
| `pd202.py` | Compares 15 parts of program 156 (literals as holes) with all 426 programs. Output `outputs/pd202.txt` |
| `proto.h`, `proto.c` | The prototype witnesses. A part is compared with the same part of 156, read in place, so no program word is stored |
| `prototype.py` | Writes prototype copies of `vmu_native_heap.c`, `vmu_native_exit.c` and `vmu_native_firmware_exit.inc` into the scratch folder: NEG in the start-up call, one start-up row for 156, and the new exit pair |
| `gates.c` | Runs K-UI's own record builder over the 426 with the prototypes off and on, then answers each gate for the pd 2.02 programs. Output `outputs/gates.txt` |
| `run.sh` | Runs both |

Limits: the driver and layout are not put into a record here, because the
record's checks know no family 6. `gates.c` proves their addresses against
each other instead ("parts bound"). Nothing here is a console result.
