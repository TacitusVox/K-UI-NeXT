<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack step B, Quake III: what was run on the PC for the spec

For [the spec](../../pack-quake3-background-spec.md), 1 January 2027 (CST),
at `d3e82366`. PC results only; nothing here ran on a Dreamcast.

| File | What |
|---|---|
| `stub-prototype.S` | The stub of the spec's 3.4, 412 bytes as assembled. Not built into anything |
| `chain_check.py` | The check below |

`python3 -I chain_check.py <folder> [chain|moved|plain|rows|refuse]`. It
needs the owner's four program files, which are private and not in the
repository, and an SH assembler (`tools/make_pack_hook_stub.py` finds it).
`chain`, `moved` and `plain` take about 15 seconds each and can run at the
same time; the others take under a second.

It runs the delivered stand-alone New reader (`8ba142e721b5`), the owner's
`GINXFER.BIN`, and each program's own routine that installs its interrupt
table, in `tests/sh4_mini.py`.

| Part | Result |
|---|---|
| `chain` | **Pass.** The route is made at the launcher's first disc call, and again at the first one of the intro and of the game. The stub makes ten writes each time. After the copy the program in memory is the file, but for the exit word and, in the intro, 50 bytes of its context block. Leaving either ends on the reader's return page with r4 = 1 |
| `moved` | **Pass.** The same with the transfer file at `8CFD8800` |
| `plain` | **Pass.** Without the stub neither program gets a route, its table stays as it made it, and leaving calls the firmware with r4 = 3 |
| `rows` | **Pass.** 12 wrong rows. 10 give no route and leave the table untouched. A wrong `fpu` address still gives one, in both programs: their live table uses `normal`, which is right |
| `refuse` | **Pass.** 15 mismatches: the stub writes nothing. With a wrong exit offset it writes the reader's words and leaves the program alone |

Not modelled: caches, interrupts, the card, the disc, timing, and every
part of the three programs beyond the routines named.

Also run, outside this script: K-UI's production search
(`src/core/native_sdk_sci_family.c`) on the owner's three programs. It
returns 1, one match, for each, with the addresses of the spec's 3.3; for
the launcher `8C02480C`, `8C024898`, `8C024A00`, `8C0246DC`.
