# K-UI: the menu music starts on time after the splash

Owner, 19 December 2026: "my perceived menu music problem was actually
just the music being delayed on startup, and every time you did
something, it delayed the start of the music further. Fix the Splash
music please."

## Cause (host, code reading)

At start-up the first menu song (a bundled ADPCM file, 1.1 to 1.5 MB) is
read in the I/O worker's idle passes (`music_idle_work`,
`src/dreamcast/main.c`). Two things delayed it:

1. `music_preload_cancelled` stops the read at the next 32 KiB chunk
   when a foreground action arrives, so the action gets the card at
   once. `cache_path` (`src/apps/music.c`) then freed every byte read,
   and the next idle pass started the song from its first byte. Each
   action therefore pushed the music back by the whole read so far.
2. The idle pass read a song only after Games' hover, layout, flow, art
   and selection work had nothing left. Entering Games straight from the
   splash put all of that card work ahead of the first song.

Both orders predate Main's 17 December soundtrack change (`9321c16d`).
That change made the first NeXT song a 1.1 to 1.5 MB file, which made
the delay long enough to notice.

## Fix

- `26589805`: a cancelled read of a bundled ADPCM song keeps its buffer,
  offset and running CRC. The next preload of the same file (same size
  and first cluster) seeks there and reads only the rest; the whole-file
  CRC still checks it. Another song's load, a failed read, the cache
  release before a launch and shutdown free the held bytes, which stay
  counted in `loading_bytes`. Host test: `resume_cancelled_read` in
  `tests/test_music.c`.
- `080868ab`: while no song has loaded and one is asked for (start-up,
  or after a launch freed the songs), its read runs before Games'
  background card work in each idle pass. A foreground action still
  cancels it at once. Songs preloaded while one plays keep the old
  order.

The start-up sequence, splash and chime timing do not change. No reader
changes: the reader-inputs digest is unchanged.

## Delivery

K-UI `080868ab4032` (4,021,948 bytes, SHA-256 `61f849db…027ea`, payload
CRC32 `9bda5f85`), delivered 18 December 2026, 19:01 CST, as
`KUI-splash-music-18DEC2026-1901-CST-080868ab4032.zip` (5,915,283 bytes,
SHA-256 `e80f1100…76279`). Evidence:
[evidence/kui-splash-music](evidence/kui-splash-music/).

Host checks: `make build/test-music` and `build/test-music-thread` PASS;
`check_gui_lines.py` PASS; SH-4 SCI2 GUI link PASS; `verify-gui` 1,556
checks on the stage with the merged reader. Not run: a review pass, and
no console run yet.

Console checks asked for: B at the splash then straight into Games;
the same while doing actions; the splash played out; and one control,
Re-Volt US with CD music (an ordinary SD launch, which now also frees a
held partial song).

## Console result, 19 December 2026

[console, owner] "Music starts right away now, accept." K-UI
`080868ab4032` is accepted as the installed K-UI.
