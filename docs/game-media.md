# Scan games on Dreamcast

Open **Games**, press **START**, then choose **Scan games**. Press **A** on **Start scan** to read the cover and title of every game in `/Games` from its disc image and to download missing box covers and manuals. K-UI contacts the public provider over HTTPS and saves the result to the card. A computer, account and media server are unnecessary.

**Scan for** starts at **All of /Games**, which checks every game. Change it to **New or unfinished** to check only the games that no earlier scan of all games has finished for the media you switched on: after you stop a scan it goes on with the games that were not reached, and later it finds only the games you added. The result says how many games were skipped. It downloads only what is missing, so **Artwork mode** stays at **Missing only**. K-UI keeps the list of finished games in `/KUI/media/scanned.idx`; a game that failed to download or could not be read is not on it. Change **Scan for** to **Selected game** to scan only the game highlighted in the Games list. Set **Connection** to **Off** to scan the discs only; a scan of all games also does that when no connection can be made, and says how many files it did not download. **Box art** and **Manuals** start on. Turn off **Box art** for a manual-only scan, or turn off **Manuals** for a smaller first transfer over dial-up. Enable **Previews** to include gameplay video. Press **B** to cancel. A subsequent scan reuses completed files and retries the interrupted asset. Browsing the library and opening installed media work offline.

| Media | Source and result |
| --- | --- |
| Box covers | K-UI matches the disc's product number and region. For 333 catalogued releases the console can request a small JPEG directly from Internet Archive. The Libretro catalogue supplies the full-size fallback and covers 1,134 releases. Downloaded box art can replace an automatic disc icon. A manually assigned or loose custom cover keeps priority. |
| Manuals | Internet Archive page scans are assembled one page at a time into a book the console can open. Where the only available version is a PDF, K-UI saves the original and reports it as PDF-only. |
| Gameplay previews | Internet Archive Dreamcast video snaps. K-UI decodes the source on the Dreamcast and stores up to ten seconds of 160 × 120 video at ten frames per second, with 16 kHz mono audio when available. Available previews and manuals depend on the matched release. |

The compiled media catalogue associates 395 different page sets, 327 primary gameplay clips and additional regional and demo sources with matching releases. The providers are built into this version. ScreenScraper is not one of the on-console sources. [Cover catalogue and attribution](internet-covers.md) · [Manual and preview sources](internet-manuals-previews.md)

Preview downloads try the matched release region first. If the matched clip is missing, damaged or unsupported, K-UI tries verified sources for the same title from the USA and then Europe/PAL. The footage can show a different language or title screen. Artwork uses the matched release. For 18 specific releases without a local edition in the catalogue, K-UI can use an explicitly matched US manual. The scan identifies US imports. A complete preview already on the card is reused. If every source is missing or unplayable, the scan records the title and reason in **Last scan results** and continues. If an installed preview has an invalid header or length, K-UI reports the file and keeps it on the card.

## H.264 and AAC previews

The [H.264 test build](gui-avc-previews.md) adds seven exact MP4
sources. Use **Start scan** with **Previews** enabled. The Dreamcast
converts the video and audio, then reuses the finished preview offline.
Keep `/KUI/preview.kav` from the same package as the GUI. Existing Ogg
downloads and playback of completed previews work without this file.

## Reading scan progress

**Games checked** advances after K-UI finishes checking an entry. A game
with everything already on the card can finish before K-UI opens a network
connection. The first game needing a download can still show zero checked
while receiving its files. **Installed** counts new files, including copies
of an identical manual downloaded earlier in the scan.

For a manual, the scan shows when it is connecting, waiting for the
website or receiving page data. Seconds refer to the current attempt.
The bar counts the page bytes K-UI has received and authenticated.
Successive pages can share one HTTPS connection to the same verified
server. A stalled manual page can move to another server listed by
Internet Archive for the same book. The page counter stays in place
and the byte count restarts for that page. The last attempt allows
45 seconds without page data. Earlier attempts allow 15 seconds.
These limits apply while receiving a page. They exclude setup time.

When you stop with **B**, wait for the scan to finish stopping. If K-UI
saved the completed pages, the next scan shows **Resuming page** and
the number of the page it still needs. A checkpoint can also survive
a timeout, a rate limit or a missing page. Each one uses up to 4 MiB
under `/KUI/media`. Completed manuals stay in place. KDM books open on
the console. PDFs open on a computer.

**Broadband Adapter + SCI2** identifies a scan using the guarded SCI2
card driver. For limits and checks, see [manual recovery and SCI2
scans](gui-sci2-scans.md) and [page recovery](gui-scan-recovery.md).

### Retry failed downloads

Choose **Retry failed downloads** to revisit connection failures in
the last scan using the selected connection. The retry checks the saved
game path and disc identity and requests only the affected media. It
goes on past a game that is gone, which the report then lists as not on
the card, and past one that changed since the scan, which needs a
normal scan. Pressing **B** during a retry preserves the previous report.

