<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Virtual-On Oratorio Tangram (US and Japan): the evidence

For [docs/cdda-virtual-on-study.md](../../cdda-virtual-on-study.md). Host
checks and static reading only. The two programs are the owner's: they
are read in place and never copied. Nothing here holds program bytes or
disassembly.

| File | What it is |
|---|---|
| `run.sh` | Reruns everything into `outputs/` (81 seconds on 25 December, UTC) |
| `vo.py` | Reads the two programs from the corpus folder |
| `rows.py` | The two arena rows, each hash taken from the program itself |
| `vo_records.c`, `build.sh` | The launch record of each program, made with K-UI's own functions and switches in the order of round B1's spec, then encoded, decoded and replayed by the production codec |
| `island-half.patch` | The prototype of the two-pool proof the US exits need. Applied to copies, never to the checkout |
| `count_exits.c`, `build_count.sh` | Every exit pass on all 426 programs, before and after the prototype |
| `islands.py` | Which data pool refuses the US exits, and why |
| `match.py` | Finds the US routines the study read in the Japanese program |
| `names.py` | The fixed RAM addresses each program names |

    B2_CORPUS=<corpus folder> bash docs/evidence/cdda-odd-virtual-on/run.sh <scratch folder>

It needs the checkout's `.deps` link, for the switches in K-UI's own make
lines.

Results, at source `4bb02759`:

- `outputs/records.txt`: with a row, Japan makes a complete record with
  today's source and the rule pass. The US program makes none. With the
  prototype it does.
- `outputs/exits-426-moved.txt`: over 426 programs one line moves, the US
  program. The count asks the new pass wherever every present pass
  refuses, without a pin, in three forms: the submit window alone, the
  pool's three windows, and the exits alone. Three programs have no
  loadable extent for this harness and are printed as such.
- `outputs/islands-us.txt`: the one word that refuses the US exits, its
  pool, and the earlier pool that explains it.
- `outputs/us-in-japan.txt`: the routines compared have the same
  instructions in both programs.
- `outputs/fixed-addresses.txt`: `code` counts literal words that a load
  names. Words nothing loads are listed too; those are mostly chance.
  `ACC00000` is the graphics library's built-in default vertex buffer.
  The game's start-up replaces it with `8CF00000`.

A second reader reran `run.sh` on 25 December (UTC): every output came out
the same. The corrections are in the study.

The rows go in through the arena plan's test hook, so this is a model of
the build, not the build. The build repeats it with the real table.
