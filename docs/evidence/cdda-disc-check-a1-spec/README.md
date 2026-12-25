# Evidence: the A1 spec (the disc check left to the CD music reader's resident)

For [cdda-disc-check-a1-spec.md](../../cdda-disc-check-a1-spec.md), 14
December 2026. Host only. Nothing was compiled for the Dreamcast, built,
packaged or run on a console. The programs were read in place with
`python3 -I` (and by the host program below), from the corpus folder that
round 3's step 0 used, outside the repository. Only ids, addresses, counts
and flags are kept.

| File | What it does |
|---|---|
| `recipes.sh` | Dry runs (`make -n -B`, nothing compiled) of round 3's CD music reader recipe, the CART lease reader's and the installed recipes whose modules open `vmu_native_passive_stage.inc` (the source inventory of 11 December, `build_steps`). Prints, for the stage, the worker and the low residents, the switches that decide whether exits are hooked and whether function 2 is answered |
| `outputs/recipes.txt` | Its output at `22df60af` |
| `entries.c` | Host program: the production exit discovery (`src/core/vmu_native_exit.c`, K-UI's "late" state of `tests/run_native_exit_rules.sh`) on one program, in K-UI's pass order; prints the record's family and entries, each entry's window and the R4 values its own code passes to the system vector |
| `reach.sh`, `reach.py` | Build `entries.c` under `/dev/shm`, run it on the 195 programs READY on round 3's CD music route (zero-tail rows at their reviewed prefix), and compare with the diagnosis's static count (`fn2-reach.jsonl`) |
| `outputs/reach.txt`, `outputs/reach.jsonl` | The counts of the spec's section 4, and per program the entries, which A1 drops and keeps, and the checks |

Commands, as run:

    DRY=/dev/shm/a1spec WT=<clean worktree at 22df60af> bash recipes.sh > outputs/recipes.txt
    B2_CORPUS=<corpus> bash reach.sh outputs

`reach.sh` was run twice after its last edit; both runs gave the same
`reach.txt`.

Whether the exit loop exists in the installed readers' own sources (not
only at this head) was read with `git show <commit>:src/loader/vmu_native_passive_stage.inc`
for the commits the source inventory names (`e79da8ce`, `116aa235`,
`ec04bb0b`): each holds the loop `readonly_patch_entry(native_exits.entries[i],...)`
once [code].

Limits:
- The dry runs read the recipes at this head. The installed dual, Standard
  and Smash modules were built at older commits; their switches there were
  not re-read.
- The R4 scan in `entries.c` reads only the entry's own code (up to 0x30
  bytes or the next recorded entry). It is a check on the records, not a
  proof of what the game calls.
- "Named" is the diagnosis's static scan: PC-relative loads, `bsr`/`bra`
  and aligned data words. A computed call is not seen.
