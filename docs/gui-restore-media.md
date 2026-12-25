# Restore labels and missing game media

GUI `7367bbae3adc` is a hardware test candidate. The last console result is
for `294ba8445a11`, recorded in [the save recovery notes](gui-save-safety.md).
The baseline on GitHub is `d19d914e5537`.

## Choosing among backups

Open **VMU tools → Backups & restore**. Look for the game name, numbered
folder and local SD timestamp. The selected row also shows the filename.
For example, two Toy Commander saves can have the same name and distinct
folders. On an individual save, **A** checks the bundle and shows its
verified details and destination. **B** cancels before any restore.

The title is a hint from the save's metadata. When recognition fails, a
useful description or original name remains available. See
[backup details](vmu-menu-backup-recovery.md) for the clock and file rules.
Copying files on a computer can change the SD date. Older backups with an
unusable timestamp show **Time unknown**. The numbered folder still helps
distinguish copies made in the same two-second interval.

## Finding missing artwork and video

Choose **Games → START → Scan from internet**, select **All of /Games**,
enable **Box art** and **Previews** and leave **Artwork mode** on
**Missing only**. Turn **Manuals** off for a shorter first pass. Use
**Check for updates** for a cover already downloaded by K-UI. The scan
keeps owner artwork and does not require clearing local media.

Use **Y** on the results for game names and reasons. **A** shows details.
The last report is also available at `/KUI/media/last-scan.txt`. Keep a
copy before starting another scan. Once an entry is identified, use
**Selected game** for a short retry.

| Finding | What to try |
| --- | --- |
| No matching release | Keep the title, disc ID and region from the report for a catalogue check. |
| No source listed | The release is known. The current catalogue has no matching file for this asset. |
| Missing on the provider or too large | K-UI has already tried the eligible alternatives for this file. |
| Connection failure | Try the selected game later. A failure on one cover provider can now use the other. |
| Damaged local preview | Keep the files. A valid original can still play if its upgraded copy is malformed. |

The scan uses the disc's own boot metadata. Edition, region and disc
position help distinguish a retail game from bonus material. Gameplay
footage may come from another region of the same game. See
[box sources](internet-covers.md) and [preview and manual sources](internet-manuals-previews.md).

## What the checks established

The offline test replays the 426 records in the repository's November 20
CD audio sample. Some records identify the same title more than once.
The sample omits disc ordinals, so the test leaves those unknown.

| Resolved source | Baseline | Candidate | Additional records | Lost |
| --- | ---: | ---: | ---: | ---: |
| Cover | 357 | 384 | 27 | 0 |
| Preview | 224 | 297 | 73 | 0 |
| Manual | 146 | 150 | 4 | 0 |

These are URL matches. The full index has 1,134 release-specific covers
and preview sources for 665 releases. A provider may be offline and some
releases have no suitable clip. The counts do not describe an owner's SD
card. To check the same sample locally, run
`python3 tests/test_internet_coverage.py --report matches.tsv`.

Public samples from Crazy Taxi and Skies of Arcadia produced matching
cover tiles on FAT32 and exFAT images. A repeat request for a small cover
returned HTTP 500, then succeeded on a subsequent run. The local tests
simulate the same server error, a second provider outage, cancellation,
rate limits and card errors. Eight public videos yielded ten seconds each
using the host build of the preview converter. The added integration case
checks both playable and missing originals behind an invalid upgrade.

The full media and VMU menu suites passed. The latter includes 802 VMU
cases across FAT32 and exFAT, plus 44 menu backup cases and 1,003 virtual
deletion write boundaries. The cold-start host test verified the linked
payload, fallback paths and SCI marker on both filesystems. The SH-4
payload is 3,997,024 bytes. Linked memory is 8,357,348 bytes with 31,260
bytes left under the package ceiling. This packaging limit is separate from a
measurement of free heap during playback.

The reader fingerprint and compiled SCI2 objects matched the published
baseline. The retail launcher object differed only in its embedded build
label after stripping debug sections. Physical VMU writes, clock accuracy,
network timing and SCI2 performance still require console testing.
