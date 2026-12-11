<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the serial route re-bind spec, 11 December 2026

This folder supports [../../cdda-sci-route-rebind-spec.md](../../cdda-sci-route-rebind-spec.md).
It is a read-only study. Nothing here was built, and nothing ran on a
console.

The game programs are the owner's and stay private. They are not in the
repository. Every script takes its inputs' paths as arguments. The scripts
print addresses, offsets and counts. `excerpts.txt` holds 89 instruction
lines in eight places of one program, with no raw bytes.

## Inputs

| Input | Bytes | SHA-256 |
|---|---|---|
| Monaco Grand Prix (US, 17701N, library id 752) `1ST_READ.BIN` | 1,399,652 | `aeddd1f5f6ab7e4707d2608167d7a3a2afd70d7399d03d4085ba17516b36ea50` |
| Monaco Grand Prix Racing Simulation 2 (PAL, 17701D, library id 950) `1ST_READ.BIN` | 1,399,876 | `24d693e6e943c4acbbd5fe3071171f8b2fd7ebd3431854ad346b6d5a53a23b5a` |
| The delivered CD music reader, `docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui` (in the repository) | 363,500 | `a53928f78c318180afb0e0f546433140217465f7c7aa0620e9464c938b35b8da` |
| `build/bd-c2/resident-sci.bin` (the low reader) | 15,868 | `a204e24ff2f2afbeaa92ef931562e56bd874c6bf0d1dcbe18033d608d7bfa86c` |
| `build/bd-c2/resident-legacy.bin` | 15,124 | `3dace638f30af1cca60838f369fbebfc303cdd60105f23f9f83c1a87e94dc240` |
| `build/bd-c2/native-ra-aux.bin` (the auxiliary's image) | 30,656 | `a7370da6472f8dab609399ea722cea1fe175ff795e198e678769f206cdaa5610` |
| `build/bd-c2/native-ra-aux.reloc` (its relocation record) | 2,672 | `9638bbd4a1d9fb3f63ff5e7d7738a91f479dc8c692a4187c769a36331cb45793` |
| `build/bd-c2/native-ra-aux.elf` | 315,848 | `11295debb8d5334c8508ebb20e5338c44e9816bbbac2ab0c3cd8c6a823e63cab` |
| `build/bd-c2/native-ra-aux.map` | 32,041 | `5f67cf388ba2d24076ddfeadacabc84a8369dff640bc76ebc0816e2d2bbb7ac1` |
| `build/bd-c2/native-worker.bin` | 51,840 | `eb12b04557e458932b202fb81028869a75537788560f6df7c561504a7849fb1e` |
| `build/bd-c2/native-worker.reloc` | 7,080 | `cc145173d7f109ad3c01674b2aa85342327965df559b6aca1e4655b4e0a13fb3` |
| `build/bd-c2/resident-sci.map` | 17,398 | `ba2ba12abff0164e50803ec863bf16a0d2dc7959607d579097761dc41a9f397c` |
| `build/bd-c2/stage.map` | 257,465 | `307850fa482aff103eb07d8e5ff48474b5e8d5258d3bcc6463c1dc769f33145c` |

About `build/bd-c2`:
- It is a build directory of this working copy. `build/` is ignored by
  Git, so these files are not in the repository.
- It was built on 9 December with the delivered reader's switch set
  (its `toy-suite-config` lists them) and the label `116aa23527c4`. Its
  module, `retail-toy-test-105.kui`, has SHA-256
  `5e7cf80d3ed3a9e1589bedbffc92ff52e8e3ea0aba3b02b387b714a44f2a9fdf`.
  It is not the delivered module.
- `parts-in-module.txt` shows which of its parts the delivered module
  carries. The auxiliary's image and record are the delivered ones byte
  for byte. Both low readers differ from the delivered ones in the label
  only. **The worker is not the delivered worker**: four instructions
  differ besides the label. So nothing here is read from that worker.
- A clean rebuild of the delivered recipe gives the same files to read:
  the recipe is in `docs/evidence/cdda-bd-round/build.sh`.

## Scripts

Run the scripts that read a game program with `python3 -I`, from a
directory outside the game folders.

- `same_routines.py PROGRAM_A PROGRAM_B RANGE... [--base 8c010000]`
  - For each range of program A, finds the same routine in program B and
    compares the two a 16-bit word at a time.
  - A differing word counts as "an address moved" when the 32-bit words
    around it are program addresses in both. Anything else is "other".
- `hwinit_table.py PROGRAM TABLE ARG_WORD ARG_WORD`
  - Counts the (address, value) pairs of the hardware initializer's
    register table and says where their addresses lie.
  - Prints the two words the initializer passes to the vector installer,
    as the file holds them.
- `excerpts.sh REPO PROGRAM_752`
  - The eight excerpts, A to H, by the Monaco music study's `excerpt.sh`
    (it needs `sh4-linux-gnu-objdump`).
- `parts_in_module.py MODULE OLD_LABEL NEW_LABEL PART...`
  - Finds every copy of each part in a reader module by its first 32
    bytes, and lists the runs of bytes that differ. A run inside the build
    label is counted as the label.
  - The spec's build checks use it to compare a new reader's parts with
    the delivered ones.
- `aux_room.py MODULE AUX_BIN AUX_RELOC AUX_MAP LOW_RESIDENT_BIN`
  - Where the auxiliary's image and record lie in the module, what follows
    the record, the auxiliary's sections, and the low reader's route
    descriptor.
- `hook_sites.py OBJDUMP AUX_ELF`
  - Where the linked auxiliary calls the low reader's `hook()` and
    `unhook()`, and the front page's functions.

The Monaco music study's `refs.py` is used as it is
(`../cdda-monaco-music-2026-12-11/refs.py`).

## Commands and outputs

From the repository root. `U` is the Monaco US program and `P` the PAL
17701D program. `E` is this folder, `M` is
`docs/evidence/cdda-monaco-music-2026-12-11`, `B` is `build/bd-c2`, and
`K` is `docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui`.

    python3 -I $E/same_routines.py "$U" "$P" 8c0c5540:8c0c56f0 8c0cb8a0:8c0cbae4 \
      8c0cd730:8c0cd7e8 8c0cd92a:8c0cd9a0 8c12825c:8c128334 8c13cb94:8c13cd34 \
      8c13cd34:8c13cd9c 8c13cd9c:8c13cee8 8c13cee8:8c13d06c 8c13d07c:8c13d140 \
      8c128088:8c128134 8c127aac:8c127ada 8c139978:8c139982 > same-routines-752-950.txt
    python3 -I $M/refs.py "$P" 8c0cb980 8c0cd810 8c12833c 8c13cc74 8c13d15c 8c10af30 8c115184 > refs-950.txt
    python3 -I $M/refs.py "$U" 8c13d07c 8c13cd9c 8c13cee8 > refs-752-default.txt
    python3 -I $M/refs.py "$U" 8c151cac 8c154fa8 8c127aac 8c139978 > refs-752-mode.txt
    python3 -I $M/refs.py "$P" 8c151d8c 8c155088 8c127b8c 8c139a58 > refs-950-mode.txt
    python3 -I $E/hwinit_table.py "$U" 8c151cb0 8c151cac 8c154fa8 > hwinit-table-752.txt
    sh $E/excerpts.sh "$(pwd)" "$U" > excerpts.txt
    python3 $E/parts_in_module.py $K 116aa23527c4 2169b7ca8619 $B/resident-sci.bin \
      $B/resident-legacy.bin $B/native-ra-aux.bin $B/native-ra-aux.reloc \
      $B/native-worker.bin $B/native-worker.reloc > parts-in-module.txt
    python3 $E/aux_room.py $K $B/native-ra-aux.bin $B/native-ra-aux.reloc \
      $B/native-ra-aux.map $B/resident-sci.bin > aux-room.txt
    python3 $E/hook_sites.py .deps/sh-elf/bin/sh-elf-objdump $B/native-ra-aux.elf > hook-sites.txt

Each command was run again from this folder's copies after they were
written, and gave the stored file.

One check ran on repository files only and wrote no file. Today's decoder
gives the kept decoded report of 11 December byte for byte (the spec's 5.2
asks that this stays so):

    python3 tools/toy_cdda_report.py docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/STREAM.TXT \
      | cmp - docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/report-decoded.txt

What each output shows:
- `same-routines-752-950.txt`: thirteen routines of the US program are in
  the PAL program 0xE0 higher. Every instruction word is the same. Only
  address literals moved. The routines: `main`, the set-up, `sbInitSystem`,
  the shutdown, `syHwInit`, the vector installer, its stubs, the plain and
  the nesting handler, the default handler, the chain's removal routine,
  the routine that sets the installer's two argument words, and its caller.
- `refs-950.txt`, the PAL program:
  - the set-up 8C0CB980 is loaded at seven sites, two of them in `main`
    (8C0C563E, 8C0C5786);
  - `syHwInit` 8C12833C and the installer 8C13CC74 are each loaded once;
  - the first-time flag 8C10AF30 starts at 1;
  - the heap initializer 8C115184 is loaded at 8C0CD87A.
- `refs-752-default.txt`: the default handler 8C13D07C has two literal
  words. One is loaded by the installer's fill (8C13CCF2), the other by the
  chain's removal routine (8C1280F0).
- `refs-752-mode.txt`, `refs-950-mode.txt`: the two words `syHwInit` passes
  to the installer are loaded at two places each: `syHwInit` itself and the
  one routine that writes them. That routine is loaded once, by a wrapper.
  The wrapper is loaded once, inside the set-up.
- `hwinit-table-752.txt`: `syHwInit`'s register table has 84 pairs, all in
  the system bus controller (A05F6800 to A05F7C80). None is a processor
  register. Both argument words are 0 in the file.
- `excerpts.txt`: see the spec's [section 1](../../cdda-sci-route-rebind-spec.md#1-the-finding).
- `parts-in-module.txt`: see "About `build/bd-c2`" above.
- `aux-room.txt`:
  - the image is 30,656 bytes at module offset 0x33E80, and the record
    follows it at once (2,672 bytes, 325 entries);
  - one entry lies in the front page, at offset 8;
  - 16 zero bytes follow the record, then the next part at an offset that
    is a multiple of 32;
  - the front page holds 0x5D8 bytes of its 0x1000;
  - the main code and its constants end at 8C4277A4, the image at
    8C4277C0, and the span's limit is 8C427900;
  - the low reader's descriptor is at 8C007DE8, with callback 8C0072E4.
- `hook-sites.txt`: the linked auxiliary calls `hook()` at four places and
  `unhook()` at one. The front page holds four functions.

## Not done here

- Nothing was built. No reader, K-UI or test ran.
- The corpus of 426 programs was not counted for programs that run the
  vector installer more than once. The spec says why
  ([3.3](../../cdda-sci-route-rebind-spec.md#33-every-title-on-the-route-and-no-count-of-the-426)).
- The PAL program was compared with the US one routine by routine. It was
  not read on its own beyond that and its references.
