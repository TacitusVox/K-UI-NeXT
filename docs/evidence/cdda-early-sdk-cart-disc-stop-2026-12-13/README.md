<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: which check stops CART's GD service

13 December 2026 (America/Chicago). Host reading only. The study is
[../../cdda-early-sdk-cart-disc-stop-study.md](../../cdda-early-sdk-cart-disc-stop-study.md);
the diagnostic build it names is
[../../cdda-early-sdk-cart-stop-page-spec.md](../../cdda-early-sdk-cart-stop-page-spec.md).
It continues
[../cdda-early-sdk-cart-exit-2026-12-13](../cdda-early-sdk-cart-exit-2026-12-13/README.md).

Nothing here holds program bytes, disc data or saves. Outputs hold
addresses, counts, hashes, offsets and short instruction quotes (a few
lines per site, mnemonics only, without the raw instruction bytes).

## What was read

| Input | Bytes | SHA-256 | In the repo? |
| --- | ---: | --- | --- |
| CART Flag to Flag (U, MK-51007) `1ST_READ.BIN` | 1,219,876 | `7a6ff44f0aec04b1ba302081be97642133dc45258912b302f2ee02e3bbfee881` | no, the owner's game file |
| Super Speed Racing (J, HDR-0013) `1ST_READ.BIN` | 1,219,236 | `bd56d6a2eb30fb718da4fbda5d3811e57d62ab9fa860307966e72362564d6262` | no |
| Wetrix+ (U, T8111N) `1ST_READ.BIN` | 1,475,872 | `231ee77a342d91a5d983d41d3de2ffde768bf4c14b288344cd9c71f4c66e7173` | no |
| Delivered reader `retail-native-cdda-8f3c7caca525.kui` | 366,372 | `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d` | yes, `../cdda-early-sdk-cart-round/` |
| Round 1 reader `retail-native-cdda-2e92c839c1aa.kui` | 366,120 | `2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865` | yes, `../cdda-early-sdk-round-1/` |
| Round 1 diagnostics and STREAM decode (for 36 against 16) | | | yes, `../cdda-early-sdk-round-1/console-2026-12-12/` |
| Local build `build/cart-new` of source `8f3c7cac` | | module `8af84653…c49d` | no, build output |

The game files were hashed and read with `python3 -I` and the cross
disassembler (`.deps/sh-elf/bin/sh-elf-objdump -b binary -m sh4 -EL
--adjust-vma=0x8C010000`), from scripts kept outside the game folders.
No disc image was available.

## The build used for symbols

No new build was made. The round's local build of source `8f3c7cac`
(`../cdda-early-sdk-cart-round/build.sh new`) gives the link maps, ELF
files and symbols. Its module equals the delivered module
(`8af84653…c49d`): PASS. Its part hashes:

| Part | SHA-256 |
| --- | --- |
| `resident-sci.bin` | `6813659228b2bea109a39d01f2b8e8de80590acd5dea7010210919cec0a147c3` |
| `resident-sci.elf` | `07c07931b8ba816a7fa35f102f20fc7e62413765e682b4ad26461d6b3b76ca2a` |
| `native-worker.bin` | `448184519802e426217000b1cf09028a9522f2a2dcef4e94451253aeff9e585d` |
| `native-worker.elf` | `f732ae88c9374e687e963e4d376cce282f3d01ed54007a4ecf48e7a93cc3e2b8` |
| `native-ra-aux.bin` | `c17ba6c82b5d3bec9828c57cf0f557e0eb9c4aece2ab8da5c65bc34e90fdc903` |
| `native-ra-aux.elf` | `dfcba8bcbe80c14bc37f6a74e32387c5d50f59a961990d9e47deb96783ee56ce` |
| `stage.bin` | `3ea488a214161ca9aa01fcec033389ee47a28b72652e2f49b7be82672be79269` |
| `stage.elf` | `29c39e9e867bbb4dd25c6ac82a131b5b4bb82aa6952bbd04e4b63d005e422d19` |

The brief gave `68136592…` for both resident files. That is the `.bin`
only; the `.elf` is `07c07931…`. The `.bin` is what the module holds.

## Scripts and outputs

Rerun everything with `bash run.sh <games folder> <build/cart-new> <repo>`.

| Script | What it does | Output |
| --- | --- | --- |
| `module_parts.py <build> <module> [<other> <label> <other label>]` | Where the module holds each build part whole; with the label swapped, whether another module holds the same part | `module_parts.txt` |
| `quotes.sh <build> <CART program>` | Short instruction quotes: the GD hook's stack, the two prologues, check A, the low failure's references; CART's status map, its server's slot-9 branch, its status request and version calls | `quotes.txt` |
| `hw_refs.py <program> [label]` | Literal words naming the on-chip registers the card bus uses (SCI, port A, standby, interrupt priorities, DMA), and how each load is used | `hw_refs.txt` (three programs; TMU and DMA channel 2 load lines left out, their counts kept) |
| `indexed_slots.py <program> <slot> ...` | Indexed calls into the disc library's driver table (`mov #slot*4,r0`, `mov.l @(r0,rB),rC`, `jsr @rC`) | `slots.txt` (CART, slots 16-19, library range) |
| `offsets_tail.c` | Offset probes appended to the resident's build form of `src/loader/retail_async.c`, compiled with `sh-elf-gcc -m4-single-only -ml -O0 -w -S` | `region_offsets.txt` |
| `room.sh <build> <repo>` | Worker, low resident and stage room from the link maps; the page's line budget | `room.txt` |

## Limits of the scripts

- `indexed_slots.py` does not check that the loaded register survives to
  the `jsr`. `slots.txt` marks the one false match (`8C08EBA0`: r3 is
  reloaded before the `jsr`). Matches outside the library range were
  dropped; some of those are other tables.
- `hw_refs.py` sees literal words only. A computed register address
  would escape it. A literal decoded as an instruction can give a false
  load (Super Speed Racing `8C069850`, "into r15", never used).
- `region_offsets.txt` uses the resident's flags. The worker views the
  region with its own flags; the spec asserts the same offsets in the
  worker's build.
- `quotes.sh` prints chosen lines, not whole routines. The reading of
  each routine was done by hand on the full disassembly, which is not
  kept.

## What kind of evidence each part is

- From the games' programs: the status map, the server's branches, the
  status request's pointers, the version call, the builders' parameter
  blocks, the register scan, the slot scan.
- From K-UI's source and the delivered reader's bytes: the stop chain,
  the three checks, the region layout, the room, the module identity.
- From earlier records and the owner's runs: the pages, the extents
  (36 is HDR-0092's T03; Wetrix+ has a total of 16), the boot CRC.
- Not available: the disc images, any run of the games on the host, any
  console run made for this step.
