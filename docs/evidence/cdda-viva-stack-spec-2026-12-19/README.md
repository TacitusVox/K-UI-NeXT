<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Viva Rock Vegas stack spec: probes and outputs

19 December 2026 (CST). Evidence for
[docs/cdda-viva-stack-spec.md](../../cdda-viva-stack-spec.md). Host
probes only. Nothing was built for delivery, no source file changed, and
nothing ran on a console.

Every game file was read in place with `python3 -I -B`. No game bytes are
in this folder. The outputs hold addresses, values that are addresses or
sizes, and counts.

## Inputs

| Input | Bytes | SHA-256 |
|---|---:|---|
| Viva `1ST_READ.BIN` (PAL, T-45003D50, V1.002; CRC-32 148A42B9) | 1,581,356 | `de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c` |
| Viva `IP.BIN` | 32,768 | `9bece8e45247c89cebdf23a217b5ba74cb668efd27a9b9d03c8f80a886616c5f` |
| `docs/evidence/cd-audio-corpus-2026-11-20/games.json` | 560,215 | `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617` |
| The corpus's 426 boot files | as `games.json` | as `games.json`; `others.py` checks each, 0 differ |
| `include/kui/native_top_stack.h` at `cb3441bc` | | `101f09f9f5db5c7e48cfec4251e945aae16122a6908d0d2e7dc5d8278a9a8d7d` |
| `include/kui/retail_loader_layout.h` at `cb3441bc` | | `64e72bcc45e397a813f93cb7710b04d9a72563c027d18d9c06e2573f9affe0bd` |
| `../cdda-viva-stack-study-2026-12-19/sh4.py` (decoder) | | `53b1dd944df70ced08bb27d8e7a8dc29ff3e7487c90a014f5b9846042daefcf6` |

V's build folder is the combined round's scratch build of trial reader V
(`eefb4ae97ab7`, built at `3b9385f0`; `retail-toy-test-105.kui` SHA-256
`adcbd5d0f806f8178cc81dbf9f7064665bfb1f944769b816c22068c3335915bb`).
Its linked ELF files:

| ELF | SHA-256 |
|---|---|
| `entry.elf` | `92f4cd3aef82d6410bca553c8e42eeb70c24adbe6185951b3dadff5b28211b82` |
| `stage.elf` | `42e9103ae50da01128fd0bdcbcf0f41c5b46a3664ec12ee0d5b25289528e6aa4` |
| `worker.elf` | `fe89cc4ff047d07e5426b059a659b92c4a0d034c0573620e2e676648a88e188d` |
| `native-worker.elf` | `44e85022b62c347bd6bb2afc2757d91d8b733c540156a8ae577f003fbfe4ad63` |
| `native-ra-aux.elf` | `bf884aaf7bba3ce33a1552bdee9165cf7a714b1c92ac3f7d421f3cb25bc3f6dc` |
| `resident-sci.elf` | `82eb399d7aefb0acdcfcf5db6d6491d72550259e622a959bb8fa9eddbc65e2d2` |
| `resident-legacy.elf` | `43565fd707754f1356b3d6c8d35f98982aef940df06eb3154d083f066156f1c6` |

Python 3.13; host gcc 13.3.

## Probes

| Probe | What it does |
|---|---|
| `windows.c` | Includes `kui/native_top_stack.h` and prints the IP and top stack windows; the pool end today and with the cut; the owner check, put-back window and stop page's stack read for sample stack pointers; whether chosen depths below `8D000000` stay in the top window; the relay's boot-stack test for both r15 values; guest admission of the GD parameter block |
| `boot2.py` | Bootstrap 2's r15 literal and its one reader; the instructions between the r15 write and the jump to the program; program words that name `8C00E000`–`8C00FFFF`; program loads of r15; the pool's RAM-end word, its one reader, and its distance from the three words replay checks and from the hashed initializer |
| `top_symbols.py` | Parses each ELF in a build folder and lists sections, symbols and literal words in `0CFF0000`–`0CFFFFFF` (any alias) |
| `others.py` | Counts corpus programs matching each key the change can use: size, CRC-32, size and CRC-32, SHA-256, product |

Rerun: `sh rerun.sh VIVA_DIR GAMES_DIR BUILD_DIR SCRATCH`. It compiles
`windows.c` into the scratch folder, runs the three Python probes and
compares each output with the copy here. The second run gave identical
output for all four files.

`python3 -I` ignores `PYTHON*` variables, so the script passes `-B`;
without it, importing the study's `sh4.py` leaves a `__pycache__`.

## Outputs

| File | Contents |
|---|---|
| `windows.txt` | Top window `0CFF0100`–`0D000000` (65,280 bytes). Owner check: 0 for every top stack pointer with today's pool end, 1 with the pool ending at `0CFF0000`. Depths 33,344, 35,852, 36,864 and 65,280 below `8D000000` stay in; 65,284 does not. Relay test: frame `8C00F3AC` admitted, frame `8CFFFFAC` refused. GD block at `8CFF8000` admitted |
| `boot2.txt` | The r15 word `8C00E0BC` (`8C00F400`) has 1 reader, which moves it to r15; 0 IP words name it; 0 of the 8 instructions up to the jump name r15; 0 program words name it. One other r15 load in the program (`8C0505C0`, to `8C00F3FC`) has 0 words and 0 branches naming it. The pool word `8C0B15FC` (`0D000000`) has 1 reader and 0 words naming it; one halfword changes (`0D00` to `0CFF`, file offset `0A15FE`); it is outside replay's three words and outside the hashed initializer |
| `top-symbols-V.txt` | V: 0 sections and 0 symbols in `0CFF0000`–`0CFFFFFF` over all seven ELF files. The words found there are range bounds, the relay stack top `8CFF0000` and the return path's initial stack `8CFFFF00` |
| `others.txt` | 426 programs; size 1,581,356: 1; CRC-32 148A42B9: 1; size and CRC-32: 1; SHA-256: 1; product T-45003D50: 1 |

## Limits

- `windows.c` uses the header's predicates and a copy of the relay's
  boot-stack test written from `src/loader/retail_stage.c`. It is not the
  linked stage code.
- `top_symbols.py` reads V, not V-prime. V-prime does not exist yet. The
  build reruns it against V-prime's folder.
- `boot2.py` follows straight-line code from the r15 write to the first
  jump. It does not prove that `8C0505C0` is never reached; it shows only
  that nothing names it.
- No call depth is measured here. The depth figures come from the study
  (`../cdda-viva-stack-study-2026-12-19/depth.txt`).
