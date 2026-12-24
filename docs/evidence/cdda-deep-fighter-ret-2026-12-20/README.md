<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Deep Fighter's RET page (host only)

For [the diagnosis](../../cdda-deep-fighter-ret-diagnosis.md), written
19 December 2026, about 22:00 CST (20 December UTC).

- **Host only.** No source change. Nothing was built for delivery. Nothing
  was run on a console. The map module was rebuilt in a scratch worktree
  only to compare its bytes and read its symbols.
- **No game bytes.** The owner's programs and IP.BIN files were read in
  place, with `python3 -I`, `sh-elf-objdump` and the host model. The
  outputs hold addresses, hashes, counts, the IP header's text fields and
  four bytes of each boot record's track table.

## Inputs

The four startup programs (corpus folders under
`cdaudio-20nov/games/`, ids and hashes as in
[the B1 lease-home study](../cdda-b1-lease-home-study/README.md)):

| Corpus id | Disc | `1ST_READ.BIN` bytes | CRC-32 | `1ST_READ.BIN` SHA-256 | `IP.BIN` (32,768 bytes) SHA-256 |
|---|---|---:|---|---|---|
| 226 | Deep Fighter (E) T17704D 05 | 1,855,868 | `A0CB8AAD` | `6df88948f8a95e79c1d62be816bd68e7289588afd74309943f1d61731b5e6193` | `070e1e55704e13242d6aa330023210ee6267b4ad20d2f2c7e5263704c664e720` |
| 228 | Deep Fighter (E) T17704D 09 | 1,856,700 | `6244609A` | `36e8b89de0a01bbb27e24b333a4e2e23ff5cc3fdea43183d0e22d2f440529953` | `b60b4bcccc49323160af89c02f8fc06dd2ca6f2864d5bcf5f529acf28440c9e5` |
| 230 | Deep Fighter (E) T17704D 18 | 1,855,868 | `2C76F727` | `2081464dda70a3a1c28170bf82fdae9a0895e74bc528e7812dccce6ba6222641` | `3581e47772e440c3af2bc9deaee517c476ed04ab6f689b64911c66b2e714a9f1` |
| 232 | Deep Fighter (U) T17705N | 1,856,380 | `B30FAF5A` | `c97ac5a5b6d1c2eaff761cde9e7353b6e9f6d2853ec8660b6ea0f31c4dc647c3` | `659e1369f6a5e6322ba6c114f4b890e5c23b07243572fa49519f0e07b2f2026f` |

`find_sites.py` stops if a hash differs. `corpus_header_readers.py`
checks all 426 programs against the corpus record below (426 of 426
matched).

| Input | What | SHA-256 or commit |
|---|---|---|
| `../cdda-f1-study-2026-12-11/emu.c` | The F-1 study's SH-4 start-up model, unchanged; `patch_emu.py` adds opt-in options to a copy | `fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c` |
| `../cd-audio-corpus-2026-11-20/games.json` | The corpus record (ids, boot names, program sizes and hashes) | `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617` |
| `../cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui` | The map build the owner ran (payload CRC `1ECE2350`) | `1023d060f6e7de929b5aa74c97f84329c400a9fc12a66a2e3f611025a4d2b847` |
| `../../../resources/distribution/apps/games/retail-native-standalone.kui` | The repository's production standalone module, screen label `e5af01888606` | `0b657f029ae7e95a0747eeee3c86748d4c9072b5cf804ba2c13881f0adfa8ffb` |
| Commit `51494846b661` | The map build's source (`Makefile.native-standalone-ram-map-low`) | `51494846b661bc776be3aea15eeb65718a85995c` |
| Commit `5032d31d211d` | The source of the owner's installed standalone reader (per the combined round's `launch-timing.txt`; see `docs/cdda-b1-map-round.md`) | `5032d31d211d56389ed2c845f7a8663cf79aae63` |
| `../cdda-all-tests-19dec/console-2026-12-19/part-b/rows.txt`, `decode.txt` | The console page's rows and their decode | as committed |
| Toolchains | `sh-elf-gcc (GCC) 15.2.0` from `.deps`; host `gcc 13.3.0` | |

The owner's installed standalone bytes (`5032d31d211d`) are not in the
repository. They were not read.

## Files

