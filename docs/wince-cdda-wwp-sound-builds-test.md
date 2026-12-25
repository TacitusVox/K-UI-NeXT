<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music round 5: other sound DLL builds on World Party's kernel (24 Dec 2026)

**Status: test build `c8991ff114b6`, host checked only. Console: not run.**
Roadmap steps S14 (its music groups' first two games) and S13 (two of its games)
([roadmap](wince-roadmap.md)).

Kernels with World Party's `nk.exe` and `coredll.dll` and another build of the
sound DLLs. A kernel's record names its build
(`include/kui/wince_cdda_wwp_sound.h`), and the reader stays World Party's.
Review: [sound builds](evidence/wince-cdda-wwp-sound-builds-2026-12-24.md).
Derived values: [kernels](evidence/wince-cdda-wwp-sound-build-kernels-2026-12-24.json).

| Module | Game | Sound build | CD music tracks | Payload CRC | SHA-256 |
|---|---|---|---:|---|---|
| `ce-cdda-1e092410c41e.kui` | Midway's Greatest Arcade Hits 2 (US, T-9714N) | `ARCADE_HITS_2` | 26 | `C9285D63` | `be8bb0c96fa17038...` |
| `ce-cdda-70202952058f.kui` | NFL Quarterback Club 2001 (US, T-8115N) | `ARCADE_HITS_2` | 1 | `0A95EA84` | `1e22ab69b96044f0...` |
| `ce-cdda-10a7d074a115.kui` | Urban Chaos (US, T36810N) | `URBAN_CHAOS` | 1 | `4A8F54A8` | `1fea8ff0246ae16f...` |
| `ce-cdda-c625a8811ab2.kui` | Spirit of Speed 1937 (US, T-8118N) | `URBAN_CHAOS` | 4 | `2D588A36` | `2baf53ab5b6abaa3...` |

Each module is 136,052 bytes. Delivered: `KUI-WinCE-CD-Music-Four-US-Games-24DEC2026-1523-CST-c8991ff114b6.zip`
(326683 bytes, SHA256 `c4c340b11e8f0084cfc1809f12dfff0874fd4c5760fa379d000b9403250c49b7`).
Four added files; no K-UI and no other reader changes.

Console, 24 Dec 2026: Midway's Greatest Arcade Hits 2 stops on a read into video
memory that every reader refused. Admitted since, not yet run again
([record](wince-vram-stream.md#ordinary-reads-into-video-memory-25-dec-2026)).

## Nightmare Creatures II

The US kernel (`5908b5d30c5f`) has the `ARCADE_HITS_2` sound build, but the disc
has 89 tracks. K-UI gives a CD music reader a map of 64 slots and refuses the
disc before the reader starts, and the reader's own map has 64 too. It needs the
larger map (roadmap F4) in both, so a K-UI build; no module is delivered for it.
Rainbow Six US (`f9fc0db1cda9`) has the same sound build and RAM that ends at
`0x8c500000`: 512 KiB is a large share of its memory. It is left for later.

## Gates

- **Existing readers.** All 24 Windows CE recipes, built from `c8991ff` with the
  label `cecompare000`, match the payload digests recorded for main in
  [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt).
- **The modules.** The linked instruction, loader layout, call and stream checks
  pass with each `--wwp-kernel`.
- **K-UI admission.** `test-wince-packaged-prepare --kernel` with each module and
  the owner's kernel, raw and 2048-byte DATA, under this source and the installed
  K-UI's (`90dc5a7618f5`): 921,187 to 921,295 checks each.
- **Host.** `test-wince-cdda-wwp-group` (18 kernels; the sound binder runs with
  each build's values), the Worms and Bust-A-Move 4 groups,
  `test-wince-runtime-families` and `test-armada-ce-excerpt` pass.
- **Startup.** Each game's program imports `dsound.dll` directly. Greatest Arcade
  Hits 2's games are DLLs that its menu loads, so one process owns the sound.
- **Not run:** the console, and the games' own executables. None of the four was
  in the data session of 19 Nov 2026.
