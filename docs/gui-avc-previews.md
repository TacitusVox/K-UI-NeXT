# Dreamcast H.264 previews with sound

This is the initial seven-clip test. For the expanded build, the full
release list and current memory measurements, see the
[70-clip catalogue](gui-avc-catalogue.md).

Build `a4102428ac24` adds seven previews to Games. The console converts
the selected part of each video once, then plays the saved KPV2 offline.
This local test follows `2cea433af816` and retains the same reader set.

## Try one game

1. With the console off, save copies of `/KUI/boot.kui`,
   `/KUI/runtime.kui` and any existing `/KUI/preview.kav`. Copy all
   three files from the test package into the existing `/KUI` folder.
   Cold boot from the K-UI CD. Check the displayed build ID.
2. Highlight **Panzer Front (Japan)** and go to **Games → START →
   Scan from internet**. Choose **Selected game** with **Previews** on
   and **Box art** and **Manuals** off. Choose **Start scan**.
   Retry failed downloads only handles connection failures.
3. Look for the transfer, then **Converting video** and **Converting
   audio**. The percentage covers both passes. **B** requests a safe
   stop. Wait for the results screen before turning off the console.
4. Play the clip and listen for sound. On a repeat scan the finished
   clip should already be present. **Speed Devils Online Racing (US)**
   is a useful second check because it has the most frames.
5. To collect the rest, choose **All of /Games** and **Start scan**.
   Keep completed previews in place. The installed clips continue to
   work offline without loading the decoder.

For a rollback restore both previous GUI files together and restore
any previous module. Keep your game readers, backups and settings.
Completed KPV2 previews use the existing format.

## Coverage and storage

| Matched release | Input | Downloaded media bytes |
| --- | --- | ---: |
| Heisei Mahjong-sou, Japan | 320 × 240 | 382,731 |
| Tetsuman Menkyokaiden, Japan | 320 × 240 | 264,329 |
| Jahmong, Japan | 320 × 240 | 515,129 |
| Pro Yakyuu Team de Asobou Net!, Japan | 320 × 240 | 680,454 |
| Panzer Front, Japan | 320 × 240 | 931,862 |
| Speed Devils Online Racing, US | 640 × 480 | 1,761,072 |
| Boku Doraemon, Japan | 640 × 480 | 857,559 |

The Boku Doraemon source is a Japanese commercial with gameplay.
The other six are Dreamcast video snaps. Provider traffic and protocol
overhead can vary. The scanner consumes 5,393,136 media bytes for the
seven prefixes combined. Downloading the original MP4 files in their
entirety would consume 18,889,695 bytes.

Each finished clip occupies 4,160,016 bytes, including 100 RGB565
frames at 160 × 120 and 160,000 mono PCM samples. Allow about 6 MiB
of free space for one conversion or 32 MiB for the seven after
installation. Leave additional room for other media and save backups.

## How it works

The new path applies only to these seven indexed files. Existing
Theora clips take precedence. K-UI uses an exact release match and
a table of packet offsets and presentation times. Six sources store
the MP4 index at the end of the recording. The built-in tables let
K-UI end the transfer early. An unknown MP4, a different edition or
a changed source needs a new verified catalogue entry.

K-UI checks the SHA-256 of the received prefix, checks card reads in
32 KiB blocks, and verifies the decoder file against the digest in
the GUI before relocating it. The module opens no files itself.
The scan runs the video pass, releases its decoder and then converts
AAC audio to 16 kHz PCM. The client checks the complete staged KPV2
and its CRC before publication. An installed valid KPV2 avoids the
network and decoder on later scans. A missing or mismatched module,
a changed source or insufficient decoder memory produces a scan
finding. A card I/O failure can stop the scan to protect existing data.

## Evidence and remaining hardware checks

- The 816,432-byte module uses 1,015,264 bytes when loaded. It has a
  separate 4,456,448-byte allocation limit. The largest observed SH-4
  allocation peak was 4,036,446 bytes. These figures exclude the
  rest of the GUI, storage, networking and allocator fragmentation.
- All seven SH-4 conversions in QEMU matched all 700 RGB565 frames
  from the host reference. Of 1,120,000 PCM samples, 68 differed by
  one integer step. Seventeen low-memory, cancellation and I/O cases
  left no live allocations. The measured module stack watermark was
  9,104 bytes. The GUI worker stack remains 64 KiB.
- Skipping non-reference frames outside the sampling window reduced
  the host count from 2,322 to 1,363 decoded pictures with identical
  KPV2 output. CPU time, menu responsiveness, free RAM and sustained
  card access still need a physical Dreamcast test.

For hardware feedback record the game, conversion time, sound and any
error in `/KUI/media/last-scan.txt`. No external converter is required.

## Rebuilding the test

The build switch is opt-in while awaiting console results. With the
project toolchain ready, run the following from a clean source tree.

```sh
KUI_AVC_PREVIEWS=1 bash tools/build_distribution_gui.sh --candidate
```

The build pairs `build/avc/preview.kav` with its digest in the GUI.
Package both GUI aliases and the matching module together. Retain the
[decoder notices](../LICENSES/FFmpeg-AVC.txt) and corresponding source.
See [building the decoder](../config/media-avc/README.md) for dependencies.
The maintainer tests use the indexed originals and the host libraries.

```sh
make -f Makefile -f config/media-avc/test.mk test-avc AVC_FIXTURES=/path/to/fixtures
```
