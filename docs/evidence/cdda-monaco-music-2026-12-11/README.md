<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the Monaco music study, 11 December 2026

This folder supports [../../cdda-monaco-music-study.md](../../cdda-monaco-music-study.md).
It is a read-only study. Nothing here was built or run on a console.

The game programs are the owner's and stay private. They are not in the
repository. The scripts take each program's path as an argument and print
addresses only. `excerpt.sh` prints short disassembly excerpts on request,
and the study quotes one excerpt of four instructions.

## Inputs

| Input | Bytes | SHA-256 |
|---|---|---|
| Monaco Grand Prix (US, 17701N, library id 752) `1ST_READ.BIN` | 1,399,652 | `aeddd1f5f6ab7e4707d2608167d7a3a2afd70d7399d03d4085ba17516b36ea50` |
| its `IP.BIN` | | `27a41cbf6a070eee6c9b0ee9a4058b27b9943a52ddbc67e1af6660c406fabb94` |
| Monaco Grand Prix Racing Simulation 2 On-line (PAL, T-45006D50, library id 951) `1ST_READ.BIN` | 2,092,772 | `daa1baecf40a2358b79934a050615ec5601ef0c708c68f196d3749cb020e63ad` |
| its `IP.BIN` | | `8fc3debf7628adde5e05dfabfb43c9e60c2e8648634db97914e42157e2edf367` |
| `DATAB/SOUND/MANATEE.DRV` (the same bytes in both games) | 33,288 | `8631470a329d0675ff07e2b62ba67c030c628e37d2bbc5fb793e0e5f068e8385` |
| `docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/report-decoded.txt` (in the repository) | 54,210 | `8963b4cc60502b71d32c65b64f346782e782cb9516b729284a015b5d412199b9` |

Monaco US has no second executable. Its only other `.BIN` is
`REALHIST.BIN`, which holds circuit data.

The reader under test is 2169b7ca8619 (Test 105). Its recipe is in
`docs/evidence/cdda-bd-round/README.md`. No build directory for it was
present, so no link map was read.

## Scripts

All run with the host's Python in isolated mode. Run them from a directory
outside the game folders.

- `literals.py PROGRAM [BASE]`
  - Lists every PC-relative load whose literal names a TMU, ICR/IPR, SCI or
    DMA register, and every `ldc Rn,VBR`.
  - It does not decode `ldc.l @Rm+,VBR`. The study checked that form
    separately.
- `refs.py PROGRAM ADDRESS... [--base 8c010000]`
  - For each address, gives the program's initial word there (or "bss").
  - It also lists the literal words holding the address, the `mov.l` loads
    of those words, and any `bsr`/`bra` to it.
- `excerpt.sh PROGRAM START STOP`
  - A short disassembly with `sh4-linux-gnu-objdump`, for checking a quoted
    excerpt.
- `slots.py report-decoded.txt`
  - One block per slot: the raw CD rows the study uses, converted from
    hexadecimal, plus the decoded sentences for dry rings, re-reads,
    programmed reads, the longest heartbeat and the Test 104 timer line.

## Commands and outputs

`U` is the Monaco US program, `O` is the On-line program, and `R` is the
decoded report.

    python3 -I literals.py "$U" > literals-752.txt
    python3 -I literals.py "$O" > literals-951.txt
    python3 -I refs.py "$U" 8c0cb8a0 8c0cd730 8c12825c 8c13cb94 8c10ae48 8c0cd180 8c1150a4 8c127cec > refs-752.txt
    python3 -I refs.py "$O" 8c110020 8c10ce06 8c19efc0 8c1bec4c 8c10f4a0 > refs-951.txt
    python3 -I slots.py "$R" > slots-output.txt

What each output shows:
- `refs-752.txt`, Monaco US:
  - The set-up 8C0CB8A0 is loaded at seven sites, two of them in `main`
    (8C0C555E, 8C0C56A6).
  - `sbInitSystem` 8C0CD730 is loaded at 8C0CB798, in a function with no
    caller found, and at 8C0CB936, in the set-up.
  - `syHwInit` is loaded once, at 8C0CD77A inside `sbInitSystem`.
  - The heap initializer (the reader's hook) is loaded at 8C0CD79A.
  - The first-time flag 8C10AE48 starts at 1.
- `refs-951.txt`, On-line:
  - `sbInitSystem`, its caller, `syHwInit` and the installer are each loaded
    once.
  - The engine clock is called at 8C10CE32, before `sbInitSystem` at
    8C10CE3C.
- `literals-*.txt`: the timer, priority and serial register loads, and the
  VBR loads, for each program.
- `slots-output.txt`: the per-slot figures in the study's table.
