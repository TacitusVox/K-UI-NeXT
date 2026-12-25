# Checking a possible extra BIN in a game folder

Test GUI `f9c4ce8028ba` follows [88ac3c40a770](gui-page-retry.md).

## What the warning means

An unrecognized BIN can be a spare copy, a track exposed by a damaged
descriptor, or an image whose format K-UI cannot identify. A filename
alone cannot establish which one it is.

In **Scan from internet**, press **Y** on the results screen, highlight
**Check folder** and press **A**. The detail view shows the filename and
path. Check the GDI or CUE track list, including any other disc in that
folder, before moving an extra copy. Keep the files if in doubt.
After changing the folder, run **Games → START → Library options →
Scan for changes**. Run another media scan to create a fresh report.
The previous report describes the card as it was during that scan.

## How the check works

The extra folder read happens only after identity lookup fails on a BIN
outside a disc group. It uses the existing Games folder visitor while
the card is mounted. The walk must complete and show both the same BIN
as a separate selector and a visible GDI or CUE. A referenced track
normally disappears from that list. An unsupported standalone image,
an incomplete walk or a missing catalogue match alone cannot trigger
the warning. An identified raw game keeps its normal lookup. A
recognized copy with a valid disc ID can still look like a game.

The scanner records one local finding, skips further assets for that
file, and continues. It excludes the warning from games checked and
unmatched games. It still counts the entry toward the scan limit.
The check never deletes, moves or hides game files. It runs during a
media scan and leaves FTP transfers and the game loader unchanged.

## Additional sources

The Japanese Dorimaga GD Vol. 1 boot title has an unusual spelling and
product number. Both fields and the market must agree before the
resolver uses the verified cover. Dreamon Volume 4 still lacks an
exact cover. Other issues are distinct discs.

The two additional native page sets cover Rippin’ Riders and Star Wars
Episode I Jedi Power Battles. Sixteen more selected editions can use
matching US manuals. See the [source notes](internet-manuals-previews.md).
A regular missing-media scan can add readable pages to a single-disc
game that already has the original PDF. Keep the PDF.

## Checks

The offline comparison of 426 disc records found 385 cover sources,
297 preview sources and 169 manual sources. Every prior match retained
its asset type. Source matches describe catalogue coverage. Network
and card conditions determine whether an asset installs successfully.

Disposable FAT32 and exFAT tests used a mixed folder, a separate
unidentified BIN, a valid game and referenced tracks. They verified
the warning count, continued manual installation, repeat scanning
without another connection and original file hashes. Focused tests
cover cancellation, GDI and CUE, mixed-case extensions, grouped
discs, cached assets and incomplete reads. The three-region Re-Volt
test also exercised recovery from a simulated page 2 stall.

The SH-4 build and host checks cannot establish physical console
performance. On hardware, confirm the filename and path in the report,
check that completed downloads stay installed across a second scan,
and open a new manual offline. A physical console run is pending.
