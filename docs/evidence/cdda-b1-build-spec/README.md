<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music B1 build spec: the evidence

For [docs/cdda-b1-build-spec.md](../../cdda-b1-build-spec.md). Host checks
and static reading only. The six programs are the owner's: they are read
in place and never copied. Nothing here holds program bytes or
disassembly.

| File | What it is |
|---|---|
| `run.sh` | Reruns everything into `outputs/` (about 5 seconds) |
| `programs.py` | Sizes, hashes, header strings, and who calls an address |
| `rows.py` | The six arena rows, each hash taken from the program itself |
| `b1_records.c`, `build.sh` | The launch record of each program, made with K-UI's own functions and switches in the order the spec gives, then encoded, decoded and replayed by the production codec |
| `stage_switches.py` | The switches each stage object of the standard reader gets |
| `program-facts.md` | What the static reading found, by address |

    B2_CORPUS=<corpus folder> docs/evidence/cdda-b1-build-spec/run.sh <scratch folder>

Results, at source `9e14ec08`:

- `outputs/records.txt`: all six make a record that encodes and replays
  equal. Five pass today's exit check (family 7); Fire Pro Wrestling D
  passes the rule check only (family 13, layout rule 2). No buffer or
  driver address of any of the six lies in its arena.
- `outputs/hook-callers.txt`: each borrowed call has one caller, and no
  branch reaches its target.
- `outputs/stage-switches.txt`: the standard reader's stage already
  compiles the arena and game-window code.

The rows go in through the arena plan's test hook, so this is a model of
the build, not the build. The build repeats it with the real table.
