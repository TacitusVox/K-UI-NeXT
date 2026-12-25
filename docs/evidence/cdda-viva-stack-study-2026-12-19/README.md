<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Viva Rock Vegas stack study: scripts and outputs

19 December 2026 (CST). Evidence for
[docs/cdda-viva-stack-study.md](../../cdda-viva-stack-study.md). Host
analysis only. Nothing was built and nothing ran on a console.

Every game file was read in place with `python3 -I`. No game bytes are in
this folder. The outputs hold addresses, offsets, sizes, counts and corpus
folder names only.

## Inputs

| Input | Bytes | SHA-256 |
|---|---:|---|
| Viva `1ST_READ.BIN` (PAL, T-45003D50, V1.002; CRC-32 148A42B9) | 1,581,356 | `de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c` |
| Viva `IP.BIN` (header `T-45003D50V1.00220010919`) | 32,768 | `9bece8e45247c89cebdf23a217b5ba74cb668efd27a9b9d03c8f80a886616c5f` |
| `docs/evidence/cd-audio-corpus-2026-11-20/games.json` (repository file) | 560,215 | `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617` |
| The corpus's 426 boot files (one per `games.json` entry) | as `games.json` | as `games.json`; `corpus_frames.py` checks each, 0 differ |

The game files are the private corpus copy (`cdaudio-20nov/games/` in the
session's scratch area). Python 3.13. No disassembler is needed: `sh4.py`
decodes the SH-4 instructions itself.

## Scripts

| Script | What it does |
|---|---|
| `sh4.py` | SH-4 instruction decoder: branch kinds, targets, stack pointer changes |
| `stack_graph.py` | One function's stack offsets by data flow; its calls (direct, tail, indirect) with the stack offset at each |
| `whole.py` | Runs `stack_graph.py` from the entry and from every address-taken code word; writes `graph.json` |
| `vcalls.py` | Finds the GCC 2.x vtables and resolves virtual calls by slot; writes `vcalls.json` |
| `depth.py` | Stack depth over three call graphs (direct; + the GD driver read; + virtual by slot), cycles, the deepest chains, the open calls below the big frames and the page check |
| `ram_map.py` | Bootstrap 2's r15 and VBR literals, crt0's section table, the pool's RAM-end literal and its reader, and the program words that name each RAM region |
| `corpus_frames.py` | Counts fixed frames of 8 KiB or more in all 426 corpus programs (the rule of `../cdda-viva-stack-2026-12-19/frames.py`) |

Run from a scratch directory (`G` is Viva's folder, `E` this folder):

    python3 -I $E/whole.py $G/1ST_READ.BIN g
    python3 -I $E/vcalls.py $G/1ST_READ.BIN g/graph.json g/vcalls.json
    python3 -I $E/depth.py g/graph.json g/vcalls.json depth.txt
    python3 -I $E/ram_map.py $G/IP.BIN $G/1ST_READ.BIN ram_map.txt
    python3 -I $E/corpus_frames.py GAMES_DIR games.json corpus_frames.txt

`graph.json` (2.3 MB) and `vcalls.json` (0.55 MB) are not kept: they
rebuild in about 5 seconds. A second run from a fresh directory gave
byte-identical `graph.json`, `vcalls.json` and `depth.txt`.

## Outputs

| File | Contents |
|---|---|
| `run.txt` | What `whole.py` and `vcalls.py` print: 5,876 functions found, 4,302 clean, 5,241 address-taken code words; 101 vtables, 40 slots, 1,416 indirect call addresses (761 other, 710 virtual, counted per function) |
| `depth.txt` | Graphs A, B and C: cycles, the depth from the entry, the deepest paths, the 15 deepest subtrees, what lies below each big frame, the open calls below them, the page check and the interrupt dispatcher's frame |
| `ram_map.txt` | The words that set r15 and VBR, the section table, the pool computed with `0D000000` and with `0CFF0000`, and word counts per RAM region |
| `corpus_frames.txt` | Counts by band, then one line per corpus program with a frame of 8 KiB or more: folder name, boot file, largest frame, count, file offsets |

## Limits

- The call graph follows direct calls, the GD file system's driver read and
  virtual calls by slot. It does not follow other function pointers (761
  call records). Cycles are cut, not unrolled. So no depth here is an upper
  bound.
- A function is analysed only when its stack offsets agree on every path
  (clean). 1,574 of the 5,876 candidates are not clean: most are entries in
  the middle of other functions, landing pads or data.
- Slot resolution ignores the object's type. Graph C therefore holds a
  360-function cycle that is not a real recursion.
- `corpus_frames.py` sees only frames made by `sub Rm,r15` or `add Rm,r15`
  right after `sts.l pr,@-r15`, sized by the nearest load of Rm. It can miss
  frames and can misread a size. Its counts are not a stack depth.
