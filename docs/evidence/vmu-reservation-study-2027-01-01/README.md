<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: virtual VMU reservation study (1 January 2027)

For [the study](../../vmu-reservation-study.md). Host work only. No console
run. Nothing here is a delivered build, and no game bytes are recorded: the
tables hold titles, product numbers, sizes, hashes, counts and addresses.

## What was built

Four existing recipes of Main at `ca2ea46b1c4a`, unchanged, into a scratch
folder outside the repository, for their sizes only. Toolchain: the pinned
`sh-elf` GCC 15.2.0 and binutils 2.45.1 from `tools/fetch_deps.py`.

| Name here | Recipe | Output folder |
| --- | --- | --- |
| Standard reader with virtual VMU | `make -f Makefile.vmu-native-vmu-lite-paced BUILD=<scratch>/std-vmu-lite-paced` | `std-vmu-lite-paced` |
| Compact Background reader with virtual VMU | `make -f Makefile.vmu-native-background-compact BUILD=<scratch>/bg-compact` | `bg-compact` |
| CD music reader (virtual VMU compiled out) | `make -f Makefile.vmu-native-toy-suite-sci3-test BUILD=<scratch>/cdda-main` with the switches of `docs/evidence/cdda-edc-study-2026-12-05/switches.txt`, its EXTRA and E1B lines, and `TOY_EXIT_J=1 TOY_R3_ROWS=1 BUILD_ID=0c3dccf39d6a KUI_SCI3=1` (the 22 December recipe; the build script of the CD music run spec in the project files) | `cdda-main` |
| Windows CE helper for Armada, virtual VMU with CD music | `make -f Makefile.armada-cdda-vmu armada-cdda-vmu` (builds into the ignored `build/armada-ce-cdda-vmu/`) | `armada-ce-cdda-vmu` |

The tracked tree was clean after every build. The CD music module delivered
to the owner may differ from this rebuild by a few bytes; the study uses the
rebuild.

## Outputs

| File | What it is |
| --- | --- |
| `outputs/section-sizes.txt` | `sh-elf-size -A` of the four linked images, with the first 16 hex digits of each ELF's SHA-256 |
| `outputs/object-sizes.txt` | each link map's bytes by object file, then the largest input sections (`tools/mapsize.py`) |
| `outputs/std-worker-map.json`, `bg-worker-map.json`, `cdda-worker-map.json`, `ce-hook-map.json` | the same attribution, one row per input section |
| `outputs/run-time-split.txt` | the Standard worker's code split into what its run-time entries reach and what only the one-time arming entry reaches (`tools/reach.py`). Functions the arming code stores for later calls show as arming-only there; the study's table moves them back by hand |
| `outputs/programs.json` | one row per boot program: what it loads from the BIOS system area, the controller driver's busy test, jumps to the boot ROM, the ROM re-copy routine, debug (user break) registers (`tools/merge_programs.py`) |
| `outputs/maple-gate-idiom.json` | per regular program, the address of each busy test and its form (`tools/maple_gate_idiom.py`) |

## The program sweep

Input: the boot programs of the owner's startup bundles in the project files
(`US-startup-03..15.zip`, which is a run of Japanese discs, and
`Programs-03..08.zip`), extracted to a scratch folder with `tools/extract.py`
and read in place. **The bundles and the programs are private. None of them
is in this folder or in the repository.**

463 distinct programs: 400 regular ones and 63 Windows CE kernels. By area
code: J 420, E 28, U 14, JUE 1.

| Tool | Does |
| --- | --- |
| `tools/extract.py` | takes the boot program, `IP.BIN` and `startup-info.json` out of each bundle, into scratch |
| `tools/system_area_sweep.py` | for each program, every literal word that points into `8C000000` to `8C003FFF` and how the register that loads it is used; the debug unit's register addresses; the Maple register addresses; `VBR` loads |
| `tools/sites.py` | disassembles around such a load so that a reader can tell code from data. Its output holds game code and was read, not kept |
| `tools/maple_gate_idiom.py` | counts the busy test `mov.l @(R0,Rctx),Rb ; mov.l @(0x18,Rb),R0 ; tst #1,R0` |
| `tools/gate_context.py` | tallies the instruction forms just before and after each busy test. Output read, not kept |
| `tools/rom_exit_and_recopy.py` | counts code that jumps to the boot ROM's start, and finds the routine that copies 12 KiB of the ROM over `8C001000` |
| `tools/merge_programs.py` | joins the above into `outputs/programs.json` |

Commands, with `C` the scratch corpus folder:

```
python3 -I tools/extract.py C <bundles...>
python3 -I tools/system_area_sweep.py C sweep.json
python3 -I tools/maple_gate_idiom.py C outputs/maple-gate-idiom.json
python3 -I tools/rom_exit_and_recopy.py C rom.json
python3 -I tools/merge_programs.py sweep.json outputs/maple-gate-idiom.json rom.json outputs/programs.json
python3 -I tools/mapsize.py <build>/native-worker.map --top 48 --json outputs/std-worker-map.json
python3 -I tools/reach.py outputs/std-worker-map.json <build> _kui_vmu_native_passive_arm --list
```

## Limits

- **Static counts, not console results.** A count of an instruction form
  says the form is there. It does not say what the game does with it.
- **The sweep is almost all Japanese discs.** The US and PAL regular
  programs are not in the project files as programs (`Library-startup-03.zip`
  holds 36 US Windows CE bundles only). The worldwide figures the study
  quotes come from the repository's own tables, which were made from all
  regions.
- **Code and data are told apart by reading.** The sweep finds words; the
  study's statements about which of them are code come from disassembly
  around each load, checked by hand for the cases named in the study.
- **Sizes are of Main's sources today**, rebuilt here. They are not the
  delivered modules' bytes.
- **No lean card module was built.** Its size in the study is the sum of
  measured parts of today's code plus an estimate for the new parts.
- **The BIOS ROM was not read.** Where the study says what the boot ROM
  holds or does, it is from the game programs' own code or from public
  knowledge, and it is marked.
