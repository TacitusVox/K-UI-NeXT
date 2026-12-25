<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Deep Fighter's GD STOP pages after fix A (host only)

For [the diagnosis](../../cdda-deep-fighter-gd-stop-diagnosis.md), written
20 December 2026, about 01:30 CST.

- **Host only.** No source change. Nothing was built. Nothing was run on a
  console. The console facts come from the owner's photos (transcribed in
  `../cdda-deep-fighter-fix-a-build/console-2026-12-19/pages.txt`) and
  the owner's `launch-timing.txt`.
- **No game bytes.** The owner's programs, `startup-info.json` and
  `disc.gdi` files were read in place with `python3 -I` and
  `sh-elf-objdump`. The outputs hold addresses, offsets, counts, file
  names from the discs' directories, and decoded instructions without
  their bytes. The read routine's search pattern is taken from 226 at run
  time; the scripts store no game bytes.

## Inputs

The four startup programs (corpus folders under `cdaudio-20nov/games/`,
the same files as the RET study):

| Corpus id | Disc | `1ST_READ.BIN` bytes | CRC-32 | `1ST_READ.BIN` SHA-256 | `startup-info.json` SHA-256 | `disc.gdi` SHA-256 |
|---|---|---:|---|---|---|---|
| 226 | Deep Fighter (E) T17704D 05 V1.002 | 1,855,868 | `A0CB8AAD` | `6df88948f8a95e79c1d62be816bd68e7289588afd74309943f1d61731b5e6193` | `3b3c3884363d35c1df1240908ed929d11de66bc699378acba62b7643ff170af6` | `214cc9a3a2a757b3e35611301f784a6e1556d976ba8bb028c0f83ca2d3863e8a` |
| 228 | Deep Fighter (E) T17704D 09 V1.002 (France) | 1,856,700 | `6244609A` | `36e8b89de0a01bbb27e24b333a4e2e23ff5cc3fdea43183d0e22d2f440529953` | `70873e80b8ab0c838009a3a8e1c3adcbb62503e336fd92ba44ea7d06ec9c5244` | `0ae9638352789f3a7513248198a8f715293e22751bd0d2ee303cce5eb7080497` |
| 230 | Deep Fighter (E) T17704D 18 V1.001 (Germany) | 1,855,868 | `2C76F727` | `2081464dda70a3a1c28170bf82fdae9a0895e74bc528e7812dccce6ba6222641` | `cdc3a584fc9fc73204c0a542a462bb105c6318dc74c2c79c3967dd44272561ab` | `855bc609682c8782959b3c407116e3f334142bf9edf1ee112e928566a0af4536` |
| 232 | Deep Fighter (U) T17705N V1.002 | 1,856,380 | `B30FAF5A` | `c97ac5a5b6d1c2eaff761cde9e7353b6e9f6d2853ec8660b6ea0f31c4dc647c3` | `3e6f85b9ab77c52096d0ca6e8f4826efc2996df6244fa5238c7a0232cc480f41` | `214cc9a3a2a757b3e35611301f784a6e1556d976ba8bb028c0f83ca2d3863e8a` |

Every script that reads a program or its files stops if a hash differs.
The corpus has no track data, only these startup files.

