<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the early SDK, pd 1.07 round 4 spec

The host evidence of
[cdda-early-sdk-pd107-round-4-spec.md](../../cdda-early-sdk-pd107-round-4-spec.md),
13 December 2026 (CST). Nothing here was built for the console or run on
one. No code in the repository was changed: every patch below is applied to
a scratch copy of the source.

No game bytes are kept here. The owner's programs are read in place. The
outputs hold addresses, counts, register values, K-UI's log lines and record
digests only. Two files hold one short code form: the 27 halfwords of
Godzilla's start-up wrapper, with the literal offsets masked
(`make_r4_proto.py`, `wrapscan.py`), as K-UI's source holds its own
fingerprints.

## Inputs

`inputs.txt`: the two programs (size, CRC-32 as `KUI/SURVEY/STREAM.TXT`
names a program, SHA-256, product and version), the reader whose word and
lease K-UI reads, and the source.

- **The programs:** the unpacked CD-audio bundle of 20 November (the folder
  with `library.json` and `games/`), as round 2's and round 3's harnesses
  read it. `B2_CORPUS` names that folder.
- **The source:** `98e7183e` (`git archive 98e7183e`), the accepted K-UI
  `98e7183e1f40` and reader `36dda6dc085a`. The branch head `8ee596d2` has
  the same source; only documents changed since.
- **The reader:** round 3's packaged copy,
  `../cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui`.
- **The harnesses reused:** round 3's `route426.sh` and `route426.c`
  (K-UI's launch check over the 426), round 3's step-0 model
  (`../cdda-early-sdk-pd107-round-3-step0/`), and the start-up model of the
  F-1 study (`../cdda-f1-study-2026-12-11/emu.c`) through round 3's
  generator.

## Files

| File | What it does | Output | Spec |
|---|---|---|---|
| `instrument.py` | Adds `TRACE` lines to K-UI's record builder, the pd 1.07 layout's root search and the call proof, in a scratch tree. With `-DSCRATCH_PD107_D2` the layout also tries D2's root: the what-if | (a tree) | 3.1 |
| `trace.sh` | Round 3's launch-check harness in that tree, on named programs | `outputs/trace-refusals.txt` | 3.1 |
| `census.py` | For named addresses: the image words that name each one and its PC-relative loads; for named ranges, the branches into them. Values printed only when they are RAM addresses | `outputs/census.txt` | 3.2, 3.4 |
| `wrapvals.py` | Where Godzilla's wrapper keeps its five words and its table | `outputs/wrapvals.txt` | 3.2 |
| `bodyrefs.py` | Other ways into Godzilla's wrapper or its slot: words naming any address in it, MOVA, word loads and branches reaching the slot (the tail rule's own tests) | `outputs/bodyrefs.txt` | 3.3 |
| `wrapscan.py` | Over the 426: which programs hold the wrapper form, and how many hold the tail shape alone | `outputs/wrapscan.txt` | 3.3 |
| `calls-run.sh`, `calls.py` | The start-up model to syMalloc 1.01's initializer, base and six seeds: R4, R5, PR, SP and their marks | `outputs/calls.txt` | 3.2, 3.4, 3.6 |
| `step0-run.sh`, `lows.py` | Round 3's step-0 model, with and without the 0x47000 lease, to 1.5 billion steps; a run of Monaco cut before its copy; the copy's registers | `outputs/model-runs.txt`, `outputs/lows.txt`, `outputs/copy-walk.txt` | 3.8 |
| `make_r4_proto.py` | The spec's two K-UI changes as patches on a scratch tree: the prototype. Not the build | (a tree) | 3.3, 3.5, 3.6 |
| `compare.py` | The launch check over the 426: the accepted source against the prototype | `outputs/route-proto.jsonl`, `outputs/route-compare.txt` | 5, check 4 |
| `parts.py` | The same per commit: each part alone, and both | `outputs/route-parts.txt` | 4 |
| `stage_replay.sh`, `stage_replay.c` | K-UI's records, from the prototype, replayed by the stage's replay compiled from the accepted source with the reader's switches | `outputs/stage-replay.txt` | 3.9 |