Use **Start scan** after a catalogue update. An **Unavailable** item
has no usable source from that scan and is skipped by failed-only
retry. A normal missing-media scan keeps completed downloads.
The final lines of `/KUI/media/last-scan.txt` can include up to 24
recent manual requests marked `# HTTP`. They do not add extra issues.

### Check folder

A BIN can be a game, a track or an extra copy. If the scanner cannot
identify one and finds it listed separately beside a GDI or CUE, the
results show **Check folder**. Press **Y** for scan details, highlight
the finding and press **A** to see its path. Check the descriptor and any
backup before removing a copy. K-UI leaves the file in place. See
[how the scanner checks a folder](gui-scan-folders.md).

## Choose the connection

| Connection | Card and setup |
| --- | --- |
| Broadband Adapter | Connect Ethernet to a router that supplies an IPv4 address and DNS by DHCP. SCI and SCIF storage can both be used. |
| W5500 | Use SCIF storage. The W5500 uses the SCI port and obtains its configuration from DHCP. |
| Wi-Fi | Use SCIF storage and the existing configured K-UI ESP32-C5 wireless board on SCI. |
| Dial DreamPi | Connect the stock modem to an operating DreamPi and explicitly choose **Dial DreamPi**. Start scan waits for dial tone, dials the local DreamPi, negotiates PPP, and hangs up when the operation ends. SCI and SCIF cards can both be used. |

**Automatic** checks the broadband adapter first, followed by W5500 and Wi-Fi. Choose the specific adapter when multiple are attached. For example, selecting **Wi-Fi** bypasses an installed BBA with its Ethernet cable unplugged. DreamPi is always an explicit choice. If HTTPS reports a certificate date error, check the Dreamcast clock in Settings.

## Open downloaded media

After a selected-game scan, press **X** on the results screen to read its downloaded manual. On later visits, choose **Open selected game's manual** on the scan screen. The booklet opens offline. Leave a title highlighted for three seconds in any Games layout to play its downloaded preview once in the artwork tile. Moving or leaving Games stops playback. If the title has no clip, its cover stays visible. You can also play the clip directly from the scan screen. In a manual, Left and Right change pages in fit mode. **A** toggles zoom, the D-pad pans, and **X/Y** turns pages while zoomed. **A** replays a preview and **B** returns.

Each downloaded box is stored once in `KUI/covers/downloads/` at the three sizes used by Games, 160, 104 and 56 pixels square. Together with its Games cache record it uses 79,632 bytes of file data. An internet scan can convert an earlier downloaded PNG already on the card using the local copy. Manuals and previews are saved under `KUI/media/`, keyed to the game image path. A PDF-only result is accessible on the card and identified as such by the console viewer.

## What a scan costs

For the U.S. Crazy Taxi cover, the source-hosted JPEG is 192 × 190 pixels and transfers 23,900 bytes. The Libretro fallback PNG is 512 × 510 pixels and transfers 490,502 bytes. K-UI runs at 640 × 480 and fits the cover to its Games tile. Even a 4K baseline JPEG or non-interlaced PNG can be converted on the console. The scan streams the original to the card and removes it after installing the thumbnails. On FAT32 and exFAT test images, an 11,467,965-byte PNG used 414,041 bytes of additional scan heap including aligned allocations and a 6,117,673-byte JPEG used 488,440 bytes. Each installed cover occupied 79,632 bytes. Network and TLS buffers are additional.

Manual pages download individually. A ten-second preview occupies 4,160,016 bytes with audio or 3,840,016 bytes when silent. Browsing reads no movie frames before the three-second delay. During playback two frames take 76,800 bytes of RAM. The decoder also uses temporary storage for the compressed source. In the U.S. Crazy Taxi test, the first 1,754,567 bytes of a 5,562,116-byte source produced the same 100 frames as downloading the full video. Other titles depend on their frame rate, compression and Ogg page layout. Dial-up can take several minutes for a preview. The console reports transfer and conversion progress.

## First console test

1. Back up your existing `KUI/boot.kui` and `KUI/runtime.kui`, copy the ZIP's `KUI/` folder to the card root, and cold-boot from your usual boot disc.
2. Highlight the U.S. **Crazy Taxi**. In **Scan games** set **Scan for** to **Selected game**, leave Box art and Manuals enabled and start the scan. Press **X** from the results to open the manual, turn a page, then return to Games to see the box.
3. Enable Previews and scan again. The completed cover and manual are reused. Return to Games and leave Crazy Taxi highlighted for three seconds. Move away during playback, then come back and check that the three-second wait starts over. Cancel a library scan with **B** and check that you can start another scan.
4. For a hardware failure, capture the adapter name and the status message. The status distinguishes connection, DNS, certificate, storage and provider failures. On BBA, **Network → Inspect adapter** and **Test network** are separate cable and DHCP checks.

The same branch includes [FTP](ftp.md), [browser sharing](browser-companion.md), and the [PC rip receiver](network-rip.md). These services are independent of scanning for game media.
