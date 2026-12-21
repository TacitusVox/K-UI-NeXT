# SCI4 console test: delivery record (20 December 2026)

Package `KUI-SCI4-Test-VMU-On-20DEC2026-1410CST-90dc5a7618f5-0f22e1181db5.zip`,
12,190,314 bytes. Test K-UI `90dc5a7618f5` and two Standard modules, build
`0f22e1181db5`. All three launches run with Virtual VMU On. Console: not run yet.
Evidence: [evidence/sci4-test-kui/](evidence/sci4-test-kui/).

**Added 20 December, after the console run** [console]: no result about SCI4
yet. Dead or Alive 2 cannot run with Virtual VMU On on any driver: K-UI
refuses it before a reader starts, so launches 1 and 2 of the table below
could not run. Naming that game was this plan's mistake. Skies of Arcadia
went to a black screen on the SCI4 module, and the control on the same game
was asked for. The control got past Bootstrap and ran until a failure in the
opening FMV that the owner already knows on this reader (5:34 PM CST), so
SCI4 fails on Skies of Arcadia with Virtual VMU On where the control does not.
The record is
[evidence/sci4-off-spec/console-2026-12-20.md](evidence/sci4-off-spec/console-2026-12-20.md);
what follows from it is in [sci4-off-spec.md](sci4-off-spec.md) section 2.

## The launches changed from the spec [code; host]

`docs/sci4-spec.md` 13.3 had launches 1 and 2 with Virtual VMU Off. That was
wrong. With Virtual VMU Off, K-UI's Standard route loads
`KUI/apps/games/retail-physical.kui`, not `retail-boot.kui`
(`kui_native_standard_package`, `include/kui/native_standard_route.h`;
`src/apps/games_retail.c` L1365 at `8132389774cc`). That file is the ordinary
resident's reader (`Makefile.dc` target `retail-physical`), built with the
old SCI driver, and it is the reader that ran on the morning of 20 December
(`docs/evidence/sci4-spec/return-page-2026-12-20.md`, build `F8807CB16561`
with Virtual VMU Off). SCI4 is built into `Makefile.vmu-native-vmu-lite-paced`,
the reader K-UI loads as `retail-boot.kui` with Virtual VMU On. The test
modules also lack the physical capability K-UI asks for with Virtual VMU Off
([admission.txt](evidence/sci4-test-kui/admission.txt)).

The owner chose (card, 20 December, 2:14 PM CST): "VMU On now, Off reader
after". So:

| # | Module | K-UI | Game | Virtual VMU |
|---|---|---|---|---|
| 1 | Control (both switches off) | test K-UI `90dc5a7618f5` | Dead or Alive 2 | On |
| 2 | SCI4 | the same | Dead or Alive 2 | On |
| 3 | SCI4 | the same | Skies of Arcadia, save, power off, load | On |

- Launch 1 is the only control and the only baseline. The morning photo's
  COST16 1,104 belongs to the other reader and is not compared.
- SCI4 for the Virtual VMU Off reader comes next, as its own step.

## The test K-UI [host]

- **Source**: `90dc5a7618f508e9cccc19f46df994ecd3434df1` on
  `claude/sci4-test-kui`: this branch at `9036536e` merged into the
  regular-games line `claude/hopeful-franklin-iw92h9` at `2236bae7`, the
  line of the installed K-UI `8132389774cc`. The merge was clean. The
  reader-inputs digest of the merge is the line's own,
  `8d89cc28564594e9530e4f674d304f62b8a738dc93a6f999183b7f7735fe405c`, so no
  delivered module of any line changes.
- **Binding**: `NATIVE_STANDARD_MANIFEST` = the tracked
  `resources/updater-bindings/vga-standard.h`, byte for byte, plus two
  generated blocks: `KUI_NATIVE_STANDARD_TEST_*` (SCI4 module) and
  `KUI_NATIVE_STANDARD_TEST_CONTROL_*` (control), from
  `tools/native_standard_manifest.py` on the clean commit `0f22e118`
  ([vga-standard-sci4-test.h](evidence/sci4-test-kui/vga-standard-sci4-test.h)).
- **Build**: `docs/evidence/cdda-group-e-round-1/kui_build.sh` with build ID
  `90dc5a7618f5` and that header. `tests/test_sci2_gui_link.py` passes.
  `tools/stage_distribution.py --verify-gui` passes against a stage of the
  same tree. `runtime.kui` = `boot.kui`, 4,039,052 bytes, SHA-256
  `6e037ab0...7e05`, payload 4,038,988, CRC `E880AEF8`.
- **Against the installed K-UI's source**: `8132389774cc` built here at the
  same build ID with the tracked header. Of 281 K-UI objects only
  `native_vmu_standard.o` differs
  ([object-diff.txt](evidence/sci4-test-kui/object-diff.txt)). The line's
  34 later commits change reader sources only.
- **Admission on the packaged bytes**: the test header admits both modules
  at profile slot 123,296; the tracked header (installed K-UI) refuses both
  ([admission.txt](evidence/sci4-test-kui/admission.txt)). With the tracked
  header `native_vmu_standard.o`'s code and data are unchanged by commits
  `9b3485e6` and `9036536e`.

## What does not hold, said plainly

- **`tools/check_gui_lines.py` fails** on two lines,
  `claude/great-darwin-yjmgfi` (head `3f757bc2`) and
  `codex/gui-priority-fixes` (head `d19d914e`)
  ([check-gui-lines-merge.txt](evidence/sci4-test-kui/check-gui-lines-merge.txt)).
  Neither shares a commit with this repository's current history, whose
  root is `7423a8b9` (17 December): `git merge-base` finds none, so they
  cannot be merged. The installed `8132389774cc` fails the same check in the
  same way today. The other four lines pass. The owner was told before
  choosing. Whether those two entries leave the ledger is not decided here.
- **This environment's C library differs** from the one that built the
  delivered `8132389774cc`. Rebuilt here, that source gives other bytes:
  K-UI's own code and KOS differ only in addresses, while newlib's
  printf, scanf, strtod and maths routines differ in code
  ([rebuild-8132389774cc.txt](evidence/sci4-test-kui/rebuild-8132389774cc.txt)).
  The test K-UI carries this environment's newlib. Not measured on the
  console.
- Dead or Alive 2 on the Virtual VMU On reader has no record on this
  console before this test.

## Package inventory

[package-inventory.json](evidence/sci4-test-kui/package-inventory.json),
[package-SHA256SUMS.txt](evidence/sci4-test-kui/package-SHA256SUMS.txt),
[package-README.txt](evidence/sci4-test-kui/package-README.txt).

| Path in the ZIP | Build | Payload | CRC | SHA-256 |
|---|---|---:|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` | `90dc5a7618f5` | 4,038,988 | `E880AEF8` | `6e037ab0...7e05` |
| `1-CONTROL/KUI/apps/games/retail-boot.kui` | `0f22e1181db5` | 264,356 | `A1BE9484` | `0ac59989...823a` |
| `2-SCI4/KUI/apps/games/retail-boot.kui` | `0f22e1181db5` | 262,004 | `243C1F91` | `83784d5f...64d2` |
| `RESTORE-K-UI-8132389774cc/KUI/{boot,runtime}.kui` | `8132389774cc` | 4,038,888 | `798849CA` | `e8b9a06e...f34f2` |

No game data, saves, cards, banks, KUPs or settings.
