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

The six menu songs ship in /KUI/apps/music/ as mono 22,050 Hz Yamaha
ADPCM. K-UI reads each complete file into RAM once and sends the encoded
samples to the AICA. The header shows **ADPCM** during playback. No conversion
step or manual codec selection is needed. The music setting still controls
whether music plays.

| File | Song | Duration | File bytes |
| --- | --- | ---: | ---: |
| `menu-aica.wav` | After Hours | 24.00 s | 264,658 |
| `neon-circuit-aica.wav` | Neon Circuit | 19.20 s | 211,738 |
| `orbital-drift-aica.wav` | Orbital Drift | 24.00 s | 264,658 |
| `midnight-vector-aica.wav` | Midnight Vector | 17.45 s | 192,494 |
| `chrome-horizon-aica.wav` | Chrome Horizon | 21.33 s | 235,258 |
| `harbor-lights-aica.wav` | Harbor Lights | 60.00 s | 661,558 |

The six files occupy **1,830,364 bytes (1.75 MiB)** in the music cache.
The old Ogg rotation used 717,978 bytes plus a 393,231-byte decoder arena.
The new rotation uses 719,155 additional bytes. No Vorbis workspace is
needed until an Ogg is loaded. Both callback buffers are 64 KiB each.
The audio thread has a separate 32 KiB stack. KOS and AICA stream buffers
are separate from the file cache.

## Reproducing the loops

The build packages the checked-in ADPCM files after checking their sizes,
SHA-256 and CRC32 against [manifest.json](manifest.json). To reproduce
them from the original PCM generators with Python's standard library, run

```sh
python3 tools/generate_menu_music.py --directory build/menu-audio --adpcm
make build/music-asset-check
python3 tests/test_music_assets.py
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

The player looks for the ADPCM file first, then the corresponding Ogg
and finally the original 1.5 PCM WAV if present. For example, After Hours
uses `menu-aica.wav`, `menu.ogg`, then `menu.wav`. The next format is
tried only if the preferred file is missing. A damaged song leaves the
previous song playing. Selecting a bundled filename in the browser uses the
same menu slot. Old files can stay on the SD card.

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
Cached switches need no allocation or card access. In Music, Y stops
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
cycle them 100 times through one arena without allocation or card access, check
each switch's stream content, release the arena when the last Ogg is replaced or
evicted, alternate Ogg and WAV replacements at every mutex-release boundary, and
play the 1.5 WAVs when the Oggs are absent.
Actual audio continuity during navigation/capture and controller responsiveness
still need the focused console checks in
[apps-round-three.md](../../docs/apps-round-three.md). Available RAM alone does
not establish zero CPU or throughput cost. No new boot disc is required.
