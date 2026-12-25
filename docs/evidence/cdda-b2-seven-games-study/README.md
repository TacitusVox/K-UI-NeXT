# Evidence: the seven B2 games study

Scripts and outputs behind
[`docs/cdda-b2-seven-games-study.md`](../../cdda-b2-seven-games-study.md).
Host work only; nothing ran on a console. The outputs hold addresses,
sizes, families, hashes and answers. The games' programs are private: they
are read in place and never copied. Nothing here changes `src/`.

## Inputs

- The source tree at `9e14ec08` (no `src` or `include` change since the
  installed K-UI `9697e21d4a05`).
- `B2_CORPUS`: the unpacked CD-audio corpus of 20 November 2026.
- `paths.tsv`: one line per program, `ID<TAB>PATH`. `all.tsv`: the same for
  all 426 (`corpus.py` in `../cdda-b2-study-2026-12-05`).

## Rerun

    bash build.sh TREE OUT paths.tsv
    OUT/layout_steps < paths.tsv              # outputs/layout-steps.txt
    OUT/admit 37ff < paths.tsv                # outputs/admit-today-37ff.txt (and 7ff)
    OUT/admit_trial 37ff < paths.tsv          # outputs/admit-trial-37ff.txt (and 7ff)
    OUT/exit_steps 37ff < paths.tsv           # outputs/exit-steps.txt
    WIRE_OUT=DIR OUT/records 37ff < paths.tsv # outputs/records.txt; DIR must exist and stays outside the repository
    WIRE_IN=DIR OUT/replay 37ff < paths.tsv   # its last seven lines
    OUT/admit 37ff brief < all.tsv; OUT/admit_trial 37ff brief < all.tsv   # diff: outputs/count-426.txt
    python3 -I spr_layout_model.py TREE/tests paths.tsv                    # outputs/spr-layout-model.txt
    B2_CORPUS=... REPO_TREE=... bash route.sh TREE MAKELOG MODULE OUT.jsonl ID...   # outputs/route.tsv

## Files

| File | What it is |
|---|---|
| `build.sh` | Builds every harness with the switches of K-UI's own make line |
| `layout_trace.py`, `layout_steps.c` | Which step of the layout proof refuses |
| `layout_rules.py` | The trial layout rules D14 and D15 and the South Park row D16, applied to a copy |
| `exit_trace.py`, `exit_steps.c` | Which step of the exit proof refuses |
| `exit_rules.py` | The trial exit rows (five programs, one named load each), applied to a copy |
| `admit.c` | K-UI's launch proof, step by step; `brief` prints the layout answer only |
| `rows.py`, `records.c` | The full launch record with a **placeholder** arena; encode and replay. From the B1 spec's `b1_records.c` |
| `spr_layout_model.py` | South Park Rally's own start-up run in `tests/sh4_mini.py` to find its two buffers. A model |
| `route.sh` | K-UI's launch check with the standalone field printed |
| `outputs/admission.txt` | The map round's admission check on K-UI `9697e21d4a05` |
| `outputs/function2.txt` | BIOS function 2 and `8C008100`, from the Deep Fighter fix A study |
| `outputs/memory-facts.txt`, `sci-family.tsv` | The B1 lease-home study's `memory_facts.py` and `sci_family.c` on the seven |
| `outputs/other-three.txt` | The three other programs that the trial layout rules admit |
| `outputs/slots.txt` | Tracks and slots, from the corpus record |

`SHA256SUMS` covers every other file in this folder.
