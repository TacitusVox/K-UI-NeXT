<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Looney Tunes Space Race (EU), round A: step 0 evidence

Run 19 December 2026 (CST), on the host only, for
[`../../cdda-looney-tunes-round-a-spec.md`](../../cdda-looney-tunes-round-a-spec.md).
**Nothing was built for delivery. No repository source file changed.
Nothing ran on a console.** The two proposed K-UI rules were tried on a
scratch copy of the tree (`scratch_patch.py`); that copy is not committed.

No private game data is stored here: addresses, sizes, counts, hashes and
the 16 header bytes at `IP.BIN` `0xF0` (all spaces). The private files were
read in place with `python3 -I`. Disassemblies stayed in the scratchpad.

## Inputs

| Input | Bytes | SHA-256 |
|---|---:|---|
| `SPACERACE.BIN` (CRC-32 `BDDED551`) | 2,217,196 | `9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10` |
| `1ST_READ.BIN` (launcher) | 108,344 | `b1948018c9df00e05816278f49a34480bb38e54c0da85354bf094bbe8090fbc7` |
| `FMV.BIN` | 497,980 | `9ce29059e1e1a1e94d6c7757e2319ee19fd8bc16d22182f32d6643a11efd9775` |
| `GINXFER.BIN` | 8,436 | `fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3` |
| `GINSU.INI` | 241 | `0b3c1a8ce13965876764b8c8630307e50780aea8a99d71f06784e95f8c2c6644` |
| `IP.BIN` (CRC-32 `E52F29A4`) | 32,768 | `e26862388defffd37e75ea5a992c843720392f1570fb55062f043c9dc9b62f14` |
| `disc.gdi` | 1,379 | `5915acf9dcc5c3a55f15dc8eaa7a51d99a1a476dbd6c05393c9169b3a3ed3845` |
| K-UI `3b9385f0698b` make log (not stored; names local paths) | 446,407 | `f4dae8f9b303b434a27d1e08877b539da308e3494410669e54829b4e101fe882` |
| Standard reader `78b9fec622e6` (`../cdda-r3-merge/`) | 380,096 | `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4` |
| Kit readers C, D, F, G, H, I, J, L, V | as in `outputs/reader-rebuild.txt` | the files in `../cdda-cl-batch1-port/`, `../cdda-cl-batch2-port/`, `../cdda-combined-19dec/` |
| The 20 November corpus, 426 ids | private | the combined round's id list |

Tree: worktree at `efabb32f`. Its `src`, `include`, `config`, `resources`
and Makefiles equal the installed K-UI `3b9385f0698b`'s.

## Files

| File | What it does |
|---|---|
| `scratch_patch.py` | Applies rule D13 (`KUI_NATIVE_HOOK_ENTRY_ROOT`) and widening E2 (`KUI_NATIVE_CRT_ZERO_BSS`) to a scratch tree. Both switches are absent by default |
| `make_log.py` | A copy of the K-UI make log with one or both switches added to the objects the spec's Makefile lines would give them |
| `ra_probe.c`, `build_probe.sh` | Prints the layout rule pass and the bare and rules exit checks on one program (addresses only) |
| `pp_compare.sh` | Preprocesses each changed file with each object's real switches (K-UI make log; standard reader build log), base and scratch, and compares the text |
| `rebuild_readers.sh` | Rebuilds every reader K-UI `3b9385f0698b` binds, by its recipe, in a given tree |
| `compare.py` | Compares SDK-check rows with the combined round's and counts results |
| `track_facts.py` | Q2 and Q6 facts from `SPACERACE.BIN`, `IP.BIN` and `disc.gdi` |
| `rerun.sh` | Reruns all of the above |

## Results

| Output | Result |
|---|---|
| `code-reads.txt` | Q1: the CD music reader compiles `KUI_NATIVE_CACHED_RESOLUTION` and replays K-UI's record; the rules' code is K-UI's only. Q2: the stage reads `IP.BIN` to `8C008000` and stops if its CRC-32 changed [code] |
| `pp-compare.txt` | With the switches absent, every changed file preprocesses to the same text as the base: 6 K-UI objects, 8 standard reader objects (stage and native worker) [count] |
| `reader-rebuild.txt` | All 12 bound readers rebuilt from the scratch tree: every SHA-256 equals the combined round's (`../cdda-combined-19dec/outputs/reader-builds.txt`) [count] |
| `reader-inputs.txt` | The reader-inputs fingerprint moves (`b09e5b5f…` → `10227a13…` on the scratch tree), because source files change. The build must record the new value [count] |
| `corpus-426.txt` | The 426 on the standard reader: base, scratch with switches off, D13 only, E2 only, both: all five byte-identical to `../cdda-combined-19dec/outputs/sdk/std-426.jsonl`. READY 203, UNSUPPORTED 156, POOL_OVERLAP 42, POOL_SMALL 15, READER_TOO_OLD 8, POOL_STAGE 2. The family 19/20 and layout-rule rows are listed [count] |
| `kits-compare.txt`, `kits/` | Each kit reader on its own rows with both switches: identical to the combined round's [count] |
| `lt-*.jsonl`, `lt-summary.txt` | The chain on `route_paths.sh`. Launcher and `FMV.BIN` READY, unchanged, in every variant. `SPACERACE.BIN` UNSUPPORTED in base, off, D13 only and E2 only; READY with both: record `9ab18b18b0cb7c445ba95507fc8c891d445e128268ae23710e03fb241dd034a7`, lines "exit rule family 19", "layout rule D13", "allocator syMalloc 2.01". Not stored: the repeat launch builds again (hit false) [count] |
| `probe.txt` | Rule D13 on `SPACERACE.BIN`: call `8C078BE0`, TX slot `8C078BEC`, RX slot `8C078BF0`, RX `8C1C4F48`, TX `8C1D0F68`. Exit rules: family 19, entries `8C1B5C3C 8C1B5C6C 8C011D98`, cleanup `8C1B7254`. Launcher and `FMV.BIN` unchanged [count] |
| `track-facts.txt` | Q2: `IP.BIN` bytes `F0..FF` are spaces; bootstrap 2 names nothing in `8C008000..8C0080FF` (12 literals, none there); the 3 that do sit in bootstrap 1. Q6: music ids 5..16 map to tracks 5, 6, 7, 13, 14, 10, 11, 12, 8, 9, 15, 16; the disc's tracks 4..16 are audio, 17 is data [count] |
| `scratch-diffstat.txt` | The scratch tree's change: 5 files, 90 lines |

## Rerun

    REPO=<clean tree at efabb32f> MAKE_LOG=<K-UI 3b9385f0698b make.log> \
    B2_CORPUS=<20 November corpus> LT=<folder with the Looney Tunes files> \
    IDS=<file with the 426 ids> bash rerun.sh <work dir>

About 15 minutes on four cores. It adds a detached worktree under the work
dir; remove it with `git worktree remove` afterwards.
