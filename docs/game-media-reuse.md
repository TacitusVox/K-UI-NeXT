# Reusing downloaded media after a move or new rip

This page describes build `900798924008`. The owner confirmed reuse on the console. See [shared game media](game-media-sharing.md) for the subsequent change to storage and duplicate handling.

The owner reported that a fresh rip and standalone Verify both passed on
[4D R2](sci2-verify-retry.md) at similar speeds, with no visible retry
notice. The following change is confined to media scanning.

## What to expect

**Checking** and **Finding** look at the SD card. **Reusing** can show a
byte counter while K-UI copies a file locally. **Requesting** indicates
the scanner needs the network. Diagnostics logs which assets it requested
and which it reused from another path.

K-UI checks the existing image path first. On a miss, the scanner can
match a known single-disc release to an earlier downloaded-cover record.
The previous game folder can be absent. The title, product, version and
region must all match. The scan uses the previous path key only to find
candidate files. It checks the current cover data and links the new path
to the existing pixels. It checks the manual container and pages or PDF,
or the current preview format, before staging a local copy. The copy is
synchronized and read back for a CRC comparison before publication.

Each new path uses additional space for its own manual and preview.
The original files stay in place. The lookup is built in memory once on
demand and discarded at the end of the scan or on a retry after remount.
A missing or damaged record, ambiguous title or incompatible file can
still require a download. Multi-disc sharing, older preview upgrades,
cover refresh modes and explicit failure retries retain their own rules.

## Evidence

The host test uses synthetic US Frogger 2 game metadata and locally
generated media behind a simulated provider. On both FAT32 and exFAT,
the initial scan installed a cover, 16-page book and preview. Removing
the game, refreshing the library and returning it at its original path
used zero network connections on both builds. Changing the folder to
`FROGGER 2 (2)` caused the earlier build to fetch all three assets.
Build `900798924008` reused all three with zero connections.

A separate host check removed the GDI, all three track files and the
game folder, refreshed the library, then created fresh files with the
same disc data and new FAT timestamps. Both the original and numbered
folder cases made zero network connections on FAT32 and exFAT. This
models the saved files after a re-rip. It does not exercise a physical
disc drive.

A third folder tested manual and preview reuse with artwork disabled.
Stopping the copy left the completed manual intact and no partial preview.
A later scan finished offline. Original asset SHA-256 values matched,
and a different region with the same title and product inherited no US
files. Scan, transfer, cancellation, SCI2 timeout, capture and Advanced
CRC tests passed. The SH-4 link and distribution checks passed, as did
eight host boot cases and two damaged-pair refusals. Console testing of
the new scan behavior is pending.

## Console test

Keep the old GUI pair for rollback. With power off, replace only
`KUI/boot.kui` and `KUI/runtime.kui`. Boot from CD and confirm the build.
After a move choose **Refresh library**. Leave the previously downloaded
media in place. Select a matching re-rip under **Scan from internet**,
choose **Missing only** and enable all three kinds. A successful match
counts as already present and shows a separate reuse count. Check the
preview and manual and repeat the scan. A game already populated at the
current path skips the cross-folder work entirely.

- ZIP `KUI-SCI2-Media-Reuse-17DEC2026-1932CST-900798924008.zip`
- SHA-256 `b9026c59c194187d4e373b4b2245a467eeb2ad3262e9557363847dd4bd0c7b60`
- Source `900798924008e111a9ad402086bf124ab9183d83`
- GUI payload CRC32 `a1f8e120`
