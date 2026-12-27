# Boot disc 5, visit 2: K-UI from the disc's folder

Programs `3f17d416677a`; the design and what was changed are in
[docs/boot-disc-plan.md](../../boot-disc-plan.md) 2.19.

| | |
|---|---|
| ZIP | `KUI-Boot-Disc-5-Visit-2-26DEC2026-2102-CST-3f17d416677a.zip`, 11323393 bytes, SHA-256 `507741736131c3cef479d81b8c03bca107cecd4467f96f043f6293d2e3573a66` |
| Disc program / Card tools | 977,936 / 1,121,864 bytes (visit 1: 912,128 for the disc program) |
| Folder in `disc-pack.bin` | 4 files, K-UI `bb1e4616e537`, from the Mortal Kombat Gold ZIP of 26 December |
| K-UI on the card | not changed by this ZIP |

**Checks, all on the PC:** `run_boot5_folder.sh` (FAT32 and exFAT, a power cut after every sector,
another install after each cut during the swap), `run_boot5_load.sh`, `run_boot5_ui.sh` (71 pages),
`run_boot5_files.sh`, `run_boot_v4.sh` for versions 4 and 5, both programs' link and hand-over tests
(with the K-UI-sized case), `test_rebuild_boot_v3.py` (also on a disc image with this folder),
`test_boot_measure.py`, `test_pack_boot_disc.py`. The reader-inputs hash is unchanged (`6bac5ccc...`): no reader changes.

**Console:** run on 26 December: steps 3, 4 and 6 passed, step 7 (check this disc) found a fault of ours ([result](../../boot-disc-plan.md#visit-2-what-came-back-27-december-2026)). Files: `package.py` makes the ZIP; `package-*` are its three text files.
