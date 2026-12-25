<!-- SPDX-License-Identifier: GPL-3.0-only -->
# F-1: the start-up pool K-UI cannot prove, 11 December 2026 (evidence)

For [`docs/cdda-f1-pool-table.md`](../../cdda-f1-pool-table.md). Host study
only: nothing here was built for a console, nothing here is a console
result, and no source file of K-UI or a reader was changed. The prototype
below is patched copies of two K-UI source files, written to a scratch
folder and run on the computer.

The 426 startup programs are the owner's: the CD-audio bundle of 20
November, uploaded again on 5 December
(`../cd-audio-corpus-2026-11-20/reupload-2026-12-05.txt`), read in place in
the session's scratch folder. No program bytes are in this folder. The
outputs hold corpus ids, counts, flags, addresses, step counts, register
values, single opcodes that K-UI's proof stops at, and hashes. The
disassembly read for the study and the memory dumps the scripts make stay
in scratch.

Baseline:
- source `f0788416` (the working branch and Main);
- K-UI `1ea24df141e9` and CD music reader `2169b7ca8619`, both installed.
  The reader's packaged bytes are
  `../cdda-bd-round/retail-native-cdda-2169b7ca8619.kui`, SHA-256
  `a53928f78c318180afb0e0f546433140217465f7c7aa0620e9464c938b35b8da`;
- the reader's stage end `8ced3728` and K-UI's rule bits `1ff`, as round
  3's corpus run used them (`../cdda-bd-round/`).

Names used below:
- **the six**: round 1's rows, programs 571, 752, 950, 867, 871 and 792;
- **the eight candidates**: the six and the Suzuki Alstare pair (1284,
  1285), whose pool row is right but whose start order fails section 16;
- **the two controls**: 951 (Monaco Grand Prix Racing Simulation 2
  On-line) and 651 (The King of Fighters Dream Match 1999), which K-UI
  proves and the console plays with CD music On.

## What is here

A start-up model, the checks of the installed reader's stage on the
model's memory, the tables, and a prototype of round 1's change.

### The start-up model