The prototype leaves out K-UI's new log line and the store term (spec 3.7).
So its launch check logs no wrapper line and stores Godzilla's record,
where the build will not.

## Running it again

From the repository root, with `B` the bundle's folder and `S` a scratch
folder outside the repository (the trees and raw model outputs hold
program-derived traces; only the files in `outputs/` belong here):

    E=docs/evidence/cdda-early-sdk-pd107-round-4-spec
    M=docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui
    export B2_CORPUS=$B
    mkdir -p $S/base && git archive 98e7183e | tar -x -C $S/base
    for t in i4 proto god mon; do cp -a $S/base $S/$t; done
    python3 -I $E/instrument.py $S/i4
    python3 -I $E/make_r4_proto.py $S/proto
    python3 -I $E/make_r4_proto.py $S/god godzilla
    python3 -I $E/make_r4_proto.py $S/mon monaco

1. Which check refuses each (3.1):
   `bash $E/trace.sh $S/i4 $M 502 753`, then
   `EXTRA_DEF=-DSCRATCH_PD107_D2 bash $E/trace.sh $S/i4 $M 753`.
2. The census (3.2, 3.4), with
   `G=$B/games/502-HDR-0004-GODZILLA-GENERATIONS/1ST_READ.BIN` and
   `N=$B/games/753-T17701M-MONACO-GRAND-PRIX-RACING-SIMULATION-2/1ST_READ.BIN`:
   `python3 -I $E/census.py $G 8c0355a0,8c03563c,8c0d1b74,8c0102d4 8c0355a0-8c0355d6`;
   `python3 -I $E/census.py $N 8c0f48d4,8c15e868,8c15e204`;
   `python3 -I $E/wrapvals.py $G`;
   `python3 -I $E/bodyrefs.py $G`.
3. The reach of the form: `python3 -I $E/wrapscan.py`.
4. The call under the model: `sh $E/calls-run.sh $B/games $S/calls`, then
   `python3 -I $E/calls.py $S/calls`. About a minute.
5. The memory check: `sh $E/step0-run.sh $B/games $S/step0`. About ten
   minutes; it prints `model-runs.txt`, then `lows.txt`, then the copy's
   register lines (`copy-walk.txt` holds them in words).
6. The launch check over the 426, each tree in turn:
   `bash docs/evidence/cdda-early-sdk-pd107-round-3/route426.sh $S/<tree> $M $S/<tree>.jsonl pd107`
   for `base`, `proto`, `god` and `mon` (about a minute each; the line
   "not a git repository" from a scratch tree is harmless). The base output
   equals round 3's `check4-route-new.jsonl` byte for byte. Then
   `python3 -I $E/compare.py $S/base.jsonl $S/proto.jsonl` and
   `python3 -I $E/parts.py $S/base.jsonl $S/god.jsonl $S/mon.jsonl $S/proto.jsonl`.
7. The stage's replay:
   `bash $E/stage_replay.sh $S/proto $S/base $M 502 583 753 868`.

## Results in short

- **Godzilla (502):** refused at the call proof. The slot's one load is
  followed by `JMP @R3`, not a `JSR`: a tail jump out of a wrapper.
- **Monaco Grand Prix Racing Simulation 2 (J, 753):** refused at the pd
  1.07 layout (its root is D2's form); with D2, the call proof still
  refuses (R4 and R5 are set outside the 48-byte window).
- **The call under the model:** in both, the base run and the six seeds
  agree, and none of R4, R5, PR or SP is marked.
- **The lease:** every request the model reaches gets the same address with
  and without it; at least 9.3 MB stays free with it.
- **The prototype over the 426:** exactly 502 and 753 change, both to
  READY; every other row is equal; READY goes from 180 to 182. Each part
  reaches only its own program.
- **The reader:** its stage's replay accepts both records unchanged.

## Not run here

The F-1 review's steps 2 to 5 on the model's memory (the spec's step 0),
any build, any reader comparison, the witness test, room, and any console
test.
