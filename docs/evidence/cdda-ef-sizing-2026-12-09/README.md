<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Groups E and F: the sizing study, 9 December 2026 (evidence)

For [`docs/cdda-ef-sizing-study.md`](../../cdda-ef-sizing-study.md). Host
study only: nothing here was built for a console, nothing here is a console
result, and no source file of K-UI or a reader was changed. The two trials
below are patched copies of K-UI's launch check, written to a scratch
folder and run on the computer.

The 426 startup programs are the owner's: the CD-audio bundle of 20
November, uploaded again on 5 December
(`../cd-audio-corpus-2026-11-20/reupload-2026-12-05.txt`), read in place in
the session's scratch folder. No program bytes are in this folder. The
outputs hold corpus ids, counts, flags, addresses, opcodes, versions and
hashes. The disassembly read for the study stays in scratch.

Baseline: K-UI `945f4e0a836c`'s launch check (round D-1), as
`../cdda-d1-round/d1_gates.c` runs it, with the CD music reader's stage end
`8ced3728` (the value of round A2's sweep, `../cdda-a2/sweep_a2.txt`). The
groups are sorted from `../cdda-d1-round/corpus-on.json` as the stops
study's `tally.py` does: A 114, B 25, C 45, D 32, E 147, F 63.

## Outputs

| File | SHA-256 | What it holds |
|---|---|---|
| `why.json` | `f8d62cf53d4065376e7388757546e7d4e730276fd95bc8cfd1a572881f129611` | Per program, from traced copies of K-UI's heap and SCI finders: the heap and SCI decisions (equal to `corpus-on.json` in 426 of 426), the source lines each refusal came from (`heap_trail`, `sci_trail`, `call_trail`; lines of `native_sdk_sci_family.inc` are numbered +10000), the allocator's addresses (`init`, `alloc`, `release`, `sentinel`, `slot`), the words that name the initializer (`refs`), and for each load of its slot (`sites`): the register, the JSR, the proof's result (`expr`), and where the argument window was refused (`fail_line`, `fail_op`, `fail_at` from the JSR) |
| `v2-trial.json` | `70fd752fb60c93977199336f0ce5681ba860acc7b5e790ea021369ac1acdf935` | Trial 1: `d1_gates` with the second allocator build added (`make_v2_trial.py`). Same fields as `corpus-on.json`'s gates. 59 rows differ from `corpus-on.json`, all in subset E1 |
| `lenient.json` | `b24bd2e8f49c9178adb1ce044daa9d38c122887f711479f280c4ff9a0c8c5eda` | Trial 2: `d1_gates` with a lenient start-up call model (`make_lenient_trial.py`), an upper bound. 6 rows differ, all in E3 |
| `after-call.json` | `953a7af6671a97a772c24e12422501b7beec34b3b1b24a990dd7b01e4a13e529` | Per program: every launch gate but the start-up call (`after_call.c`): allocators found, the release head, the driver with the layout rules, and the exit check (`exits`: -1 not run, 0 none, 1 guarded, 2 rules, 3 data-word proof) |
| `e4-calls.json` | `07bc937c6e53521b7f7328e88450dd93bdc4e44d81641e9adade8261328d5bf6` | Per program: each word naming the initializer, the start-up call proof run on it alone, and the pool each proved call gives (`e4_calls.c`) |
| `subsets.json` | `047ea21a866b6a6cf7b12c97a98b752f71f5eb50a50e6921fbb00b84dbcd8ae9` | The 210 programs of E and F by subset (E1 to E4, F0 to F3), as `sizing.py` sorts them |
| `tally.txt` | `145a8a348321cb9cf859b79424d668ae41026d2b72b19a0c747a218c22e29dd9` | `sizing.py`'s output: the subsets (1), trial 1 (2), the trial build's code against the reviewed contract (3), trial 2 (4), every gate but the call (5), E4's calls (6), E3 per slot load and by class (7), who names E2's initializer, allocate and release (8), F by library version (9), and every E and F program by subset (10) |

Inputs (as `tally.txt` lists them): `corpus-on.json` `7fa17f9f…`,
`../cdda-coverage-plan-2026-12-09/banners.json` `4890c1b0…`,
`../cd-audio-corpus-2026-11-20/games.json` `61b58177…`.

## Tools

All take paths as arguments and read the programs in place. Run the Python
with `-I` from the repository's root.

| File | What it does |
|---|---|
| `make_traced.py OUTDIR REPOSITORY` | Writes traced copies of `src/core/vmu_native_heap.c` and the SCI family finder: each failing return records its line. Decisions unchanged |
| `why_ef.c` | Harness on the traced copies: why the heap, its start-up call and the SCI family are refused, per program |
| `make_v2_trial.py OUTDIR REPOSITORY` | Trial 1. Patched copies of `vmu_native_heap.c` (a candidate for the second build, tried after the reviewed one), `vmu_native_resolution_cache.c` and `d1_gates.c` (the release head with `MOV R0,R5`). Its docstring lists each change |
| `make_lenient_trial.py OUTDIR REPOSITORY` | Trial 2. A patched `vmu_native_heap.c` whose start-up call model lets unknown values flow instead of refusing. Not a sound proof: an upper bound for any local model |
| `after_call.c` | Harness: every gate but the start-up call, on trial 1's scanner |
| `e4_calls.c` | Harness: the start-up call proof per slot word, on trial 1's scanner |
| `run.py HARNESS GAMES_JSON GAMES_DIR OUT.json [ARG...]` | Runs one harness over the 426 programs |
| `sizing.py REPOSITORY GAMES_DIR WORK` | The tally. Reads the outputs in WORK and, for a few byte-level counts, the programs. Prints counts, flags, addresses, opcodes, hashes, versions and ids only |
| `rerun.sh GAMES_DIR WORK` | All of the above in order, then the SHA-256 of each output |

## Running it again

    sh docs/evidence/cdda-ef-sizing-2026-12-09/rerun.sh <games dir> <empty scratch folder>

`<games dir>` is the bundle's `games/` folder (`<corpus id>/<boot file>`).
On 9 December it ran in about 100 seconds and printed the seven hashes
above, from a fresh folder.

## Limits

- Every number is from the computer, on the owner's programs. None is a
  console result.
- The trials are copies, not K-UI. Trial 1 relaxes the allocator metadata
  check for the second build (allocate at +0xE4); a production rule would
  carry its own layout value and code contract (study, E1).
- `sizing.py`'s section 7 "rough source pass" walks forward from the last
  RTS, JMP, BRA or JSR within 96 bytes before the slot load. It says where
  R4 and R5 come from in words ("program", "RAM", "stack", "earlier"). It is
  a reading aid, not a proof.
- Section 8's "module words" match any word whose value falls in the
  allocator's module. A data word can match by chance.
- The boot file is the only program read. Discs that load other programs
  are not followed.
