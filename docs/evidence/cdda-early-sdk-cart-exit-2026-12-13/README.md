<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the "caught exit" page of the early SDK CART round

13 December 2026 (America/Chicago). Host reading only. The finding is in
[../../cdda-early-sdk-cart-exit-diagnosis.md](../../cdda-early-sdk-cart-exit-diagnosis.md).

Nothing here holds program bytes, disc data, boot record contents or
saves. Outputs hold addresses, counts, hashes, file kinds and a few
instruction names.

## What was read

| Input | Bytes | SHA-256 | In the repo? |
| --- | ---: | --- | --- |
| CART Flag to Flag (U, MK-51007) `1ST_READ.BIN` | 1,219,876 | `7a6ff44f0aec04b1ba302081be97642133dc45258912b302f2ee02e3bbfee881` | no, the owner's game file |
| Super Speed Racing (J, HDR-0013) `1ST_READ.BIN` | 1,219,236 | `bd56d6a2eb30fb718da4fbda5d3811e57d62ab9fa860307966e72362564d6262` | no |
| Wetrix+ (T8111N) `1ST_READ.BIN` | 1,475,872 | `231ee77a342d91a5d983d41d3de2ffde768bf4c14b288344cd9c71f4c66e7173` | no |
| CART startup record `startup-info.json` | 24,612 | `024722650fd2199c89a13c74e82b90876fa0e953a9002e1a71c704271834f451` | no |
| Super Speed Racing startup record | 24,619 | `0592f9ab5f8ff9043a78c3df073ae07553ec18964110215edd989d6105306110` | no |
| Wetrix+ startup record | 81,413 | `fd8ac12b1139eada2452d2fb274183de6b0655a732c95a95b34f8394e23abc2b` | no |
| Delivered reader `retail-native-cdda-8f3c7caca525.kui` | 366,372 | `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d` | yes, `../cdda-early-sdk-cart-round/` |
| Round 1 reader `retail-native-cdda-2e92c839c1aa.kui` | 366,120 | `2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865` | yes, `../cdda-early-sdk-round-1/` |
| The two pages, `pages.txt` | 1,646 | `6722f0056ee84f9f427aa0d4ae12b3eb7f080eebb748d7b98f9101d509be82a8` | yes, `../cdda-early-sdk-cart-round/console-2026-12-13/` |
| Low resident of the local build, `resident-sci.bin` | 15,868 | `6813659228b2bea109a39d01f2b8e8de80590acd5dea7010210919cec0a147c3` | no, build output |

The game files were read with `python3 -I` and the cross disassembler,
from scripts kept outside the game folders.

## The build used for symbols

No new build was made. An existing local build of source `8f3c7cac` by
the round's recipe (`../cdda-early-sdk-cart-round/build.sh new`) was used
for its link map and symbols. Its module's SHA-256 equals the delivered
module's (`8af84653…c49d`): PASS. The delivered module holds
`resident-sci.bin` whole at file offset `0x46420`
(`resident_compare.txt`). No build output is committed.

## Scripts and outputs

| Script | What it does | Output |
| --- | --- | --- |
| `gd_wrappers.py <program> [function ...]` | Finds the GD system-call wrappers and, for the functions named, their callers | `gd_wrappers.txt` (three programs, callers of functions 5, 6, 7) |
| `bios_vectors.py <program> ...` | Counts the uses of each BIOS vector cell | `bios_vectors.txt` |
| `ops_calls.py <program> <table>` | Lists the disc library's driver table and the call sites of each slot | `cart_driver_table.txt` (CART, table `8C11EAE0`) |
| `refs.py <program> <address> ...` | Lists every literal word, load and branch that names an address | `cart_refs.txt`, `ssr_refs.txt` |
| `read_builder.py <program> ...` | Finds the read command builder and the cache instruction each of its two routines loops over | `read_builder.txt` |
| `layout.py <startup record> ...` | Places every file of a disc record against its tracks | `layout.txt` |
| `dump_rows.py <pages.txt> <resident-sci.bin>` | Compares the pages' dump rows with the low resident and decodes CART's | `dump_rows.txt` |
| `resident_compare.py <resident-sci.bin> <module> ...` | Compares the low resident held in two delivered modules | `resident_compare.txt` |
| (symbol table of the local build, a few lines) | Addresses of the low resident routines named in the finding | `resident_symbols.txt` |

Run each as `python3 -I <script> <paths>`. The programs load at
`8C010000`.

## Limits of the scripts

- `ops_calls.py` names one command per slot. The read slot uses 16 or
  17. For slots 5 and 17 its scan runs on into the next routine, so it
  also prints that routine's command.
- `ops_calls.py` finds a call only in the form
  `mov.l @(12,rA),rB; mov.l @(disp,rB),rC; jsr @rC`. Slots 16 to 19 are
  reached with an indexed load, so it shows no call site for them. They
  were read by hand: slot 16 (function 2) is called from the request
  routines and slot 18 (command 36) from the library's server.
- `refs.py` sees literal words and PC-relative branches. A computed
  address would escape it. "No reference" means none of those forms.
- `layout.py` reads the startup record's file list, not the disc.

## What kind of evidence each part is

- Read from the games' own programs and disc records: the wrappers, the
  driver table, the reference checks, the read builder, the file layout.
- Read from K-UI's source and the delivered reader's bytes: the page's
  words, the three ways into the failure routine, the stop checks, the
  resident comparison.
- From the owner's console run: the two pages only.
- Not available: the disc images, any run of the games on the host, any
  console run made for this step.