`emu.c` runs a startup program from its entry on a small SH-4 model until
it first enters the allocator's initializer, and prints what the call
passes: R4 (the pool's start), R5 (its size), PR (the caller) and the stack
pointer. Its rules:

- **Marks.** A read of hardware returns a value with a mark. The mark
  follows the data, and a branch on a marked value is counted. `m4`, `m5`,
  `mpr` and `msp` say whether the four values carry a mark.
- **Firmware calls** are answered without doing their work. The bytes the
  flash calls would write for the caller are marked (`fw_marked_bytes`).
- **Floating point.** The registers carry bits and marks exactly through
  moves, in single and in pair mode. The model does no arithmetic: a result
  of arithmetic or of a conversion is marked. A compare of unmarked
  operands is exact; another compare gives a marked T.
- **Stores it cannot place.** A store through an address that depends on a
  marked value is written where the model's own value says, and counted
  (`marked_address_stores`, and `..._to_ram` for main RAM). `movca.l`
  stores. The store queues are modelled; their flushes are counted
  (`sq_flushes`, `sq_ram_flushes`).
- **Seeds.** With `EMU_SEED=n` every unknown is random instead: hardware
  reads, firmware answers and flash bytes, floating-point results and
  compares, and memory the program has not written.
- **Write ranges.** It records the range of writes into the reader's stage
  window `[0CE00000, 0CFF0000)` and into the low reader area
  `[0C004000, 0C008000)`, up to each entry and after the first.
- **No interrupt, timer, drive or memory-management unit.** A program that
  waits for one of them does not reach the call.

It was corrected twice during the study. The first version skipped
floating-point stores. The second did not store through `movca.l`, had no
store queues and left the flash calls' buffers unmarked. After each
correction all 426 were run again: no program's first call changed.

Options, all opt-in, to stderr or to a file; the normal output is the
same with or without them:

| Option | What it adds |
|---|---|
| `EMU_ORDER=1` | The first write into the low reader area, and each firmware call from then to the first entry |
| `EMU_ALLOC=allocate[,release]` | After the first entry: the entries to the allocator's two routines, with the sizes asked for |
| `EMU_DUMP=path` | At the first entry, the model's 16 MiB of RAM to a file, and VBR and SR. The file holds the program: scratch only |
| `EMU_WATCH=word[,word]` | The writes that touch each watched word, before the first entry and after it |
| `EMU_CALL=entry,r4[;...]` | With `EMU_DUMP`: at the first entry, call the program's function at `entry`, and dump the RAM again when it returns |

| File | What it holds |
|---|---|
| `model-base.jsonl` | The 426 programs, to the first entry and 20 million steps beyond (step limit 400 million). 354 reached the call |
| `model-seeds.jsonl` | 62 programs under seeds 1 to 6 (step limit 150 million): how many seeds reached the call and whether every result equals the base run's |
| `model-low21.jsonl` | The 21 programs of the study to one step past the first entry (step limit 20 million), for the write ranges |
| `model-low8-long.jsonl` | The eight candidates for 60 million steps: entries to the initializer and low-area writes after the first |
| `model-seedw.jsonl` | The eight candidates and the two controls under seeds 1 to 6: the call against the row (a control: against the base run), the write ranges before it, and the counts of what the model could not work out |
| `start-order.jsonl` | Every program: the stage's route admission on the model's memory at the call, and when the program writes its interrupt table |

Scripts that make them: `run_all.py` (the base and low runs), `seeds.py`,
`seedw.py`, `start_order.py` (with `route_at_call.c`).

### The stage on the model's memory

Production code of the installed reader's stage, compiled for the host
with that stage's defines (`proto/stage_defs_host.txt`) and run on the
model's memory at the start-up call:

| File | What it runs |
|---|---|
| `route_at_call.c` | The stage's SDK route admission (its phase 0xA), `src/core/native_sdk_sci_route.c` unchanged, on a dump of the model's RAM at the call |
| `lease_at_return.c` | The stage's lease transaction (its reports 4 to 6): the model makes the three calls into the game's own allocator that the stage makes, and the production checks run on the memory before and after each. 11 checks |
| `proto/stage_replay.c` with `STAGE_REPLAY_LIVE` | The stage's five comparisons of live code with K-UI's record before it patches (its reports 3 and 9) |

The stage's own SH code was not executed.

### The tables

`tables.txt` is the scripts' output in 19 sections. `rows.json` is the 21
programs with every field: the pool, the caller, the load and call, the
stack, the hash of the program's extent, the seeds, the start order, and
its `kind` (what it still needs; the kinds are defined at the top of
`rowsfile.py`).

| Section | Script | What it shows |
|---|---|---|
| 1 | `summ.py` | The model against K-UI's own proofs: of 241 proved calls it gives the same R4, R5 and PR in 236, and did not reach the call in 5 (step limit). None disagrees |
| 2 | `summ2.py` | The 185 programs K-UI does not prove, by the sizing study's subset, with the model's call and K-UI's pool refusals worked out from it |
| 3 | `stagew.py` | Programs that write the reader's stage window before the first call |
| 4 | `rowsfile.py` | The 21 rows |
| 5 | `zero_tail.py` | The six whose pool begins inside the file: zero bytes, then one end word |
| 6 | `callers.py` | The four programs with two calls: the function holding each, and what names it |
| 7 | `routine.py` | The second start-up routine against the reader's 26-instruction restart routine: how many positions differ |
| 8 | `callers2.py`, `loads.py` | Roadsters: the word that names the second routine, and the load of that word |
| 9 | `initw.py` | The eight candidates: the stage window's write range at the initializer's entry and at its return |
| 10 | `lowtab.py` | The low reader area before the first call (the 21), and after it for 60 million steps (the eight) |
| 11 | `seedtab.py` | The eight candidates and the two controls under seeds 1 to 6 |
| 12 | `lowall.py` | Every program whose start-up writes the low reader area before the first call |
| 13 | `order.py` | The three Monaco programs between that write and the call: firmware calls by vector |
| 14 | `entries.py` | The eight candidates: the static ways into the initializer that the program's bytes show. Each has one word that holds its address (the slot), one load of that word (the row's), and no branch to its entry |
| 15 | `alloc8.py`, `heap_entries.c` | The eight candidates: what they ask of their pool in the model's reach. They wait for hardware the model lacks before they ask for much, so this shows nothing of a game's pool use in play |
| 16 | `start_tab.py` | The start order: is the SDK interrupt table set up before the start-up call, and does the stage's route admission pass there. 312 programs pass; 33 have the table and are refused; 9 set the table up after the call. Against round 3's console results: 9 of 9 agree |
| 17 | `lease_tab.py` | The lease transaction and the live comparisons for the two controls and the eight candidates, and a control of the tools |
| 18 | `fptab.py`, `fpall.py` | What the model could not work out before the call: the two controls and the eight candidates, then counts over every program |
| 19 | `recount.py` | Reach: what K-UI's builder still lacks for each program without a record, once round 1's rows are in |

### The prototype (`proto/`)

