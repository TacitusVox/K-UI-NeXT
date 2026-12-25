# K-UI 3.0 RC1 • More previews and the Monaco On-Line manual

## Install build 8af7d9c6e92c

1. Power off the Dreamcast. Back up /KUI/boot.kui, /KUI/runtime.kui and /KUI/preview.kav together.
2. Merge the ZIP's KUI folder into /KUI on the SD card, replacing those three files. Keep the rest of the card intact. The GUI and decoder must match.
3. Cold boot and confirm 8af7d9c6e92c on the first Diagnostics line. To roll back, restore all three backups together with the console off.

## What to try

Open Games → START → Scan from internet. Choose All games, enable Manuals and Previews and select Start scan. Existing valid previews are reused. Retry failed downloads only revisits connection failures. No computer conversion is needed.

On a card with the same titles and media as the previous completed scan, the expected change is one new manual. Open the European Racing Simulation 2 – Monaco Grand Prix On-Line book. Check the cover, a middle spread and the back. A toggles zoom, the D-pad pans and X/Y turns pages while zoomed.

The new previews cover additional titles beyond that scan. If available, try Fragrance Tale, Real Sound, Giant Killers or South Park – Chef's Luv Shack. Highlight a title for three seconds. A completed clip runs for ten seconds. Each new recording downloads about 181 KiB to 1.35 MiB and saves a 4,160,016-byte KPV2. Allow 6 MiB free to convert one new clip or 375 MiB for all 92 releases including temporary space.

To stop a scan, press B and wait for results. On an ordinary failure, keep /KUI/media/last-scan.txt. If SCI2 says to power off, photograph the result screen and switch off before accessing storage again. A terminal storage error prevents a new scan report.

## Catalogue and sources

The update adds 89 verified recordings for 92 releases, including 89 Japanese, two European and one US release. The two discs of each of Pia Carrot 2.5 and Gihren no Yabou share footage within their game. The US and European editions of Chef's Luv Shack use one recording. The other 1,043 release rows keep their preview sources. In total, 853 of 1,135 catalogue entries have preview sources. This count includes regional alternatives and labeled samples.

New-previews.csv lists the additions. Preview-sources.json includes the download locations and hashes. The new clips come from ScreenScraper via Culture JV. Culture JV credits these media under CC BY-NC-SA 4.0. K-UI converts the first ten seconds to a 160 × 120 clip with mono sound on the console.

- https://www.screenscraper.fr/
- https://culturejv.com/credits
- https://creativecommons.org/licenses/by-nc-sa/4.0/

The 14-spread manual comes from Dreamcast Live. K-UI verifies the entire PDF and extracts its JPEG pages directly into a local KDM. The other 20 reported titles still lack a verified, matching booklet. See Manual-source-check.md in the ZIP for the title-by-title findings.

- https://dreamcastlive.net/monaco-grand-prix-online/
- https://dreamcastlive.net/files/manuals/monaco_online_manual.pdf

No provider footage or manual pages are included in this package.

## Engineering checks

The GUI aliases are identical with payload CRC32 6fead15f. GUI memory use is 8,378,820 bytes, down 7,040 from 9539211e0fab. The decoder reads a 6,680-byte directory and one verified page of at most 5,173 bytes. Decoder plus largest page occupies 1,236,373 bytes inside the existing 1.5 MiB buffer. The codec allocation cap remains 4,456,448 bytes.

The SH-4 emulator reproduced the expected output hashes for all 78 existing and 89 additional recordings. All 16,700 frames matched both host decode modes. The largest audio difference was one 16-bit unit. Stock FFmpeg uses different timing for the 24 kHz MP3 tracks. A separate host comparison using the original stereo samples and K-UI's specified filter matched within one unit on all 26 MP3 tracks.

Host tests covered cold boot and recovery on FAT32 and exFAT, interrupted downloads, damaged pages, incorrect modules, offline reuse, manual decoding and panning, SCI2 scans, FTP and ripping. The game loaders, VMU code and SCI2 implementation are unchanged. Real console timing, network behavior and playback for this build remain to be checked.
