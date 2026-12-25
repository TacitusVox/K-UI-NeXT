# K-UI preview write test • 9539211e0fab

## Console result on 16 December 2026

The owner's `last-scan(9).txt` identifies build `9539211e0fab`. The scan covered all games with artwork, manuals and previews enabled. It completed in 256,080 ms. All 21 entries are manuals with no listed source and match the previous completed scan on `30cd29b0d658`. The eight H.264 memory errors from that scan are gone.

The status was `Completed`. The scan reported no SCI2 read retry or extended write wait. The earlier write timeout did not recur, so the benefit of the additional wait on this console remains unproven. The report does not distinguish newly installed previews from cached ones or verify playback.

## Run the test

If a previous scan stopped with a power-off message, power the Dreamcast off before doing anything else with the card. Leave the completed previews in place.

1. With power off, back up the three files below. Merge the ZIP's KUI folder into the existing /KUI directory. Leave your game readers, media, banks, settings and saves in place.
2. Cold boot from the K-UI CD and confirm build 9539211e0fab on the first Diagnostics line.
3. Open Games → START → Scan from internet. Choose All games with only Previews enabled, then Start scan. Retry failed downloads handles connection failures. A normal scan reuses valid finished previews and recreates incomplete temporary files as needed.
4. Look for the number of missing previews. If the card needed extra time and recovered, the results can show “SCI2 preview write needed extra time.” A successful scan report records “Completed (SD wait)” or “Completed (SD retry + wait)” if the read recovery also ran.

If another write timeout occurs, a photo of the result screen is the useful evidence. It gives the write count, the duration of the failed request in milliseconds, and the last known activity and game when available. Power off before using storage again. Do not try to save logs or retry in that session. K-UI suppresses publication of a new scan report on a terminal storage failure.

## Files

| File | Compared with f7eb1ce33234 |
| --- | --- |
| KUI/boot.kui | Updated GUI, payload CRC32 3b278186 |
| KUI/runtime.kui | Same bytes as boot.kui |
| KUI/preview.kav | Unchanged H.264 decoder, included for a complete set |

These are the only software files in this test. Restore the three backups together to roll back. Existing preview assignments, the memory fix and offline cache format are retained. The source list is included for attribution. No recordings are bundled.

## What the test answers

Four previews completed before the owner reported “SCI2 write TX poll timeout w=3361” following the memory test. The counter measures completed storage write requests in the current session. The failed request is excluded. The earlier message did not identify the sector, data response, game or elapsed time.

For preview fetches on the guarded SCI2 internet scan, an accepted block can now wait up to 2,097,152 ready polls instead of 1,048,576. A card that responds promptly takes the same path through the hardware poll loop. The extension uses one continuous wait, sends no second data block and still requires successful card status. A rejection, late stop token, failed status, read or write of another asset retains the earlier limits. FTP, capture, verification and game readers do not enable the preview policy. A card that remains unready still stops storage access for this boot.

## Host checks

The simulated SCI2 card covered normal and extended waits, the last permitted poll, rejections, bad status and permanent busy. The network test injected failure after 3,361 completed requests and confirmed that subsequent writes were refused. The FAT32 and exFAT scan tests exercised late completion, read recovery followed by a late write, cancellation, offline reuse, and a blocked download preserving the previous report. Simulated timings in the tests are fixtures. The original cause and the outcome of the extended wait on this Dreamcast still require a console result.

Cold boot and recovery were checked with both filesystems. All 1,556 GUI admission checks passed. Across 280 compiled objects, changes beyond build labels were limited to Games media, the SCI2 session and the card command layer. SH-4 register code, the game loaders and VMU code were unchanged.
