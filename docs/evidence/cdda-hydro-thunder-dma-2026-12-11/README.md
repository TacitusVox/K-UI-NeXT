<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Hydro Thunder (PAL): the DMA destination 00830040, 11 December 2026 (evidence)

For [`docs/cdda-hydro-thunder-dma-destination.md`](../../cdda-hydro-thunder-dma-destination.md).
Host study only. Nothing here was built for a console or run on one. No
source file of K-UI or a reader was changed.

## Inputs

The owner's CD-audio bundle of 20 November (re-uploaded 5 December), read
in place in the session's scratch folder. No game bytes are in this
folder. The outputs hold addresses, short instruction excerpts, SDK
message strings, file names, sizes and hashes.

| File (bundle `games/` folder) | Bytes | SHA-256 |
|---|---|---|
| `571-T-9702D-50-HYDRO-THUNDER/1ST_READ.BIN` | 1,888,290 | `d6e4e74828281cd06366c5d19d8b30d33c016677288a1bed243ab187443e8c2c` |
| `571-T-9702D-50-HYDRO-THUNDER/startup-info.json` | 23,023 | `20fe180b1c8fc16f4545d0e17753b184053a65241e31b215f62936ba35c2bee5` |
| `573-T-9702N-HYDRO-THUNDER/1ST_READ.BIN` | 1,922,582 | `5749211daa4bb371e4d9da4f600bcda38fb5b4c1b1450762f72a58ef337fb1dc` |
| `573-T-9702N-HYDRO-THUNDER/startup-info.json` | 23,020 | `73344c815a51dab9ddc4057a5d73faa367e2072bf5ccf9acb023f399158a5b2c` |

- The PAL program's CRC-32 `55e9b520` and its start sector `85CED` are
  the ones the console's launch record names (`BOOTCRC 55E9B520`,
  `BOOTLBA 00085CED`, slot 006 of
  `../cdda-f1-f2-round-1/console-2026-12-11/STREAM.TXT`). So the bundle's
  program and disc layout are the ones that ran.
- `startup-info.json` is the extractor's record of the disc: track table
  and the full ISO file inventory (name, start sector, size). `WRAP.KAT`
  itself is not in the bundle; only its name, sector and size are used.
- `library.json` of the bundle was not needed and was not read.

## How to run

    python3 -I trace.py BUNDLE

`BUNDLE` is the folder holding `library.json` and `games/`. It needs
`sh4-linux-gnu-objdump` (GNU Binutils 2.42 here; Python 3.13). It
disassembles both programs into a temporary folder that it deletes, prints
the excerpts and checks, and exits non-zero if any check fails. The run
for this study is `trace-output.txt` (0 checks failed).

## Files

| File | What it is |
|---|---|
| `trace.py` | The script: inputs and hashes, the request against the disc inventory, the instruction excerpts, SDK strings, literal searches, the US comparison, and 11 checks |
| `trace-output.txt` | Its output for this study |

## What was not done

- No emulation, no console run, no build. The chain from the game's state
  manager to its bank loader was not traced: only the bank loader, the
  name table entry `WRAP.KAT`, and everything from the loader down to the
  console's disc service.
- The US program was compared only at the disc read routine.
