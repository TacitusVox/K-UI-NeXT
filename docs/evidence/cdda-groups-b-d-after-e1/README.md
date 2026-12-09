<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: groups B and D after rule E1 (host study, 9 December 2026)

The study: [docs/cdda-groups-b-d-after-e1-study.md](../../cdda-groups-b-d-after-e1-study.md).

Everything here is a host reading of the owner's 426 startup programs (the
CD-audio bundle of 20 November: `library.json` and `games/<id>/1ST_READ.BIN`),
read in place. No program bytes, no disassembly and no module bytes are kept
here. The outputs hold offsets, flags, counts, addresses, library metadata
and the programs' SHA-256 (`outputs/inventory.tsv`).

## Rerun

From the repository root, with `cc`, Python 3 and the tree's SH toolchain
(`.deps/sh-elf`, for the room estimates only):

    bash docs/evidence/cdda-groups-b-d-after-e1/build.sh SCRATCH/bd
    bash docs/evidence/cdda-groups-b-d-after-e1/run.sh SCRATCH/bd BUNDLE OUTPUTS

`build.sh` writes the prototype sources and every binary under its first
argument, never into the repository. `run.sh` runs 18 passes over the
426 programs (about 1 minute each on the study's machine) and writes the
outputs; its Python runs with `-I -B`, so nothing is cached beside the
scripts. The outputs in `outputs/` come from one such run of this
folder's scripts at source `0f1b986c8dd2`, whose `src/core` equals K-UI
`2ef39f4e2f3c`'s. `compare.txt` and `sizes.txt` were then written again
from that run's files, after `bd_compare.py` learned the gate-only
changes and the size filter learned the window function; the scripts
here produce them as they stand.

## Files

| File | What it is |
|---|---|
| `DEF.txt` | The K-UI build conditions the harnesses are compiled with (K-UI's record path: the exit rules, the data-word proof, the layout rules, the 2.01 scan) |
| `bd_gates2.c`, `stub.c` | Every gate of the CD music launch check on one program, the record, the reader's replay and encode of it, and the stage placement. Built from the production sources it is today's check |
| `make_bd_proto.py` | Writes scratch copies of the exit check, its header, the patch scanner and the layout proof with the study's candidate rules, each behind a rule bit or a switch. With none of them the copies decide as production does (`compare.txt`, first block) |
| `run_all.py` | Runs one harness over the 426 programs |
| `groups.py` | K-UI's groups from the gate rows (the stops study's sort) |
| `bd_compare.py` | One run against another, program by program: programs admitted, other record or group changes, and gate-only changes (a check passes, an earlier one still refuses; group and record stay) |
| `bd_exit_why.c`, `run_why.py`, `compact_why.py` | Why the production exit check refuses a program: the pairs, loaders, census loads and their owners, restart routines with the first witness condition that fails, firmware check bodies, and what refers into each hook window. Its fields `ordinary_any_exit` and `ordinary_fill` are always false (a harness slip; nothing below uses them) |
| `closure_hits.py` | Outside references into a compact loader's body (family 8's closure question) |
| `island_at.c` | Whether the literal island proof holds a halfword as data; `island_at_any` takes any alignment halfword |
| `pool_reads.py` | Which PC-relative loads read each halfword of a range (offsets and kinds only) |
| `entry_refs.py` | Who names a routine's entry (words and encoded branches) |
| `in_scope.py` | The study's 40 programs: groups before and after, and the input inventory |
| `size/shape.c`, `size/prearm.c` | Room estimates, compiled alone with the reader's compiler and flags |

## Outputs

| File | What it shows |
|---|---|
| `outputs/groups.txt` | Group counts: production, every study rule, the spec's set |
| `outputs/compare.txt` | Each prototype run against its base. The first block is the sanity check (no change of any kind) |
| `outputs/in-scope.tsv` | The 40 programs: groups, exit family, layout rule, data words. Its `audio tracks` column is the library's count, which includes the low-density area's track; the `tracks class` column and the study count the high-density area's tracks only (one fewer for each of the 40) |
| `outputs/inventory.tsv` | The 40 programs' product, version, size and full SHA-256 |
| `outputs/why-in-scope.json` | `bd_exit_why`'s answers for the 40, near-miss lists left out |
| `outputs/probes.txt` | The closure, island, pool and entry probes quoted in the study |
| `outputs/sizes.txt` | The room estimates. The build folder is shown as `<work>` |

## Variants (`build.sh`)

| Name | Switches | Run with bits |
|---|---|---|
| `prod` | production sources | 3f |
| `none` | none | 3f (sanity), 7f (g), bf (h), 13f (i), 23f (j), 3ff (all four) |
| `gclose` | `PROTO_G_CLOSURE` | 7f |
| `tight` | `PROTO_RESTART_TIGHT` | 3ff |
| `cen`, `cenff` | `PROTO_CENSUS_ISLANDS` (and `PROTO_ISLAND_FFFF`) | 3f, 3ff |
| `d3`, `d34` | `PROTO_D3` (and `PROTO_D4`) | 3f |
| `all` | census with 0xffff, D3, D4 | 3f, 3ff; 3ff with the stage end 1 KiB higher |
| `spec` | tight witness, census with 0xffff, D3, D4 | 1ff (g, h, i; no j) |

Bits: 0x3f are round 1's six rules (families 12 to 17); 0x40 g (family 18),
0x80 h (19), 0x100 i (20), 0x200 j (21). The family numbers are the study's
and the spec's; they are not in any build.

Layout rule values from the prototype's final pass are 0x80 plus flags:
8 when the raw buffers are not 4-aligned (D3), 4 when a repeated root
with the same raw buffers was folded (D4). So 136 is D3, 140 is D3 and
D4, and 132 is D4 alone. Production's D2 and D1 are 1 and 2.
