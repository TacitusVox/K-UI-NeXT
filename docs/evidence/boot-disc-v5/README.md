<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Boot disc version 5, step 1: the build and the visit 1 ZIP

25 December 2026 (CST). Step 1 of [the plan](../../boot-disc-plan.md) ("the new start").
**Checked on a PC only. Nothing here has run on a console. Nothing is burned.** Step 2 (K-UI on
the disc, the image, the burn) is not built and waits for the owner's word.

## What was built

Two programs from `config/boot5.mk`, at commit dd67953ed0af:

| Program | File in the ZIP | Bytes | SHA-256 |
|---|---|---|---|
| disc program (never writes) | `1-COPY/KUI/recovery.kui` | 912,128 | `d68ec1d119f0205b42021012ddcab45b4a359491d2e84c41e817f48a252dbcf3` |
| tools program (Card tools) | `1-COPY/KUI/tools.kui` | 1,047,284 | `aa893d9af9638a2459e415329ef0ce944006eb979468ede613a32de21ce24f7b` |
| test takeover file, header build `7e57dd67953e` | `1-COPY/KUI/bootdisc-test.kui` | 4,404,288 | `2785c0f170a88c919a82e2a596fa67b14f392095e870b0935acd41e9d44ee618` |
| version 4's Card tools, build f846ecf18e03 | `2-BACK/KUI/tools.kui` | 1,043,160 | `2d028f7a49805d8790c531024e14aa4fe47b885b850ab1ac1fc95607a16bc67e` |

The test takeover file is the disc program padded to 4.2 MiB by `tools/make_bootdisc_test.py`.

Commits, each one behaviour change:

| Commit | Change | Plan rows |
|---|---|---|
| 80f55eb7 | the two programs build from `src/bootdisc/` | 9 |
| 87ea44b3 | start and hand-over without clearing sound and video memory | 12 |
| b2ab4d88 | the hand-over copies the next program with the caches on | 8 |
| 9fef8b25 | a loader that reads each file once and takes up to 8 MiB | 8, 10 |
| 9c54f03d | on Auto, the card port is asked first | owner's answer 8 |
| e91ec9a5 | new screens; K-UI starts at once behind a bar | 4, 11 |
| 21c98b4e | a failed read starts the card again instead of stopping | 5 |
| 90f76644 | origin record and takeover | 7 |
| dd67953e | rehearsal page | test only |

## The ZIP

`KUI-Boot-Disc-5-Visit-1-25DEC2026-1609-CST-dd67953ed0af.zip`, 6,968,065 bytes, SHA-256
`f9fa61bc8e63bead122a0491673acec5cb87505ae968d4f2a4baf7d9da562f83`. Made by `package.py` in this
folder; its README, inventory and sums are kept here as `package-*`. Manual copy; no K-UI file,
no reader, no KUP. The K-UI recorded as installed is e842d183f6c4; the ZIP does not depend on it.

Visit 1 has one control (a normal start with today's disc) and no game. The steps are in the
README and in [the plan, 2.14](../../boot-disc-plan.md#214-console-visits).

## Checks, all on a PC

Run at dd67953e, or at its parent tree with the same sources where noted.

| Check | Result |
|---|---|
| `make -f config/boot5.mk boot5` | both programs build; link test and hand-over test pass for each |
| `tests/test_boot5_link.py` | disc program: no writing routine, one port record, one blank origin record with role 1, the library's hand-over referred to by `rehearse.o` alone. Tools program: the writers, role 2, no library hand-over |
| `tests/test_boot_exec.py --full` | both programs: the hand-over on a cache model, with the K-UI-sized case |
| `tests/run_boot5_load.sh` | 40 PASS lines on FAT32 and exFAT: the loader, the restart rule, the takeover file, the planted faults of the drill |
| `tests/run_sci2_boot.sh` | 26 card-port cases per format for the new programs; the old variants' 34 and 103 cases unchanged |
| `tests/run_boot_sd.sh` | pass |
| `tests/run_boot5_ui.sh` | 43 screens rendered, nothing outside the safe area; buttons and log rows |
| `tests/run_boot5_files.sh` | the built programs, the test takeover file, version 4's Card tools and K-UI e842d183f6c4 (4,112,636 bytes) and 9697e21d4a05 through the loader's checks: each taken in its own place and refused in every other |
| reader inputs | `config/distribution.json`'s reader-inputs hash unchanged after every commit |
| shared files | `boot_storage.c`, `boot_sd.c`, `sci2_session.c`, `boot_storage.h` are byte-identical to before once their `#if KUI_BOOT5` blocks are taken out; no other makefile sets `KUI_BOOT5` |

Version 4's Card tools carries no origin record, so the new disc program does not start it as its
tools ("wrong kind of program"); the ZIP replaces it for the visit.

## Not measured, not checked

See [the plan, 2.18](../../boot-disc-plan.md#218-step-1-as-built-25-december-2026). In short:
nothing has run on a console; the serial adapter's restart is checked through a double only; the
log hand-over and the rehearsal page's wiring run on the console only; version 4 starting the new
program through X rests on the packing tool's check and on the measuring program, which today's
disc started the same way through "Card tools" on 25 December.
