# Boot disc 5: visit 2's disc check once more

Programs `d13d6d010fee` replace `3f17d416677a`. Why: [visit 2, what came back](../../boot-disc-plan.md#visit-2-what-came-back-27-december-2026).

| | |
|---|---|
| ZIP | `KUI-Boot-Disc-5-Disc-Check-26DEC2026-2206-CST-d13d6d010fee.zip`, 2779947 bytes, SHA-256 `1b904a9257ffc3016f8a2f85b995c5944b516bce742b693ee5229c0e2f027b9d` |
| Disc program / Card tools | 977,936 / 1,121,864 bytes, the sizes of visit 2's |
| Changed | `src/bootdisc/disc_pack.c`, `disc_pack.h`, `main.c`: a drive in use is stopped before it is made ready again; the check readies it once |
| Not changed | K-UI, every reader (reader-inputs hash `ee4eeca2...`), what is written to a card |

**Checks, all on the PC**
- `tests/test_disc.c`, new case `launch-ready-cd-playing`: the drive code refuses a CD that says it is playing. That is the step 7 fault.
- `tests/test_boot5_drive.c`, new: three checks in a row on such a drive. It fails without the fix.
- `run_boot5_folder.sh`, `run_boot5_load.sh`, `run_boot5_ui.sh`, `run_boot5_files.sh`, `run_boot_v4.sh` for versions 4 and 5, both programs' link tests, and
  their hand-over tests with the K-UI-sized case.

**Not checked:** the job in `main.c` that strings the check together does not run in a PC test. No independent read was made of this small change.
**Console: passed,** 26 December 2026, 23:30. "Program copy 1/2/3: good" at 557, 531 and 571 KiB/s, "Program copies: all good. K-UI folder: none on this disc."
Step 2: "K-UI booted as it should have" (the owner). Next: [the CD image](../boot-disc-v5-image/README.md).
