# Original K-UI menu music

These are the five original K-UI compositions made for TPMJB with Codex
assistance. They use synthesized notes/percussion and no external recordings,
samples or sound banks. The maintainer authorized their reuse in independent
K-UI. The original [music permissions and composition record](https://github.com/TPMJB/K-UI_DS/blob/2a5309298dde8fb100da1e2e4e10517695c9780f/applications/launch_app/music/README.md)
allows use, modification and redistribution of the musical material/recordings
without additional restrictions or attribution requirements to the extent
rights exist in that generated material.

`original_generator.py` is an exact copy of the independently authored
[`utils/generate_menu_music.py`](https://github.com/TPMJB/K-UI_DS/blob/2a5309298dde8fb100da1e2e4e10517695c9780f/utils/generate_menu_music.py)
at revision `2a5309298dde8fb100da1e2e4e10517695c9780f`. The first soundtrack was
introduced in [`afa3767a`](https://github.com/TPMJB/K-UI_DS/commit/afa3767ac5a6c8f9e79cf61ca2ba894ee3d6fb23),
and the playlist expanded in [`7d5b4477`](https://github.com/TPMJB/K-UI_DS/commit/7d5b4477a9d4f8ea406c6ec58d590f6eaafa770a).
The selected generator code is reused under this project's GPL-3.0-only terms
at the maintainer's direction. No DreamShell player, module or binary is copied.

The rotation's sixth song, **Harbor Lights**, is K-UI NeXT's own original
one-minute piece from `tools/generate_music_demo.py`. It began as the 1.5
update's larger-file playback sample; see [its record](demo.md) for provenance
and terms. It joined the rotation after 1.5, so it has no legacy PCM fallback.

## Bundled soundtrack

The 20 menu songs ship in /KUI/apps/music/ as mono 22,050 Hz Yamaha
ADPCM. K-UI reads a complete file into RAM before playing it and sends the encoded
samples to the AICA. The header shows **ADPCM** during playback. No conversion
step or manual codec selection is needed. The music setting still controls
whether music plays.

In **Settings → Appearance**, use Left/Right on **Soundtrack** to choose
NeXT (the default), Classic or All. **Playback** offers Sequential,
Shuffle and Repeat one. Press Start to apply. Preview only changes visuals.
The default combination writes the original theme record format. If you
plan to downgrade, apply NeXT and Sequential first so older builds can read
the current theme.

### NeXT

These eight original pieces run for a combined 15 minutes 35 seconds.
The scores and synthesizers are in `tools/generate_next_music.py`.
Decoded loudness measured between −21.1 and −20.7 LUFS.

| File | Song | Duration | File bytes |
| --- | --- | ---: | ---: |
| `midnight-express-aica.wav` | Midnight Express | 120.00 s | 1,323,058 |
| `shibuya-rain-aica.wav` | Shibuya Rain | 110.00 s | 1,212,808 |
| `electric-summer-aica.wav` | Electric Summer | 105.00 s | 1,157,682 |
| `last-train-home-aica.wav` | Last Train Home | 120.00 s | 1,323,058 |
| `satellite-dreams-aica.wav` | Satellite Dreams | 135.00 s | 1,488,434 |
| `neon-coast-aica.wav` | Neon Coast | 115.00 s | 1,267,934 |
| `circuit-breaker-aica.wav` | Circuit Breaker | 100.00 s | 1,102,558 |
| `blue-hour-aica.wav` | Blue Hour | 130.00 s | 1,433,308 |

Six more songs joined NeXT on 26 December 2026, 13 minutes 37 seconds
together. The owner supplied them already encoded; no recording or generator
is kept in this repository, and their loudness was not measured here. Two
have an odd number of sample bytes and end in one pad byte, which is not
played.

| File | Song | Duration | File bytes |
| --- | --- | ---: | ---: |
| `breakwater-aica.wav` | Breakwater | 129.00 s | 1,422,284 |
| `player-two-aica.wav` | Player Two | 128.00 s | 1,411,258 |
| `rain-check-aica.wav` | Rain Check | 125.00 s | 1,378,184 |
| `afterimage-aica.wav` | Afterimage | 145.00 s | 1,598,684 |
| `daybreak-run-aica.wav` | Daybreak Run | 151.00 s | 1,664,834 |
| `glass-elevator-aica.wav` | Glass Elevator | 139.00 s | 1,532,534 |

### Classic

| File | Song | Duration | File bytes |
| --- | --- | ---: | ---: |
| `menu-aica.wav` | After Hours | 24.00 s | 264,658 |
| `neon-circuit-aica.wav` | Neon Circuit | 19.20 s | 211,738 |
| `orbital-drift-aica.wav` | Orbital Drift | 24.00 s | 264,658 |
| `midnight-vector-aica.wav` | Midnight Vector | 17.45 s | 192,494 |
| `chrome-horizon-aica.wav` | Chrome Horizon | 21.33 s | 235,258 |
| `harbor-lights-aica.wav` | Harbor Lights | 60.00 s | 661,558 |

The six originals occupy **1,830,364 bytes** together. K-UI adjusts the
gain of each Classic ADPCM track during playback, capped at full volume.
The original recordings are unchanged. Custom songs keep the user's gain.

### Playback memory and transitions

A NeXT rotation normally retains the playing track and the next one.
The largest pair totals 2,921,742 bytes. The file cache also accounts for
Classic tracks, a retained custom selection and in-flight files, up to 8 MiB.
It protects both the audible and already queued songs. The audio thread has
a 32 KiB stack and two aligned 14 KiB ADPCM buffers. Mono playback skips
the stereo separation buffer. The AICA reserves a separate 28 KiB ring.
Switching to PCM16 or Vorbis allocates larger buffers for that stream.

The worker preloads while idle. The callback splices validated ADPCM tracks
in RAM without reopening the channel. The UI and gain change at the estimated
audible boundary, after the preceding audio in the ring has played. During
an exclusive job, playback rotates through ready tracks in the chosen set
or loops the only one available. The worker can fetch new songs once free.
Custom and legacy Ogg or PCM selections loop individually.
At zero volume the stream and idle preloads stop. Restoring volume restarts
an auto-muted ADPCM track at its beginning. An explicit Stop stays stopped.

## Reproducing the loops

The build packages the checked-in ADPCM files after checking their sizes,
SHA-256 and CRC32 against [manifest.json](manifest.json). To reproduce
the Classic tracks with Python's standard library and check all packaged tracks, run

```sh
python3 tools/generate_menu_music.py --directory build/menu-audio --adpcm
make build/music-asset-check
python3 tests/test_music_assets.py
```

Rebuilding NeXT also needs NumPy and SciPy on the build host. The optional
test regenerates all 14 recordings and compares the exact encoded bytes.

```sh
python3 tools/generate_next_music.py --directory build/menu-audio --adpcm
KUI_REBUILD_NEXT_MUSIC=1 python3 tests/test_music_assets.py
```

The encoder runs on the build host. It packs two samples per byte, earlier
sample first in the low nibble. The final unpaired sample of Midnight Vector
is omitted. Edge fades and a short correction at the tail return the decoder
to its starting state so the same stream can loop continuously. The player
checks each song's size and CRC32 as it loads, including the 58-byte Yamaha
WAVE header. To replace a built-in recording, update the corresponding
manifest entry and the size and CRC32 in `src/apps/music_adpcm.h` together.

The legacy Ogg recordings are still in the repository. The generator's
`--ogg` option uses FFmpeg/libvorbis quality 5 with bitexact output.
FFmpeg 6.1.1 with libvorbis 1.3.7 on Ubuntu 24.04 reproduces those files.

## Playback and older cards

If all eight NeXT tracks are missing or damaged, the player tries Classic.
For Classic, it looks for the ADPCM file first, then the corresponding Ogg
and finally the original 1.5 PCM WAV if present. For example, After Hours
uses `menu-aica.wav`, `menu.ogg`, then `menu.wav`. The next format is
tried only if the preferred file is missing. A damaged song leaves the
previous song playing. Selecting a bundled filename in the browser uses the
same menu slot. Old files can stay on the SD card.

The browser sorts folders first and hides duplicate bundled formats.
Press R to rescan after changing cards or files. A folder that exceeds
2,048 entries or 28 KiB of names falls back to card order.

The Music browser accepts custom mono and stereo **Ogg Vorbis** and
**PCM16 WAV** songs at 8–44.1 kHz. The file limit is 6 MiB for custom
songs and 2 MiB for bundled songs. The 8 MiB cache budget includes temporary
allocations during replacement. Idle preloading can fill the other slots.
Inactive tracks can be evicted. The selected track stays available while
another file loads. A missing track drops out of L/R rotation until
reloaded or the cache is cleared.

All cached Ogg files share one decoder arena. Validating a new Ogg can
temporarily require a second arena. The service thread plays the selected
track from RAM while the I/O worker reads a replacement in 32 KiB chunks.
Cached switches need no card access. In Music, Y stops
playback and retains the cache. X then A clears the cache. Ripper Y still
runs Verify. The startup cue, audio CDs and in-game music use their existing
paths.

On Home and Ripper, L/R select the previous or next song. The selected
custom track joins that rotation. A cached song can start during a rip.
Uncached requests wait until the storage worker is free.

The music RAM report gives the current cache size, bytes being loaded,
combined peak, and allocation and release counts. The peak is historical.
It stays high after memory has been released. The main RAM display counts
unused heap space as available. Muting or stopping retains cached music.

The Music Player demos in `/Music` are separate custom versions of Harbor
Lights. See [demo.md](demo.md) for their provenance.

The backend follows the pinned upstream KallistiOS
[stream implementation](https://github.com/KallistiOS/KallistiOS/blob/fcfa7d869471591ca1c777543261a7bfea7cb726/kernel/arch/dreamcast/sound/snd_stream.c)
and [public API](https://github.com/KallistiOS/KallistiOS/blob/fcfa7d869471591ca1c777543261a7bfea7cb726/kernel/arch/dreamcast/include/dc/sound/stream.h).
In that revision callback lengths are bytes despite the header's sample wording;
stream destruction waits for outstanding DMA. Host tests cover these contracts,
buffer lifetime, cache bounds, malformed files, volume and cancellation.
The [cache audit](../../docs/evidence/m15-music-cache-host-2026-09-23.json)
additionally checks actual wrapped allocation/free calls through 1,000 cached
switches, 300 custom replacements plus 300 failed replacements, and sixteen
swaps reaching the exact 8 MiB staging limit. All file allocations are released
on shutdown in both host paths. These tests do not prove the absence of a leak
elsewhere in the console's audio stack; a report from the owner's ongoing run
is still needed to compare its live cache and heap values.
The audit also reproduced a separate use-after-free race: a Resume control
could run between releasing the previous custom song and selecting its
replacement. Custom replacement now publishes the new file and playable loop
under one audio lock. A deterministic control call at every mutex-release
boundary reproduced the failure under ASan before this fix and passes afterward
through sixteen custom replacements. That finding does not explain a rise in
retained cache size by itself. Later host tests load the legacy Oggs,
cycle them 100 times through one decoder arena without new file reads, check
each switch's stream content, release the arena when the last Ogg is replaced or
evicted, alternate Ogg and WAV replacements at every mutex-release boundary, and
play the 1.5 WAVs when the Oggs are absent.
Actual audio continuity during navigation/capture and controller responsiveness
still need the focused console checks in
[apps-round-three.md](../../docs/apps-round-three.md). Available RAM alone does
not establish zero CPU or throughput cost. No new boot disc is required.
