# GUI priority fixes

The seven fixes on `codex/gui-priority-fixes` start from Main `7df019a8c8ab`. Console confirmation is pending.

The delivered GUI shows `6dae1d88593d` in Diagnostics. It was built from local commit `6dae1d88593d810816f8539ed67712918bad131b`. The corresponding public commit is [`1505c2b24564`](https://github.com/TacitusVox/K-UI-NeXT/commit/1505c2b245643a3c40ff33a43e5ce1ce00e0f223). Both have the same Git tree, `4a74ac6df47396ab510da6219a623550858359ce`. Publishing the commits changed their identifiers. The existing ZIP retains its original build label.

## Changes and focused checks

| Review | Expected behavior |
| --- | --- |
| 01 | Return from Backups with a different target. The physical VMU browser refreshes the original slot and ignores stale replies. |
| 02 | After removing the last save on a page, the browser accepts the card's corrected page for that request and removes stale rows. Tested at 9 to 8, 17 to 16 and 1 to 0 saves. |
| 03 | A failed recursive delete reports confirmed files and folders removed, the failed entry and error detail. The existing refresh and Stop behavior remain in place. |
| 04 | Delete confirmation distinguishes a read-only folder from read-only items inside it. Cancel leaves attributes intact. |
| 06 | Y reviews a new repair copy. A starts it and B cancels. Each picker describes what Y does in the open folder. |
| 07 | Stopping standalone Verify says the dump is unchanged. Retry with Verify. Prefix, rip readback and export stops have separate messages. |
| 10 | System settings, Controls and Colors show save failure and retry guidance. Edits remain available, with video rollback preserved. |

## Manual copy

`KUI-GUI-Priority-15DEC2026-2319-CST-6dae1d88593d.zip` replaces only `KUI/boot.kui` and `KUI/runtime.kui` with identical bytes. Save both original files first. Keep every other file, reader, bank, selector and user setting. Cold boot with the CD and check Diagnostics for `6dae1d88593d`. Restart K-UI can select a saved bank. Roll back by restoring both previous files together.

- ZIP SHA-256 `9a6973dd633b8ae49b77b7e5a0e195571d0e6c8c19eed39089a006e7522a21f1`
- Each GUI SHA-256 `19e6eef8858ab2fe3bd50a0a88d8c3df7c0230893054a70d8ea10ec23567708f`, payload CRC32 `489ac26b`
- Payload 3,952,992 bytes. Memory span 8,327,140 bytes, 61,468 below the bootstrap limit. This span does not measure free heap.

## Host evidence

- Both shell configurations passed 80 checks each. File Manager passed 26 FAT32 and exFAT image cases. VMU backups passed 44 cases. Tests used disposable images.
- Stopped standalone Verify on raw and CSO fixtures made zero volume writes, left the image SHA-256 unchanged, reported verified=0 and allowed a successful retry. Forced delete failures and settings save failures were tested on the host.
- `tests/run_sci2_ripper.sh` passed with both capture adapter configurations, card faults, session restoration, FTP receive and FAT32 and exFAT trials. The BBA FTP host test passed.
- Compared the default SH-4 candidate with a clean build of Main. With debug information stripped, 11 storage, SCI2 and FTP objects matched exactly. These include the Dreamcast capture adapter, SCI2 session, gate, trial, card, reader, SH-4 backend, hash, SCI SD bus, FTP server and protocol. The shared capture and export completion paths changed for Verify status. No rates were measured on hardware.
- All 18 Games objects matched after accounting for build text in games_library and games_retail. 72 Games and GD Play render inputs produced identical frames. All 49 pinned files matched, and linked GUI admission passed 1,556 checks. The reader input SHA-256 remains `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
- Host fixtures exercised 38 Background launches and 140 CD music routes on FAT32 and exFAT. Reader fixtures were `KUI/apps/games/retail-native-cdda.kui` build `713ffc33dbcf` payload CRC32 `e9cbd75c`, and `KUI/apps/games/retail-native-cdda-cart.kui` build `be05b52800ec` payload CRC32 `248e4a31`. The GUI ZIP supplies neither reader. Installed reader selection is unconfirmed.
- Eight host bootstrap cases verified the extracted aliases, CD and card selection, missing or damaged boot fallback, exact payload bytes, zero writes and clean filesystems. No console boot, gameplay or speed result is inferred.
