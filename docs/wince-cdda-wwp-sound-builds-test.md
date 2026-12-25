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

## Nightmare Creatures II and Rainbow Six

Both US kernels (`5908b5d30c5f`, `f9fc0db1cda9`) have the `ARCADE_HITS_2` sound
build. Neither is in this round: Nightmare Creatures II's disc has 89 tracks,
more than the 64 slots of the map in these readers and in K-UI, and Rainbow Six
has very little memory. Both have a record and a module since 25 Dec 2026
([record](wince-cdda-four-us-games-test.md)).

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

## Five Japanese games with short CD audio (25 Dec 2026)

**Status: modules built and host checked at `886c84416886`, not delivered. Console:
not run.** Part of roadmap step S15 (the Giant Killers group's kernels at hand).

All five kernels have World Party's `nk.exe` and `coredll.dll` with exactly Bang!
Gunship Elite's sound build. Derived values:
[evidence](evidence/wince-cdda-wwp-short-audio-kernels-2026-12-25.json).

| Module (`886c84416886`, 137,716 bytes each) | Game | Tracks (seconds) | Payload CRC | SHA-256 |
|---|---|---|---|---|
| `ce-cdda-984f72230b9a.kui` | Yukigatari (T37909M) | 5 (8.5 to 11.8) | `B88457A7` | `ff47db9d5a4846d6...` |
| `ce-cdda-5699fcb655cc.kui` | Princess Maker Collection (T44801M) | 1 (11.6) | `1B17439F` | `d0b86fd8112658aa...` |
| `ce-cdda-dc2f24752b00.kui` | Yoshia no Oka de Nekoronde (T18704M) | 1 (27.7) | `D91DBCB4` | `1fe9d669f11b2ace...` |
| `ce-cdda-7e3b1ca3c85b.kui` | Evangelion Type C (T35102M) | 1 (10.8) | `4FB549DE` | `49475f2e79bdc321...` |
| `ce-cdda-8a9eda461202.kui` | Evangelion Type E (T35101M) | 1 (10.8) | `F736FF09` | `8e8a5b90933390df...` |

**Only Yukigatari's program plays CD audio.** The other four never send a play request
([record](evidence/wince-cd-audio-requests-2026-12-25.md)), so their modules have nothing
to play and need no console test. The same reading covers some games of the earlier
rounds (Urban Chaos, StarLancer, Miss Moonlight and others).

Their bootstrap 2 has no play-history recorder, and run on the host it writes only its
own last kilobyte. The modules pass the linked checks, and `test-wince-packaged-prepare`
passes with each module and its real kernel under this source and the installed K-UI's
(930,759 to 931,353 checks). The group's tests run for all 31 kernels.