| Input | What | SHA-256 or commit |
|---|---|---|
| `../cdda-deep-fighter-fix-a-build/h4/on/resident-sci.bin` | The fix A resident (12,308 bytes at `8C004000`); its bytes occur once in the delivered module, at offset 60,576 | `9fd9844746bc024b1faffdacab0e5b1e6d54396895c3620dcb4a1e4361f3e8ac` |
| `../cdda-deep-fighter-fix-a-build/h4/on/resident-sci.map` | Its link map | `ebe47072982e1f140693decbd69263390fcc52db7fbf4039a91f75af554a41fc` |
| `../cdda-deep-fighter-fix-a-build/retail-native-standalone-2397bf1951ca.kui` | The delivered fix A reader (payload CRC `26862E0F`) | `194f92e692fec899bd108212910ffb62c97eea40921e9c9e028527cf3d8be54b` |
| `../cdda-all-tests-19dec/console-2026-12-19/late-2/launch-timing.txt` | The owner's launch records (59 to 65 here) | `5ba395fcf614839d26c40b41e9a66959532ce0cbf89201a8182d3d6d73015d11` |
| `../cdda-deep-fighter-fix-a-build/console-2026-12-19/pages.txt` | The four pages, transcribed | `38ec146e135ab1c3e6fb3df14d39dfaf9130d7d80a1b1864701fd6af89069158` |
| Commit `bcbd183b` | The C source the fix A build compiled unchanged (per `../cdda-deep-fighter-fix-a-build/h4/replay-tree.diff`) | `bcbd183be2f94b56ae257b0b2b3e0175cc39a9c2` |
| Commit `5032d31d211d` | Main's source for the installed physical collection, `retail-physical.kui` `5032d31d211d` (the Standard route) | `5032d31d211d56389ed2c845f7a8663cf79aae63` |
| Commit `e79da8cee44d` | The public commit that `../native-shared-f8807cb/delivery.json` records as equivalent to the source of `f8807cb`; the Standard route selected its standard native reader `F8807CB16561` for Star Gladiator 2. The `f8807cb` commit itself is not in this repository | `e79da8cee44d95cda518721df7a97a83965ee2c3` |
| Toolchain | `sh-elf-objdump` (GNU Binutils 2.45.1) from `.deps`; host Python 3 | |

## Files

| File | What it does |
|---|---|
| `rerun.sh` | Everything below, in order: `sh rerun.sh <games folder>`, then `sha256sum -c SHA256SUMS` |
| `launch_records.py` | Records 59 to 65 of the owner's `launch-timing.txt`: disc, state, reader, module path, build, CRC-32 and size |
| `resident_sites.py` | The fix A resident: link map symbols, strings, the page routine (found by its labels), every caller of it, and short windows of K-UI's code at the three GD STOP places and around the dispatch |
| `photo_lba_map.py` | Each page's LBA on each pressing: track, file, sector, track-file offset, card blocks and 128 KiB cluster; TEXTURE.PAK's place; the programs' sizes and byte differences; the pages' numbers searched as words in the programs |
| `game_read_routine.py` | The game's read routine in each program (pattern from 226 at `8C18F566`, literal displacements masked): its GD stub and function, what refers to it, and its decoded instructions |
| `game_hw_refs.py` | Literal loads of the SCI, SCIF, STBCR, port A, INTC and DMAC register addresses in each program, the DMA control values, and four short decoded excerpts from 226 |
| `source_refs.sh` | The source lines the diagnosis cites, with line numbers, from `bcbd183b`; the Standard route's request check and gap rule from `5032d31d211d` and `e79da8cee44d` |
| `outputs/` | What the scripts wrote |
| `SHA256SUMS` | The SHA-256 of this README, every script and every output |

## Outputs

| File | Holds |
|---|---|
| `outputs/launch-records.txt` | The run order and modules: E, F, G, U on `2397bf1951ca` (`0x26862E0F`); the CD music reader (`0xCBA66E0A`) "preparation failed" for E, F and G |
| `outputs/resident-sites.txt` | The four callers of the page routine `8C004450`: `RET` at `8C0058A4`, `GD STOP` at `8C00693C`, `8C006AFA` and `8C006B24`, with the condition each checks |
| `outputs/photo-lba-map.txt` | The mapping table of the diagnosis, the TEXTURE.PAK offsets, the cluster arithmetic and the program comparison |
| `outputs/game-read-routine.txt` | The routine in all four programs (`8C18F566`, `8C18F8A6`, `8C18F566`, `8C18DF46`), each calling the GD REQUEST stub with word 3 of the request set to 0 |
| `outputs/game-hw-refs.txt` | No SCI, SCIF, STBCR, port A control or channel 1 DMA register named as a literal address; one port A data read; channel 2 DMA set-up with DMAOR `0x8201`; one routine that zeroes ICR and IPRA to IPRC |
| `outputs/source-refs.txt` | The cited source lines |
