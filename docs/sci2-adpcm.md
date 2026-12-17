# Menu audio and disc transfer averages

## Trying the codec

Start a bundled song. Open **Music**, press **X** for codec and cache
options, then **Y** for the experimental AICA stream. Wait for **ADPCM**
to appear above the song title. X then Y returns to Ogg. Both switches
restart the song. Y alone stops playback. X then A clears the cache.

Ogg is still the default. This is a per-song RAM experiment. Selecting
another track or rebooting discards the conversion. The original file
stays cached and nothing is written to SD. The option accepts playing
mono Ogg tracks with at most 1 MiB of encoded data. All six shipped songs
fit. Stereo, PCM and songs beyond the cap continue through their usual
paths. A cancelled conversion leaves the existing player running.

For a comparison, run Verify on one saved Frogger 2 rip with Ogg playing.
Switch the same song to ADPCM and run Verify again. Keep card, volume
and hash options unchanged. Compare **Verify avg** on the completion
screens. During a new rip, **Rip avg** covers the capture phase. If end
readback is on, both numbers appear together. Resume counts new bytes.
The live speed remains a short-window rate. The final values are rounded
KiB/s, including phase stalls and excluding setup and file finalization
outside that phase. Failed and interrupted jobs have no final average.

## What changed

The audio thread checks controls every 32 ms. With mono Ogg up to
22,050 Hz or its converted copy, it skips redundant G2 play-cursor
queries for 160 ms after a poll. A new selection, preview or first poll
bypasses the delay. A waiting refill still has a turn between wide SCI2
reads. No SD transfers were widened. No change to the SCI2 driver,
reader timing, game audio or save management is needed.

The worker uses a separate Vorbis arena and a bounded output buffer
while the original plays. It encodes low nibble first. The ends fade
over 128 samples each. The last 128 samples settle the predictor and
return it to its initial state. One final sample is omitted on odd-length
songs. A channel restart needs that same initial state. The KOS long
stream holds 28,672 bytes, about 2.60 s at 22,050 Hz. The two aligned
callback buffers each cover the largest request from the pinned KOS,
half a 65,536-byte buffer times two channels.

## Console baseline on 7423a8b9cc66

An exFAT US Frogger 2 CRC32 capture and a separate Verify with Ogg active
both matched all five TOSEC tracks. The operator heard no interruptions.
The full 1,202,443,536 bytes took 948.174 s to capture and 830.923 s to
verify. The read session logged 26.916 s of audio synchronization waits.
Both rows below are measured on the previous build.

| Phase | Average KiB/s | Polls | Fills | Largest service gap |
| --- | ---: | ---: | ---: | ---: |
| Capture | 1,238 | 22,665 | 1,292 | 101 ms |
| Verify | 1,413 | 9,462 | 1,132 | 150 ms |

Reported BBA FTP averages with music playing were 995 KiB/s to the PC
and 1,050 KiB/s to the console. The earlier 1,285 and 1,485 KiB/s disc
measurements used an older display build and automatic readback. They
cannot isolate the codec cost. Hardware measurements for ADPCM remain
pending.

## Scan coverage

The September PAL Viva Rock Vegas prototype uses the Dreamcast title
image from [LaunchBox](https://gamesdb.launchbox-app.com/games/details/87464-the-flintstones-in-viva-rock-vegas).
The catalogue and the test ZIP also include the prototype movie index. Its decoder
executable and previous 202 packet pages are unchanged. Keep the GUI
and its matching assets/preview.kav together.

Redline Racer (Japan) uses a labeled [gameplay screenshot](https://github.com/libretro-thumbnails/Sega_-_Dreamcast/blob/28b140d16f188301ad697e5935c6dbb412a4ceda/Named_Snaps/Redline%20Racer%20%28Japan%29.png)
if it has no clip. A real clip takes priority over a still. An indexed
movie can upgrade the single-frame cache on a future scan.
UEFA Dream Soccer has a French PAL manual. Four games also have new
[quick guides](quick-guides-dec17.md). The GUI reads them offline.

## Test package and host checks

The manual-copy ZIP shows build `a4efd2dfe304` in Diagnostics. Its local
source and published revision `dd742a9d6a53` have identical build inputs.
Only the documentation differs. The archive is 7,253,285 bytes with SHA-256
`93a5149b409872900b4ead28f98379730e302363dacd1f1ca1fb1a424cc34ddc`.
The paired GUI files have payload CRC32 49ec135c. The SH-4 image occupies
8,262,884 bytes. All 69 retained distribution files including the game readers
match the previous release reference. The reader input digest is unchanged.

The SH-4 candidate passed 1,556 production admission checks. The boot
harness passed eight full GUI loads and two double-corruption refusals
on FAT32 and exFAT. The storage gate passed 207 cases and the capture
fixtures passed 16 filesystem and format handoffs. The host player checked
the six bundled conversions across multiple loops, independent predictor
closure, cancellation, cache cleanup and return to Ogg. A two-thread
fixture queued 256 polls in each codec with no extra card reads or stream
restarts. The exact phase timings above are replayed by the display tests.
The media checks decoded all 16 UEFA pages and the prototype clip, and
exercised installation and offline reuse of the Redline screenshot.
This evidence does not establish AICA sound quality or console throughput.
