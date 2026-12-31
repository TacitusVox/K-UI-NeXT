# WinCE physical RAM checks for 4x4 Evolution and Taxi 2

These read-only checks cover the two specific Windows CE images identified in `layout.json`. Addresses below are hexadecimal. A page is 4 KiB. Counts refer to Dreamcast main RAM and exclude video RAM, sound RAM and host memory. No game binaries, RAM dumps or save data are included.

## Reading a snapshot

Run `python3 pages.py /private/captures/snap-01200.ram` with a 16 MiB raw, little-endian SH-4 main RAM image from a running CE session. More than one filename is accepted. The script checks the kernel, process table, memory layout and counter code before printing JSON. Unsupported builds, early boot or snapshots taken while changing the memory tables may fail validation. The script leaves the input unchanged.

- `free_pages` is the physical page count that CE reports as available. `used_or_held_pages` counts the rest of the CE-managed pool. This includes OS allocations, drivers, other processes and pages held back by CE. Whole-system RAM outside that pool is another category.
- `referenced_pages` counts nonzero bytes in the kernel's physical page reference table. `zero_ref_less_free` compares the two measurements. CE holds back ten pages in the images reviewed. An allocation in progress may also debit free pages before it updates every reference. Do not deduct ten pages a second time.
- `game_mapped_pages` counts distinct managed physical frames mapped in the game's process slot. It includes shared frames. `game_only_among_process_slots` excludes frames also mapped in another live process slot. These measures do not establish exclusive ownership, frequency of access, free space inside a heap, or a minimum working set. Kernel allocations may have no user mapping. Never add these fields to `used_or_held_pages`.
- `image_pages`, `ddhal_pages` and `taxi_arena_pages` are already included in `game_mapped_pages`. A missing game process or missing graphics allocation can make reported free RAM rise during a failed launch. Check these fields alongside screenshots and execution progress.
- `minimum_field` reads KData+364. It stayed zero in these tests. Use the minimum of recorded samples in the relevant interval. A sparse snapshot set can miss short lows.

## Counter verification

Both images expose COREDLL!GlobalMemoryStatus, ordinal 88, at ROM storage address 8C0394B4. Instructions at 8C0394D2 through 8C039504 read 5B10 and 5B2C for available and total pages, multiply by the page size at 5B04 and write the byte counts to the result structure at offsets C and 8. The kernel maps this shared user page onto KData. The alias is checked through the first block of the kernel slot in the software page directory at KData+A0. The pointer at 8C0174C8 identifies KData as 8C1B1800 in Evolution and 8C1C5800 in Taxi 2. The available, total and page size fields therefore lie at KData+310, +32C and +304.

The kernel initializes the physical page region and reference table at 8C028A14 through 8C028B0A. The descriptor reached via KData+320 describes one contiguous region. The page pool starts one page after ROMHDR.ulRAMFree. The last page below ROMHDR.ulRAMEnd holds the reference table, with one byte per managed page. Counting unreferenced pages independently checks the live availability counter.

The initialization path withholds ten pages at 8C028AB6 through 8C028AC0. The allocation path at 8C028FE0 through 8C029100 checks whether the request would leave the normal margin at KData+7214, measured at 30 pages. Slower paths include a 15-page threshold at KData+7228. A reading below 30 indicates possible allocation pressure. It alone does not prove failure. A large single request can also fail even when some pages remain free.

For mappings, KData+300 points to 32 process records of 9C bytes each. Each process has a 32 MiB slot. The software directory indexes 512 blocks per slot and 16 page entries per block. Slot zero aliases the active process and is skipped. The script counts distinct managed physical frame addresses obtained from valid entries.

## Checking the two games

- **4x4 Evolution** maps 2,784 application section pages, including 2,434 pages of .data. Only 199,168 bytes of .data are stored on disc, while the virtual section spans 9,966,109 bytes. An EXE file's size does not indicate its main RAM footprint.
- **Taxi 2** maps 78 application section pages. At 13704 the game calls LocalAlloc with an 8 MiB request whose size comes from 56740. Start and end pointers at 5764C and 575F4 delimit the area. The script counts how many distinct physical pages actually back that range.
- Neither EXE's resolved COREDLL imports include GlobalMemoryStatus. Evolution has an unresolved COREDLL ordinal. This screen does not rule out allocation through a library or a separate adaptive path.

Both graphics drivers make a 256 KiB malloc request. DDHAL.DLL calls COREDLL ordinal 1041 at 1C57D72 in Evolution and 1C27D72 in Taxi 2. The allocation sequence is at identical ROM storage addresses 8C0E1D6C through 8C0E1D80. It stores the pointer at object+20 and computes the field at object+24 by adding 307D0 and aligning down to 32 bytes. A zero result paired with 307C0 and the expected object table is classified as `null_malloc`. An absent or uninitialized object is `not_observed`. `mapped` requires at least 64 distinct managed pages backing the buffer.

At frame 1200 the stock Evolution run had all 64 graphics pages. Two trials with a 512 KiB lower CE ceiling showed `null_malloc` and 64 fewer mapped application pages. A trial with a 640 KiB reduction showed the same failure. The extra apparent headroom in those trials cannot be treated as unused space. A failed request does not, by itself, prove what caused a later exit.

## Evolution's startup overlap

At stock frame 600 the movie player and DC.EXE are both present. NK.EXE maps 301 managed pages and DCMOVIE maps 260, with 170 in common. Counting their union and removing every page also mapped by any other process gives 369 pages. By frame 720 DCMOVIE is gone. Those two slots account for just 66 pages outside the other processes, a reduction of 303 pages or 1,212 KiB. During this interval DC.EXE and the remaining slots grow by 165 pages, while references outside all process mappings grow by four. Net free RAM rises 134 pages or 536 KiB. The measured 303-page reduction includes kernel changes and should not be ascribed entirely to the movie player.

`movie_nk_only_pages` and `other_slots_union_pages` are disjoint. Together they equal `mapped_union_pages`. These snapshot comparisons help explain the temporary startup pressure. They do not measure every allocation between the snapshots.

## Rechecking the disc metadata

`layout.json` contains the results from the original discs. To regenerate it from private CHDs, put the K-UI repository's `tools` directory and the Quartz source kit's `qvu1` directory on PYTHONPATH. The tested K-UI revision was `5b96ac29cf6fa42bd85161de2177ce62fe5c680b`. The kit provides `chd_reader.py` and `scan_quartz.py` and needs its normal CHD reading dependencies. The repository provides `armada_ce_rom_audit.py` and `armada_pe_audio_audit.py`.

```sh
PYTHONPATH="/path/to/K-UI-NeXT/tools:/path/to/kit/qvu1" \
  python3 layout.py "/private/Evolution.chd" "/private/Taxi2.chd" > verified.json
```

The utility checks the boot and executable hashes, verifies selected instruction sequences and imports, and reports section sizes. It uses a temporary directory for local inspection of the two files from each disc.
