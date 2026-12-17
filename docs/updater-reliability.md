# Offline updater reliability trial

The changes on codex/updater-reliability start from Main d19d914e5537. The physical trial GUI has build ID 2e65bce239b3 and payload CRC32 A8EC73DC. The local build commit and public code commit 603bd8efc237 have the identical Git tree 2900c40bb5e0c000872a77b062d7bd5aea7cbd72. The physical runtime SHA-256 is 6de74807c0240510fe6d757e965e0b3a377c8be218fa9e3ec46ae11eff9898d8. The local and public commit IDs differ because GitHub recorded its own commit metadata. The binary retains the local build ID.

## What is confirmed

The GUI worker now receives the complete record produced by installation or restore. That record contains the actual software bank, which may differ from both the package ID and GUI build. Before reporting success, the worker reads both slots under the ordinary selection rules and compares sequence, selected bank, previous bank and manifest digest. It cannot use a synthesized recovery choice as proof that publication succeeded. A no-op physical selection can legitimately have no record. A mismatch or read error leaves the selection unconfirmed. Press X to refresh and review the active choice before proceeding.

A menu restart checks the bank the user saw against the image actually prepared by the loader. When the loader would silently pick an older bank or physical files, the menu retains the current GUI and displays recovery controls. A damaged unused slot does not invalidate a matching target. Ordinary cold CD boot still uses the physical installation directly. The B override and BIOS restart remain separate.

A partial package can replace a damaged installation in a different folder when every necessary input is verifiable. It must preserve the effective running installation's other software and omissions. A bad inherited member, unknown current installation or storage error still blocks unsafe reconstruction. A damaged installed reader is never silently replaced with the physical reader. Old banks and references are left in place. The alternate bank pool is bounded. Clearing space or servicing a damaged filesystem remains outside this repair operation.

Settings loads can use an older compatible slot. The settings writer now refuses to replace an intact, unsupported record if it is at least as new as the visible settings. This protects newer startup values and future versions with the existing 40-byte envelope. Existing settings formats are unchanged. Old GUIs already on a card still have the old writer.

## Host verification

- Run make test-updater with the pinned FatFs source. The production GUI worker tests cover 19 late record changes on each of FAT32 and exFAT across installation, Previous and physical restore. These include loss, CRC damage, different valid records and failed reads. The menu restart test exercises 15 scenarios including same-label GUIs in different banks.
- The paired partial repair tests cover 426 FAT32 and 162 exFAT write, sync and cancellation boundaries. A retry succeeded at 587 of 588 points. One exFAT interruption left a torn directory entry and FatFs returned FR_INT_ERR. The retry made no writes. The old selection, physical files and user-data fixtures survived. Do not bypass this refusal on an unreliable card.
- Run the system settings unit tests and tests/test_system_settings_images.py. The image suite covers 33 cases per filesystem, including unsupported records, ties, torn records, startup in Games and ordinary readback failures. The shell suite covers navigation, confirmation and restore controls.
- The physical GUI was compiled with KUI_SCI2_RIPPER=1 and tools/build_distribution_gui.sh --candidate, then checked with tools/runtime_package.py and tools/stage_distribution.py. All active lines in the build ledger were present. No game reader or CD boot program was changed.

## Console check pending

Use a backed-up working test card. Replace both physical GUI aliases together and cold boot. Check Diagnostics. Start from the physical installation, choose a local testing package under Settings → Updates and inspect before confirming. Use START then A. Reopen the same package and verify the running indication. Select another, use Y for Previous, then R for physical files. Confirm and restart after each choice. A cold CD reboot bypasses the saved selection. START then A in Updates resumes it.

Each GUI supplies its own updater. An old package can still start old code. Use rebuilt packages throughout the trial. Keep the card in place and powered during writes. Do not induce faults on hardware. Switches share saves and preferences. Software restore cannot undo a game save. Real card reliability, running memory, sound and gameplay have yet to be confirmed on hardware.