| File | What it does |
|---|---|
| `rerun.sh` | Everything below, in order: `sh rerun.sh <games folder> <scratch dir>` |
| `patch_emu.py` | Writes `emu-df.c`: the F-1 model plus opt-in options (`EMU_HW`, `EMU_FN1_STOP`, `EMU_FN2_HEADER`, `EMU_START`, `EMU_SKIP`, `EMU_PAGES`, `EMU_HOT`, a log of every call through `8C0000E0`). Without them it runs as before. Each anchor must match once |
| `find_sites.py` | Finds, by pattern, in each program: main, the outer game routine, the start-up init, the disc identity check, the function 1 and 2 routines, the two header parses, the exit call in main, and the words and callers named in the diagnosis. Checks 226 against addresses read by hand. Models the header parse in Python on two memory states |
| `run_emu.py` | The model runs: the identity check alone (disc 1 and 2, K-UI's answer and the BIOS's), the start from the entry with three steps skipped (both answers), and 226's start with nothing skipped |
| `corpus_header_readers.py` | The 426 programs: which name `8C008100`, which have the SDK's current-header parse, and which use it from code |
| `hook_in_modules.py` | The menu hook's source and the stage's IP load at `5032d31d211d` and `51494846b661`; the hook's instruction bytes, the `RET` strings and the build labels in two standalone modules |
| `reader_check.sh`, `reader_ret_sites.py` | Rebuild the map module from its commit in a scratch worktree, compare it with the delivered bytes, and list which code in it can show `RET` and what its menu hook does for functions 1 and 2 |
| `outputs/` | What the scripts wrote (below) |

## Outputs

| File | Holds |
|---|---|
| `sites.txt`, `sites.json` | Per disc: the routines, the IP header's fields, what `8C008100` holds as K-UI leaves it, the parse model's results |
| `check-runs.txt` | 16 runs of the identity check alone |
| `start-runs.txt` | 8 runs from the entry, with the break hits, the calls through `8C0000E0`, and the 8 KiB pages written from `8C424000` up |
| `start-226-nothing-skipped.txt` | 226 from its entry with nothing skipped |
| `corpus-header-readers.txt` | The corpus count |
| `reader-modules.txt` | The source and module comparison |
| `reader-ret-sites.txt` | The rebuild check and the RET sites |

## The model's limits

The model is the F-1 study's (see its README): an SH-4 integer model whose
hardware reads, firmware answers and floating-point results are made-up,
marked values. Firmware calls return `r0 = 0` and do no work. A branch
on a marked value is counted; the outputs list them as "branches on a
modelled value". It has no interrupts, video, sound or GD drive.

What this study fixes or skips, and why:

- **Fixed reads** (`EMU_HW`): the PowerVR identity `A05F8000 = 17FD11DB`
  and revision `A05F8004 = 0x11` (Kamui loops at `8C19B028` in 226
  otherwise), and the clock `A0710000 = A0710004 = 0` (the start-up reads
  it until three reads agree).
- **Skipped** (`EMU_SKIP`), in the start runs: RenderWare's `RwEngineStart`
  (returns 1; in the model it fails after about 50 million steps, and main
  then exits by its init-failure path; see `start-226-nothing-skipped.txt`),
  the idle helper the identity check calls before each disc check (it
  jumps through a pointer the model never sets), and the skeleton end after
  the outer routine (it reaches an instruction the model does not know).
- **The two answers to function 2.** `kui`: `r0 = 0`, nothing written, as
  K-UI's resident answers. `bios`: `r0 = 0` after the first 7 sectors of
  the disc are copied to `8C008100` (here: the IP.BIN bytes the model
  loaded at `8C008000`), the contract that
  `docs/evidence/windows-ce-polling-review-2026-10-02.md` cites from
  Flycast's BIOS model. The parse reads only the first 0x4A bytes.

## Rerun

From the repository root, with the corpus at the scratchpad path used for
this study:

    S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad
    sh docs/evidence/cdda-deep-fighter-ret-2026-12-20/rerun.sh "$S/cdaudio-20nov/games" "$S/dfret"

It takes under a minute. It prints the SHA-256 of each output; they match
`SHA256SUMS`. `reader_check.sh` creates a detached worktree at
`<scratch dir>/wt` if none is there (remove it later with
`git worktree remove`).
