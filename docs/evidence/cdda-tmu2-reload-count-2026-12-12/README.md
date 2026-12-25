<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: TMU2 reload count over the 426 programs

This folder supports
[../../cdda-tmu2-reload-count.md](../../cdda-tmu2-reload-count.md).
It is one host count, run on 11 December 2026 at 23:24 CST. Nothing was
built, no source file was changed, and nothing ran on a console.

| File | What it is |
|---|---|
| `tmu2_count.py` | The count. Its docstring states the method |
| `tmu2-count.txt` | Its output: one line per program, then the counts and the lists of classes B, C, D and U. SHA-256 `cae671e7f909dfc97cd040daa6ef1524d544a69ffd2cd2bcc9698eb8836c4326` |

## Inputs

- The startup programs of the CD-audio bundle of 20 November 2026
  (the 426 `bundled` entries of its `library.json`, each the file its
  `boot_path` names). They are the owner's and stay outside the
  repository. The script checks each against `program_sha256` in
  `docs/evidence/cd-audio-corpus-2026-11-20/games.json`: all 426 match.
- `docs/evidence/cd-audio-corpus-2026-11-20/games.json`: region, product,
  title and audio tracks. A CD music disc has four or more high-density
  audio tracks, as in `docs/cdda-coverage-plan.md` (183 discs).

## Run

    python3 -I -B tmu2_count.py BUNDLE REPO/docs/evidence/cd-audio-corpus-2026-11-20/games.json > tmu2-count.txt

`BUNDLE` is the unpacked bundle (the folder holding `library.json` and
`games/`). It takes about 40 seconds. The script needs `numpy`.

## Reading a line

    C CD E  T40207D 50  MAGFORCE RACING  ref C reach C TCNT2-read[8C078918:L] TCOR2-write[8C078908:d] TSTR-start[8C0787FE:L] TSTR-unknown[-] indexed[-] chain word@8C062AA0>8C03958A>8C0171C6

- class, `CD` or `--`, region, product, title;
- the class under each liveness rule (`ref`: referenced; `reach`:
  reachable). When they differ the class is U;
- each access that decides it, at the instruction that touches the
  register: `L` reachable, `r` referenced only, `d` neither, `?`
  undecided;
  - `TCNT2-read`: a read of TCNT2;
  - `TCOR2-write`: a write of TCOR2;
  - `TSTR-start`: a TSTR byte write whose bit 2 is set;
  - `TSTR-unknown`: a TSTR write whose value the walk cannot see;
  - `indexed`: an `@(r0,Rn)` access through a TMU base (register unknown);
- `chain`: for the first reachable TCNT2 read, the root (a data word, or
  the entry) and then each referencing instruction down to its routine.

The output holds addresses, classes, counts, names and product codes
only. No game bytes.

## Method changes made during the count

- The first pass decoded halfwords inside literal pools as branches. In
  Jedi Power Battles (PAL) a pool word decoded as `bt/s` made the TCNT2
  read look live, while the same code in the US program came out dead.
  Branches read from a pool (a halfword a PC-relative `mov.l` or `mov.w`
  loads) are no longer references. That moved 18 programs: 9 from B
  to A, 6 from C to A, 2 from D to A and 1 from B to C.
- Reachability then still depended on how deep the search goes: a few
  programs have their timer routines referenced only from routines that
  nothing references. The count now takes the class under both rules
  and puts the program in U when they disagree (7 programs).
