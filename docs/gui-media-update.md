# K-UI media update • c67845c17a31

## Existing RC1 installation

Copy KUI-Media-Update-16DEC26-1904CST-c67845c17a31.zip intact to /KUI/updates/ on the SD card. In Settings → Updates, highlight the ZIP and press A to check it. Look for testing package bd0f1749e45e with 22 files. Press A to install, then START and A to restart K-UI. Confirm c67845c17a31 in Diagnostics. Keep the console powered and the card in place until installation finishes.

This is a partial engine 3 package. The GUI, paired H.264 decoder and all 20 K-UI quick guides travel together. Your active game readers carry over. Cards, VMU backups, preferences, games and downloaded media are outside this package. No separate decoder or guides folder copy is needed. Older trial files at /KUI/preview.kav and /KUI/guides are left alone so an older installation can still use them.

The existing CD boot path starts the physical files after a power cycle. To return to the installed version, choose Settings → Updates, then START and A for Restart K-UI. It does not need reinstalling. Use the previous-version or physical-files option in Updates to switch back to an earlier selection.

## New installation

For a fresh card use KUI-New-SD-16DEC26-1904CST-c67845c17a31.zip. Follow START-HERE.md. This full SD build includes the physical boot files, standard readers, boot disc image and the same managed assets. It starts directly on cold boot. Keep a separate test installation if you use custom or experimental game readers.

## What should appear

Highlight Boku Doraemon in Games and press START → Scan from internet → Open manual or quick guide. Both pages work offline, including before the first scan. A local readable manual takes priority over the short English guide. The guides are original K-UI references for the 20 editions with no verified booklet in the last scan. They are labeled separately in the scan report. See [the guide references](quick-guide-references.md).

Use Scan from internet for artwork, available manuals and game previews. The updater supplies the reader, catalogue, decoder and bundled guides. The scanner retrieves third-party media for the games on the card. It still needs network access to fetch uncached assets. A completed H.264 preview works offline. No conversion on a computer is required.

## Release maintenance

The release manifest pins assets/preview.kav and assets/guides/*.kdm by SHA-256. The candidate and nightly builds derive the explicit decoder header from the reviewed asset. Packaging checks the live GUI path strings, release keys, current packet tables, directory and code digests, and previous reader bindings. The complete KUP and SD archive are checked against the same 125 files. The GUI opens the selected decoder once per uncached conversion to avoid a second full bank verification. It checks the staged code again in RAM before use. Cached previews skip the decoder.

To produce a partial update from a packaged distribution GUI, run the following from a clean checkout with the host dependencies installed.

    python3 tools/package_media_update.py runtime.kui KUI-Media-Update.zip

The existing full and nightly build commands pick up these files automatically. Do not mark the partial package FULL. A full package deliberately makes omitted software unavailable.

## Evidence

The GUI payload CRC32 is 8d2323c9. It occupies 8,385,028 bytes of the 8 MiB GUI budget. The preview decoder has the same SHA-256 as the previously checked build. This build includes the updater reliability code from 2e65bce239b3, corresponding to the public code tree at 603bd8efc237. The new settings writer preserves intact unsupported records. The updater verifies the resulting activation and uses a separate bank when recovering a damaged partial installation.

Both FAT32 and exFAT host replays installed and switched the partial update from two prior GUI fixtures, verified its contents, rolled back and reinstalled it. The new GUI worker drove the replay. A fresh process opened the selected version and decoded all 22 guide pages without a request or card write. Missing and damaged bank assets were rejected even with stale physical copies present. A full release replay needed a larger test card because the harness holds several simultaneous copies of the software. The 96 MiB fixture filled during setup. The same production code passed on both 256 MiB images. These sizes describe test fixtures only.

The ZIP reader, updater, shell, settings and SCI2 host suites passed. Rebuilding the candidate after the nightly reproduced the candidate bytes. These checks use host code, real packages and synthetic test cards. Live update feeds and physical Dreamcast hardware remain untested.

## Public source

[The integrated source](https://github.com/TacitusVox/K-UI-NeXT/commit/9f368071b049af1a5d2993a122595fd55060356a) has the same Dreamcast inputs as local build c67845c17a31. The only change to that source tree is in tests/test_shell.c, where the host rendering tests now use synthetic network details. Those tests passed again. The [updater reliability notes](updater-reliability.md) describe the earlier updater trial.

The filenames, package ID and CRC above identify the local test delivery. A nightly built from Main has its own build and package IDs.
