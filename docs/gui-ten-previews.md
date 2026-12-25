# Dreamcast preview test • 30cd29b0d658

## Install

With the console off, back up the existing boot.kui, runtime.kui and preview.kav files. Copy the three files in the ZIP's KUI folder to the existing /KUI directory. Keep the other files in place, including downloaded media, readers and saves. To roll back, restore all three backups together.

Cold boot and confirm **30cd29b0d658**. Choose **Games → START → Scan from internet**. Select **All games**, enable **Previews** and choose **Start scan**. You can turn off artwork and manuals for this check. Valid local clips are reused. Retry failed downloads only revisits previously failed connections.

Allow 45 MiB free for all ten plus temporary space. The console handles conversion. Press B to request a safe stop and wait for the results before powering off. If a title doesn't install, keep /KUI/media/last-scan.txt. Its header now includes the build ID and elapsed milliseconds when space permits.

## Footage

| Release | What to expect |
|---|---|
| DreamOn Volume 4 | PAL Christmas menu with the Sega Preview Trailer selected |
| Jet Coaster Dream 2 | Park and coaster footage |
| Kita e. Photo Memories | Airport conversation |
| Nasubi no Heya | Room and sweepstakes interface |
| Seireiki Rayblade | Tactical combat |
| Sengoku Turb | Party on a green field |
| Sengoku Turb F.I.D. | Timed arcade battle |
| Super Producers | Arrow timing minigame |
| Dorimaga GD Vol. 1 | Retail Sengoku Turb sample, representing the playable game on this disc |
| Cool Boarders Burrrn! trial | US retail Rippin' Riders gameplay |

The last two have explicit labels during internet download and in Image information. The original and F.I.D. recordings differ. To sample the new audio paths, try Nasubi no Heya for MP3 and Jet Coaster Dream 2 for 96 kHz AAC. Each clip plays for ten seconds. Existing local files can take precedence.

## Credits and verification

The seven Japanese game recordings come from ScreenScraper via Culture JV. Culture JV lists this material under CC BY-NC-SA 4.0. The console takes the opening ten seconds and converts the video and sound for Dreamcast playback. Dorimaga uses the same Sengoku Turb recording. DreamOn footage comes from Sega Dreamcast's Dream On Collection on Internet Archive, listed under CC BY 4.0. The snowboarding sample comes from SegaDreamcastVideoSnaps on Internet Archive. Source URLs and checksums are included in the package. No third-party video files are distributed.

- https://culturejv.com/credits
- https://www.screenscraper.fr/
- https://creativecommons.org/licenses/by-nc-sa/4.0/
- https://archive.org/details/shenmue-ii-movie-demo-sega-dreamcast-pal-gameplay-dreamon-collection
- https://creativecommons.org/licenses/by/4.0/
- https://archive.org/details/SegaDreamcastVideoSnaps

Host tests resolved all ten scan identities. The other 1,125 release routes were unchanged. The new total is 761 of 1,135 release rows. SH-4 emulation verified all 78 H.264 source conversions, including the eight new ones. The original 70 outputs retained their hashes. Codec heap peaked at 4,373,808 bytes under a 4,456,448-byte cap. The module occupies 1,488,768 bytes and the GUI uses 8,385,540 bytes of its 8 MiB budget. Size savings come from storing only populated fallback slots and encoding packet gaps, lengths and frame-order changes.

The SCI2 recovery logic, FTP, game loaders and VMU code remain unchanged. The report from the previous run does not identify its build. This new candidate still needs real Dreamcast network, timing and playback checks.
