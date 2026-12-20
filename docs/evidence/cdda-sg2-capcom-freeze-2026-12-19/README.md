<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Star Gladiator 2's stop at the Capcom logo, read on the host

For [cdda-sg2-capcom-freeze-diagnosis.md](../../cdda-sg2-capcom-freeze-diagnosis.md),
20 December 2026 (CST). Host reads only. Nothing was built, and nothing
here ran on a console. The console files are the round's own
([console-2026-12-19/](../cdda-all-tests-19dec/console-2026-12-19/)).

No game data is stored here. The scripts read the owner's files in place
and print addresses, values, counts, hashes and short disassembly from the
plasma study's decoder (`../cdda-sg2-plasma-study/sh4.py`). Longer
listings used while reading stayed in the session's scratch folder.

## Inputs

| Input | Identity | Read by |
|---|---|---|
| Star Gladiator 2 (J, `T1204M` V1.002) `1ST_READ.BIN`, bundle row 1231 | 9,514,072 bytes, CRC-32 `3235BBF6`, SHA-256 `7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037` | `sg2_program.py`, `sg2_chains.py` |
| Star Gladiator 2 trial (J, `6107181`) `1ST_READ.BIN`, bundle row 1230 | 9,513,816 bytes, CRC-32 `780DCABA`, SHA-256 `21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f` | same |
| The two rows' `IP.BIN` | CRC-32 `C5587E93` (J), `0485E1DE` (trial); 32,768 bytes each | `sg2_program.py` (one word each) |
| The two rows' `startup-info.json` and `disc.gdi`, and row 677's `disc.gdi` (Looney Tunes, the GDI check's control) | in the owner's 20 November bundle | `sg2_program.py`, `sg2_known_dumps.py` |
| `data/known-dumps/tosec.db`, `redump.db` | SHA-256 `2d3501bef9b26dac…`, `1fa595c3c65b2af8…` | `sg2_known_dumps.py` |

## Files

| File | What it does |
|---|---|
| `sg2common.py` | Loads and checks the inputs by SHA-256; shared helpers. |
| `sg2_program.py` | The game code from the health screen to the screen after the logo: stack base, the health screen's frame limits, the mode-2 sub-screen table, the logo loader, the drive-ready wait, gdFsRead and its wait, gdFsClose and stop, the exec wrapper and the pages' PR, the disc layout. Output: `outputs/program.txt`. |
| `sg2_chains.py` | A recursive-descent call graph with the bytes pushed at every call site. Lists every call path from the main loop to the exec wrapper whose stack pointer equals each page's SP, and whether that path fits the page's CMD and REJECT 0. Output: `outputs/chains.txt`. |
| `sg2_known_dumps.py` | Rebuilds the owner's GDI text (its CRC-32 equals the console's GDICRC for both discs and for the Looney Tunes control) and compares the owner's track lengths with TOSEC and Redump. Output: `outputs/known-dumps.txt`. |
| `rerun.sh` | Reruns the three scripts and compares with `outputs/`. |
| `SHA256SUMS` | Hashes of every file above and of `outputs/`. |

## Rerun

From the repository root:

    B2_CORPUS=BUNDLE bash docs/evidence/cdda-sg2-capcom-freeze-2026-12-19/rerun.sh OUT

It printed "same as outputs/" on 20 December 2026.

## Limits

- The call graph follows direct calls, calls through registers loaded from
  literals, and the gdFs interface stubs. It does not follow calls through
  data the walk cannot resolve: the logo overlay at `8C020000` (not in the
  bundle), callbacks and interrupt handlers. A path it lists exists in the
  code; a path it misses may still exist.
- Frames are the bytes pushed along the decoded path to each call. Code that
  sets r15 from a register other than r14 is not modelled.
- An earlier scratch graph scanned every halfword as code and took a word in
  a literal pool (`8C89F78C`) for a call. The recursive-descent walk here
  decodes only reachable code; its results replace that graph's.