`make_rows_proto.py` writes patched copies of `src/core/vmu_native_heap.c`,
`src/core/vmu_native_resolution_cache.c` and their two headers: a table of
the six rows (size, SHA-256, load, call, pool) inside the block that only
K-UI and host tests compile, one function that checks a row against the
program, and the builder's flag. Each patch names the text it expects and
stops if the source has moved on.

| File | What it does or holds |
|---|---|
| `build.sh OUT` | Builds five host programs: K-UI's launch check from the unpatched sources (`g3_prod`), from the patched sources with the flag not asked (`g3_rows_off`) and asked (`g3_rows`), K-UI's reader-admission check (`admits`), and the stage's side (`stage_replay`) |
| `rows_gates.c` | K-UI's launch check as round 3's harness runs it (`../cdda-bd-round/bd_gates3.c`), with the flag and the call record added to the output |
| `stage_replay.c` | The reader stage's checks on a record, from the unpatched sources with the installed stage's defines: the record's replay, the release head, the lease's placement, the stack rule, the tail-call test, the budget plan for the dispatch allocator, and the coherence check; with `STAGE_REPLAY_LIVE`, the live comparisons |
| `make_coherence_host.py` | Writes a host copy of the stage's coherence check whose five RAM reads go through the program image |
| `admits.c` | K-UI's `kui_native_reader_admits_sdk_proof` on a record and a packaged module |
| `check_rows.py` | Runs all of the above for the six, and the controls. Output: `rows-check.json` ("all ok: True") |
| `corpus_compare.py` | Compares the three corpus runs. Output: `corpus-compare.txt` |
| `corpus-rows-on.json` | The corpus run with the flag asked: 221 records |
| `admits.txt` | The six records and the control 951 against the installed reader's module bytes |

Results, all on the computer:
- **The corpus, three runs.** Unpatched against patched with the flag not
  asked: identical in 426 of 426. Flag not asked against asked: exactly
  six programs differ, the six rows, each from no record to a record.
  Records: 215, 215, 221. No record fails K-UI's replay or encode.
- **Each row.** With the flag asked, K-UI's record has the row's pool,
  load, call and return address; none of K-UI's three pool refusals
  applies; the stage's replay, release head, placement, stack rule and
  coherence check pass. The coherence check is skipped by driver family
  for five and runs in full, with budget plan 0, for NFL Blitz 2001.
- **Controls.** Monaco On-line (951, plays today): the same record with
  and without the prototype. A record replayed on another program:
  refused. One bit of a record changed: refused. A stack outside both
  windows: refused. The coherence check with the wrapper address moved by
  2: refused.
- **Admission.** K-UI's reader-admission check takes all six records for
  the installed reader as the combined reader.

## Running it again

    bash docs/evidence/cdda-f1-study-2026-12-11/rerun.sh <bundle> <empty scratch folder>
    bash docs/evidence/cdda-f1-study-2026-12-11/rerun.sh <bundle> <empty scratch folder> model

`<bundle>` is the unpacked bundle (the folder with `library.json` and
`games/`). Run it from the repository's root; it needs the host C compiler
only. Do not edit the script while it runs. It prints, for each stored
file, whether the fresh one is equal.

- Without `model` (about 2 minutes): the start order, the 21 rows, the
  prototype, the three corpus runs and `tables.txt`, from the stored model
  files.
- With `model` (about 5 minutes in all): the model's five files as well.
- On 11 December both forms printed "equal to the stored file" for every
  file, from fresh folders.
- The scratch folder holds dumps of programs while the script runs. Keep
  it out of the repository.

Every file's SHA-256 is in `SHA256SUMS`.

## Limits

- Every number is from the computer, on the owner's programs. None is a
  console result.
- The model is not a console. It has no drive, interrupts, timers or
  memory-management unit, does no floating-point arithmetic, and answers
  firmware calls without doing their work. A library that fills a buffer
  only after a good flash header does not fill it here: Monaco On-line's
  low-area range is `0C00736C`-`0C0073E0` in the model and
  `8C007338`-`8C007E8C` on the console (5 December, the hook put-back's
  line).
- A store through an address the model does not know is written where the
  model's own value says. Section 18 counts them.
- Six seeds vary the unknown inputs. They are not every input.
- The model was taken 60 million steps past start-up for the eight, and no
  further. What a game does in play is not in it.
- The stage's checks ran as host builds of its source on the model's
  memory. The stage's own SH code was not executed.
- The prototype is copies, not K-UI. K-UI's side beyond the builder (the
  switch, the stored record's key, the reads, the log line) is specified
  in the document and was not prototyped.
- Sections 6 to 8 read code shapes in the programs. When and whether the
  second start-up routines run was not traced.
- The boot file is the only program read. Discs that load other programs
  are not followed.
- No independent review of the study was run.
