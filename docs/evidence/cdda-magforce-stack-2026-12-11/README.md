<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the MagForce stack spec, 11 December 2026

This folder supports [../../cdda-magforce-stack-spec.md](../../cdda-magforce-stack-spec.md).
It is a read-only study. No reader was built, no source file was changed,
and nothing ran on a console.

The game programs are the owner's and stay private. They are not in the
repository. The scripts print addresses, literal values and counts. The
only program code named anywhere here is the 20-instruction routine at
the top of `program_facts.py` and `program_facts.txt`.

## Inputs

| Input | Bytes | SHA-256 |
|---|---|---|
| MagForce Racing (PAL, T40207D 50, library id 697) `1ST_READ.BIN`, CRC32 `A367AE01` | 537,376 | `afaae83a2631ee61fa0b157373d8094eeeb3f9dfe99fcf661edb7c325c6f3a0c` |
| MagForce Racing (US, T40208N, library id 698) `1ST_READ.BIN`, CRC32 `FF1143D5` | 535,880 | `8daa659f15e1ad90bee424211cefc47bb7e4eda710ab7b74a4ab8f590e391ea3` |
| 697 `IP.BIN` | 32,768 | `a2b35f6c1d33ec6ada90f029da95e90963bfb95626c01521a0d9a98c38b5de2c` |
| 698 `IP.BIN` | 32,768 | `36e4fa16ae188f2094976db6778c742f7ffbfb67faa7c86ab9c0d78e4b90c18e` |
| `docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl` (in the repository): the F-1 study's start-up model of the 426 programs | 503,401 | `5c75b56cdfecb029b3e12c64d575856e9508e0aa39d5c2209fe47dfdc387e0e4` |
| `docs/evidence/cdda-f1-study-2026-12-11/proto/corpus-rows-on.json` (in the repository): K-UI's production record code on the same 426 programs | 566,724 | `c6dd68b300ef2b501c132cd62a164a155950fc67c7ae06c79af33d9c82414f16` |
| The accepted CD music reader `f44a296bc308`: `docs/evidence/cdda-wait-all-round-1/retail-native-cdda-f44a296bc308.kui` (in the repository), the same bytes as `build/wait-all-new/retail-toy-test-105.kui` | 363,500 | `dc73195526d9288cf8ab27ca2866236447670cfeff89371db1632572466d60db` |
| `build/wait-all-new/resident-sci.elf` (the SCI low reader) | 183,036 | `b29ca55afaaf6b22f22b22adab37a65f027b8cd02c7749912dfc69cdd8a24e65` |
| `build/wait-all-new/resident-sci.bin` | 15,868 | `b8b0d113c4297d3d394d2184723786e5663a5be7fc194557d0e3eeab156cdda0` |
| `build/wait-all-new/resident-legacy.elf` (the other low reader) | 174,332 | `7bc347c8723d7d7487272aba8c2e136b6725ee90944aaf4377014852087b3291` |
| `build/wait-all-new/resident-legacy.bin` | 15,124 | `a414faf86aa0f07a771e182ac37d85d8d598355e700f4be49d6c4f5f7b2a6e37` |
| `build/wait-all-new/native-worker.bin` | 51,840 | `3c234b5a4b23b2a56e05389ade6160e60c2ab9e6c0ed44ab8a14c11f8d07651c` |
| `build/wait-all-new/native-ra-aux.bin` (the auxiliary's image) | 30,656 | `c17ba6c82b5d3bec9828c57cf0f557e0eb9c4aece2ab8da5c65bc34e90fdc903` |
| `build/wait-all-new/stage.elf` | 1,483,984 | `c1927359d44eea644a96611b8486d5306545ffaf817faba2a74be4f16bc0de52` |
| `build/wait-all-new/stage.bin` | 355,244 | `05a03d3a7e4533a0653e3129e6115cddf6a535b922f34eb9a4fbe5cb3a9cd79f` |
| `build/wait-all-new/toy-suite-config` (the recipe's switches) | 1,021 | `9a6c774a27538b166fa45f62aafce4e8240101ae15af41f50e8049134cbc08ef` |
| `build/new/resident-sci.bin` (the build before, `e6a7c70c3103`) | 15,868 | `88ef60a0f7ee212b862a9cb9c90ab60701321bed2ff8fc1b454c93a04de9fb26` |
| `build/new/resident-legacy.bin` (the same build) | 15,124 | `c13681659c81ea8ea2c9a411de111e7bc6ef4c930f83e2b1101a31ba37579683` |

About the two build folders:
- `build/` is ignored by Git, so those files are not in the repository.
- `build/wait-all-new` is the build of the accepted reader. Its module
  has the delivered SHA-256, and `literal_refs.txt` shows that both low
  readers, the worker's image and the auxiliary's image sit whole inside
  that module. So what is read from them is read from the accepted
  reader.
- `build/new` is the build of the reader before it. Its module,
  `retail-toy-test-105.kui`, is 363,532 bytes with SHA-256
  `3fc2e406729e292e3d7377002904cef95cba37b79441ea6ea218b4f9a02e6844`,
  the delivered `e6a7c70c3103`.
- A clean rebuild of the accepted recipe gives the same files: the
  recipe is `e6a7c70c3103`'s plus `TOY_CDDA_WAIT_ALL=1`
  ([delivery record](../../cdda-wait-all-round-1-delivery.md)).

Repository sources were read at commit `8e1d0b1e`. That commit also
holds earlier drafts of `program_facts.py` and `window_rule.py`. The
versions in this folder replace them.

## Scripts and what each shows

Run the script that reads a game program with `python3 -I`. Every script
stands outside the game folders and takes its inputs' paths as arguments.
`-B` keeps Python from writing a bytecode folder beside the scripts.

| Script | Output | What it shows |
|---|---|---|
| `program_facts.py BUNDLE` | `program_facts.txt` | Both MagForce programs, read in place. The stack-move routine, its one caller, the bytes pushed on the way, the heap call's arguments, and the stack pointer at that call. Every assertion in the script passed |
| `window_rule.py` | `window_rule.txt` | The design's rule as a reference model. Its edge cases, then a sweep of about 100,000 stack pointers for each of 12 cases. Result: an outcome differs from today's only for a stack pointer inside the game window, where today's outcome is the stop at the hook. PASS |
| `model_stacks.py MODEL ROWS REPO` | `model_stacks.txt` | Where each of the 426 programs has its stack at its first heap call, from the stored model. Which programs the design changes: 697 and 698, no other. For those two, the model's own record: the interrupt mask at the call, and no write to the low reader's area or to the stage's range. Last, the reader's ten reviewed exact-image rows from its three tables (eight second-heap-start rows, one fixed-call plan, one arena plan): MagForce's sizes are in none. Reads stored outputs only |
| `literal_refs.py BUILD EARLIER` | `literal_refs.txt` | The accepted reader's linked low heap hook: the two words its second stack check loads, the only two instructions that load them (every halfword of the reader read as code), that no word load (`mov.w`) and no `mova` reaches them, and that no word in any part of the reader names their addresses. Also the low readers' free bytes, and that both low readers differ from the build before in the label only |
| `hook_model.py BUILD` | `hook_model.txt` | The accepted reader's linked hook in the repository's SH model, at MagForce's stack. Part A: as linked, it refuses with fault 11. Parts B and C: with the two words holding MagForce's game window, it admits that stack and refuses outside. 378 model runs. PASS |

As run:

    python3 -I -B docs/evidence/cdda-magforce-stack-2026-12-11/program_facts.py BUNDLE
    python3 -B docs/evidence/cdda-magforce-stack-2026-12-11/window_rule.py
    python3 -I -B docs/evidence/cdda-magforce-stack-2026-12-11/model_stacks.py \
        docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl \
        docs/evidence/cdda-f1-study-2026-12-11/proto/corpus-rows-on.json "$(pwd)"
    python3 -B docs/evidence/cdda-magforce-stack-2026-12-11/literal_refs.py build/wait-all-new build/new
    python3 -B docs/evidence/cdda-magforce-stack-2026-12-11/hook_model.py build/wait-all-new

`BUNDLE` is the folder that holds `library.json` and `games/` (the
owner's CD-audio bundle of 20 November).

Also run, with no output file:

    python3 tools/check_gui_lines.py --installed-has 7b22fd20 --no-fetch

It printed `PASS the installed K-UI 70cec325e38a contains 7b22fd2000a9`.
`--no-fetch` means the lines were not fetched again from the remote.

## How to read the results

- **Original-backed host readings:** `program_facts.txt`. The two
  programs were read; neither ran, on a console or in a model.
- **Stored outputs:** `model_stacks.txt` reads the F-1 study's model and
  K-UI's corpus rows as they are stored. The model followed 354 of the
  426 programs to their first heap call. No new count over the 426
  programs was run for this spec.
- **Linked files of the accepted reader:** `literal_refs.txt`.
- **A model on the accepted reader's linked bytes:** `hook_model.txt`.
  Parts B and C set two data words in the model's copy of the hook, as
  the designed stage would set them in memory for one call. That is a
  model of the design. It is not a reader build and not mutation testing:
  no source or test was altered to see a check fail.
- **An authored model:** `window_rule.txt`. It is the rule written out.
  The implementer's host test must agree with it.

## Not run

- No reader build, no K-UI build, no console run.
- MagForce's own allocator through the stage's lease steps on the host
  (the spec lists it as an implementer's check).
- No mutation testing (the owner's rule).
