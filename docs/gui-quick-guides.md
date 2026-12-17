# K-UI 3.0 RC1 • Offline game guides and expanded media

## Install build a07a903db0b8

1. Power off the Dreamcast. Back up /KUI/boot.kui, /KUI/runtime.kui and /KUI/preview.kav together. Keep any custom files in /KUI/guides backed up too.
2. Merge this ZIP's KUI folder into the existing /KUI directory on the SD card. Replace those three files together and include all 20 files under /KUI/guides. Keep the rest of the card intact, including games, saves, settings, banks and downloaded media.
3. Cold boot and confirm a07a903db0b8 on the first Diagnostics line. This is a manual-copy test for an existing RC1 installation. No updater operation or PC conversion is required.
4. To roll back, power off and restore the three previous files together. The previous GUI ignores the separate guides.

## Try it offline first

Highlight Boku Doraemon in Games. Press START → Scan from internet → Open manual or quick guide. You can open this directly without starting a scan or connecting the Broadband Adapter. The first page covers travel and the second explains the gadget encyclopedia. Use the D-pad to turn pages in normal view. A toggles zoom. While zoomed, use X/Y to turn pages.

Try Tetsuman Menkyokaiden for the record deletion warning and Japanese tournament labels. Aqua GT has racing tips. Generator Vol. 1 and Dorimaga GD Vol. 1 have disc-specific notes. You can also press X when the single-game scan shows Read manual/guide.

The previous scan completed in 68.276 seconds. All 20 entries were manuals with no listed source. I could not verify original booklets for those releases. The 20 K-UI quick guides are original short English references, 22 pages in total. Existing readable manuals take priority. Guides stay in their own directory so a later manual can take their place without clearing the cache.

To check the same library, choose All games, enable Manuals and select Start scan. With the same titles and cached files, expect 20 quick guides. The details say Quick guide and explain that the original is unavailable. These entries are counted separately from downloaded manuals and connection failures. Keep the guides on the card. Skipping the guides folder leaves those titles without a readable fallback.

## What changed across the catalogue

- 29 additional matching booklets provide 863 pages for other releases.
- 250 additional releases can use a US English booklet when no native source is listed. Scan results identify substitutions. Menu names, instructions and included features can vary by region.
- 95 additional releases have preview sources, bringing the total to 948 of 1,135. The 35 new H.264 recordings serve 39 releases. Another 16 use another region's footage of the same game and 40 trial discs show a sample of the retail game. The remaining 187 releases have no preview route. Twelve new sources have no audio track and play silently.
- 15 additional disc header matches cover regional and trial variants. These matches affect media selection only.

Open Media-index.html outside the KUI folder to search the additions offline by title, product code or keyword. The references open external sites only when selected. New-manuals.csv and New-previews.csv list the sources. Guide-references.md lists the evidence behind each guide. No provider video or publisher booklet is included.

The new recordings come from ScreenScraper via Culture JV. Provider credits and license details are available at https://www.screenscraper.fr/ and https://culturejv.com/credits and https://creativecommons.org/licenses/by-nc-sa/4.0/. Preview-sources.json records the source URLs and hashes.

## Verification and limits

Both GUI aliases have payload CRC32 b582a37e. The linked GUI uses 8,384,708 of 8,388,608 bytes, leaving 3,900 bytes in that budget. The decoder uses 1,566,848 resident bytes plus one page of up to 5,173 bytes inside its existing 1.5 MiB area. Its allocation ceiling is still 4,456,448 bytes. The preview decoder and GUI are paired.

Host replay read all 20 guides and scanned their titles individually and together on both FAT32 and exFAT with no network access. The test captured reports in memory and confirmed that each test image remained unchanged. Regular scans still write their report. Missing and truncated guides, existing local manuals, cancellation and disc sets were checked separately.

All 863 pages from the 29 newly matched books passed KDM validation and rendered on a simulated framebuffer. The regional substitutes reuse existing sources. Those were checked as mappings and were not all downloaded end to end.

All 35 new H.264 byte ranges were retrieved and verified. For the 56 reused sources, the checks covered 42 distinct Ogg headers and six full MP4 files. Four trial matches had catalogue identities only. An SH-4 emulator ran all 202 H.264 conversions. All 20,200 frames matched the host decodes. Maximum sound difference was one sample unit. All 167 earlier KPV hashes were unchanged. Another 52 cases exercised memory pressure, cancellation and I/O failures.

The cold-boot replay, build checks, SCI2 network and ripper tests passed. The changes leave game launching, SCI2 drivers, FTP, disc capture, updater and VMU code untouched. This build still needs a physical Dreamcast test. The checks ZIP is for development only.
