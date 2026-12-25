# K-UI preview memory test • f7eb1ce33234

## Install and check

1. With the console off, back up the three existing files named below. Copy the ZIP's KUI folder onto the SD card, merging it with the existing folder. Keep all other files, including any previously downloaded previews.
2. Cold boot from the K-UI CD. Check for **f7eb1ce33234** on the first line of Diagnostics.
3. In **Games → START → Scan from internet** choose **All games** and **Previews**. Turn off Artwork and Manuals for this test. Choose **Start scan**. The retry command only handles connection failures. Allow 40 MiB free for the eight clips and temporary data.
4. The target is zero missing previews from the previous eight. A normal scan reuses valid clips. If any remain, keep /KUI/media/last-scan.txt. Press B to request cancellation and wait for the scan to finish before powering off.

Restore all three backups together to roll back. Do not remove activation records or change game readers.

## Files compared with 30cd29b0d658

| File | Status |
| --- | --- |
| KUI/boot.kui | Updated GUI, build f7eb1ce33234 |
| KUI/runtime.kui | Identical copy of boot.kui |
| KUI/preview.kav | Identical decoder, included for a complete set |

No other software paths are installed. Existing reader modules, SCI2, game launch, VMU saves, downloaded media, settings and banks are retained. The source list and video quality stay the same. The ZIP contains no video files.

## What changed

The previous console scan finished in 123.85 seconds. It listed eight H.264 memory errors and 21 missing manual sources. The affected releases were Jet Coaster Dream 2, Seireiki Rayblade, Sengoku Turb F.I.D., Nasubi no Heya, Dorimaga GD Vol. 1, Kita e. Photo Memories, Sengoku Turb and Super Producers. Dorimaga uses the labeled retail Sengoku Turb sample. The report omits successful and cached items, so it cannot distinguish those outcomes for DreamOn Volume 4 or the Cool Boarders trial.

The SCI2 scan already paused menu playback. Cached music and the Ogg workspace stay in memory so the song can resume. That behavior is unchanged.

During conversion the worker now uses its idle benchmark and storage-test buffers for the decoder module and transfer job. The single worker runs these tasks separately. A pending optical read or drive reset requirement prevents reuse. Every conversion verifies the module and source bytes again. The codec retains its 4,456,448-byte allocation limit. A new memory error in the report identifies a rejected heap request or an internal decoder refusal. It includes peak codec bytes, the first failed allocation in bytes and available memory in KiB before decode. A zero starting value can mean the sample was unavailable. Free space may be fragmented.

## Verification

The previous GUI requested 1,488,768 bytes for the module and 34,020 bytes for the job. The new linked GUI uses 128 more resident bytes and removes both requests, recovering about 1.45 MiB at peak. The shared buffers still occupy 1,616,896 bytes. The module reservation and job fit with 10,008 bytes to spare. Both GUI files carry payload CRC32 1be4395c. The decoder SHA-256 is c52d246de9f4224371cab559041728a0517e1021ad61f0832ce7358c065b0445.

SH-4 emulation with an illustrative 5 MiB budget reproduced all eight failures and let DreamOn finish. With the module outside that budget, all eight matched their reference hashes. This was a controlled test. The previous report did not measure the Dreamcast's actual available RAM. Host checks covered the download path, cancellation, corrupt data, busy drive, disjoint buffers, 110 benchmark and storage cases, SCI2 scan recovery, GUI bindings and cold boot on FAT32 and exFAT. The new build still needs console confirmation.
