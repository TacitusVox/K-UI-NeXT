<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music round 3: Worms Armageddon's group, Sega Rally 2 (US) (24 Dec 2026)

**Status: test build `52210230fbb2`, host checked only. Console: not run.**
Roadmap step S11 ([roadmap](wince-roadmap.md)), first half: Worms
Armageddon's CD music adapter on its other kernels, in the pattern of
[World Party's group](wince-cdda-wwp-group-test.md) and
[Bust-A-Move 4's](wince-cdda-bam4-group-test.md).

## The group

| Kernel | Game | State |
|---|---|---|
| `39b80e305947` | Worms Armageddon (US and PAL) | the reference, `ce-cdda-worms.kui` unchanged |
| `018e747e54e5` | Sega Rally 2 (US, MK-51019) | this build, `ce-cdda-018e747e54e5.kui` |
| `562da08daac5` | Space Griffon VF-9 (JPN) | record since 25 Dec 2026, host checked |
| `3bc1b35610c9` | NFL Quarterback Club 2000 (US, T-8101N) | record since 25 Dec 2026, with a [DirectSound build](evidence/wince-cdda-worms-sound-build-2026-12-24.md) of its own; [module](wince-cdda-four-us-games-test.md), host checked |
| `bbea2717ffdb`, `085f114ce0c7` | Sega Rally 2 (PAL) | kernels not at hand; CHD images |

Sega Rally 2 (JPN) has another `nk.exe` and DirectSound build (S15,
[below](#sega-rally-2-japan-25-dec-2026)).

## What admits a kernel

`tools/wince_cdda_worms_kernels.py --reference WORMS.BIN NAME=KERNEL.BIN
--check-header`, round 1's method with the CE 2 differences (the ROM header
is found by its structure; RAM ends at `0x8cef0000`, so the pool stays at
`0x8ce70000`). For Sega Rally 2 (US):
- `nk.exe`: 1,031 words differ, all moved by the data shift, `+0x10000`;
- `coredll.dll` (26,819 words compared), `sndcore.dll` (3,617), `dsound.dll`
  (7,401) and `wsegacd.dll` (4,880): equal apart from relocation, with no
  word explained only at an odd offset;
- the Win32 record, the callback sentinel, RAM end and OEM globals are Worms
  Armageddon's.

Derived values: [evidence](evidence/wince-cdda-worms-kernels-2026-12-24.json).

The disc also carries `DSOUND.DLL`, the same file as Worms Armageddon's disc,
and `SNDCORE.DLL` (19,297 bytes, sector 547,033). That copy was left out of the
startup bundle by its size budget, so it was not compared; its size is that of
the copy on Worms Armageddon's disc. (Until 25 Dec 2026 this page said that the
disc has no `SNDCORE.DLL`. That was wrong.) In the data session of 19 Nov 2026
the game had loaded the disc's `dsound.dll`
([session 1](wince-data-session-1.md)). Which `sndcore.dll` it runs with is not
known. The binder identifies each module on its own and takes either copy, if
the disc's is Worms Armageddon's.

Its IP.BIN has the standard bootstrap 2: from `0x3700` on it differs from
Worms Armageddon's only in the library banner, so Virtua Cop 2's scratch
repair is not needed. In the data session it sent no transfer into video
memory in the part played.

## Test build `52210230fbb2`

| Module | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-018e747e54e5.kui` | 136,340 | `BFED8EEC` | `f45cf3edc98128cd...` |

Delivered: `KUI-WinCE-CD-Music-Sega-Rally-2-24DEC2026-1504-CST-52210230fbb2.zip`
(83,106 bytes, SHA256 `07f5ed1d5230490c73fec4a3b391ed6ffa39fc0e787461dd651ff01dc6ac7a9a`).
One added file; no K-UI and no other reader changes.

## Gates

- **Existing readers.** All 24 Windows CE recipes, built from `5221023` with
  the label `cecompare000`, match the payload digests recorded for main in
  [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt).
  Main's readers are 16 bytes longer than the shipped files because of the
  launch message ([record](evidence/sci2-reader-comparison-2026-12-17/version-replay.md));
  this module has main's message too.
- **The module.** The linked instruction, loader layout, call and stream
  checks pass with `--worms-kernel SEGA_RALLY_2`. The background reader's
  worst-case stack is 512 of 2,000 bytes, as in the other groups.
- **K-UI admission.** `test-wince-packaged-prepare --worms-kernel` runs the
  production preparation with this module and the owner's kernel, raw and
  2048-byte DATA, under this source and under the installed K-UI's
  (`90dc5a7618f5`): 922,331 checks each. It refuses a kernel with one bit
  changed. Worms Armageddon's shipped module and kernel still pass.
- **Host.** `test-wince-cdda-worms-group`, `test-wince-cdda-wwp-group`,
  `test-wince-cdda-bam4-group`, `test-wince-runtime-families` and the
  checker's self-test pass.
- **Not run:** the console, and the game's own executables.

`tools/rebuild_distribution_wince.py` lists the group only once a module of it
ships, because it requires the recorded kernels and the shipped files to agree.

## Questions for the console test

With CD music On: is there music at the title and menus, does it play and
change over two stages, are speech and engine sounds right, and is there any
lag or gap against CD music Off?

## Three games with an older build of the system (25 Dec 2026)

**Status: modules built and host checked at `c6899548ce2a`, not delivered.
Console: not run.** Roadmap step S15, the "WebTV/CE2-B" part. The modules have
[SCI3](wince-sci3.md) and [the music by runs](wince-music-runs.md).

| Kernel | Game (Japan) | CD audio tracks | Its sound DLLs |
|---|---|---|---|
| `f567fb8938cc` | Kitahei Gold (T39801M) | 11 (4 to 14) | in the ROM and on the disc |
| `a77326593383` | Eisei Meijin III (T9503M) | 7 (4 to 10) | on the disc only |
| `45ffe778a6d0` | Super Producers (T14303M) | 15 (4 to 18) | on the disc only |

These kernels carry an earlier link of Worms Armageddon's Windows CE. The review
([record](evidence/wince-cdda-worms-older-build-2026-12-25.md)) found the
functions the reader and the player use unchanged but for a debug message; only
their places differ. So they are records of this group, sound profile 3, which the
installed K-UI already admits. Their records name the `dsound.dll` and
`coredll.dll` builds, whose places are in `include/kui/wince_cdda_worms_dlls.h`.
Derived values: [evidence](evidence/wince-cdda-worms-kernels-2026-12-25.json).

All three programs (`KITAHEI.EXE`, `EISEI3.EXE`, `SUPERDC.EXE`) import
DirectSoundCreate. In [data session 1](wince-data-session-1.md) Kitahei Gold and
Super Producers ran on the generic reader and had loaded the disc's `dsound.dll`.
Kitahei Gold's and Eisei Meijin III's bootstrap 2 is the standard one. Super
Producers' has the play-history recorder, whose scratch lies above this group's
pool ([list](wince-cdda-armada-group-test.md#its-bootstrap-2-writes-into-the-stream-pool)).

| Module (`c6899548ce2a`) | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-f567fb8938cc.kui` | 137,908 | `7EF71918` | `aa70301e3fcb8a29...` |
| `ce-cdda-a77326593383.kui` | 137,876 | `91C8F357` | `0811f5d0588243a4...` |
| `ce-cdda-45ffe778a6d0.kui` | 137,876 | `47F6E9DA` | `91a16d576def06bc...` |

- **The modules.** The linked instruction, loader layout, call and stream checks
  pass for each with `--worms-kernel`.
- **K-UI admission.** `test-wince-packaged-prepare --worms-kernel` with each module
  and its real kernel, raw and 2048-byte DATA: 932,701, 930,923 and 930,599 checks.
  It refuses a kernel with one bit changed.
- **Host.** The group's tests run for all six kernels (runtime admission, sound
  binder, native lease). Where the ROM has no sound DLL, the binder test uses the
  disc's form and refuses the pair when one of its witnesses changes.
- **Existing readers.** All 24 Windows CE recipes, built from `c689954` with the label
  `cecompare000`, match the payload digests recorded for `main`.
- **Not run:** the console and the games' own programs. No console run of a CD music
  module has had both sound DLLs from a disc yet; Eisei Meijin III and Super
  Producers depend on it.

**Questions for the console test,** CD music On: is there music at the title and in
the game, does it stop and change with the scene, and are the voices right? Super
Producers first: its movies are the ones the slow window was tuned on
([record](wince-slow-window-test.md)), so say whether they still run without a hang.

## Sega Rally 2 (Japan) (25 Dec 2026)

**Status: module built and host checked at `886c84416886`, not delivered. Console:
not run.** Roadmap step S15 ([record](evidence/wince-cdda-worms-sega-rally-2-jpn-2026-12-25.md)).

Kernel `26fd1b380981`, disc HDR-0010, 19 CD audio tracks (4 to 22): an earlier link of
the same system, sound profile 3. Two things were needed besides its record: its
DirectSound leaves a stopped buffer its voices, so the player's stop and start read
the buffer's state there, and it needs [the sound restart](wince-sound-restart.md) like
the US game. Its bootstrap 2 has the play-history recorder, which writes only above
this group's pool.

| Module (`886c84416886`) | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-26fd1b380981.kui` | 139,444 | `3154027C` | `8a5e018ad04addf4...` |

**Questions for the console test,** CD music On: is there music at the title, the
menus and in a race, does it change when the scene does, and do the engine, the
co-driver and the menu sounds go on after the first race is loaded? In
[data session 1](wince-data-session-1.md) the game ran on the generic reader.
