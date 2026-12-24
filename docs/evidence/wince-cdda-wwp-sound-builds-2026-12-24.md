<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Other sound DLL builds on World Party's kernel (24 Dec 2026)

Static comparison of privately supplied kernels and disc DLLs. Only hashes,
addresses and sizes are recorded. Nothing here has run on a console.

Several Windows CE kernels carry World Party's `nk.exe` and `coredll.dll`
([contract](world-party-kernel-contracts-2026-10-15.md)) with another build of
the sound DLLs. Their `dsound.dll` and `sndcore.dll` are builds of the same
source as World Party's ([contract](world-party-sound-contracts-2026-10-15.md)).

## Build `ARCADE_HITS_2`

Kernels: Midway's Greatest Arcade Hits 2 US (`1e092410c41e`, the reviewed one),
NFL Quarterback Club 2001 US (`70202952058f`), and, not built for yet, Nightmare
Creatures II US (`5908b5d30c5f`) and Rainbow Six US (`f9fc0db1cda9`). In all four,
the three sound DLLs are equal apart from relocation.

| Input on Greatest Arcade Hits 2's disc | Bytes | SHA256 |
|---|---:|---|
| DSOUND.DLL | 32,851 | `210d324e9ddc1c20d10e13bbef56c1233c9ad2d71816a0fafceb52c22d2ee8f6` |
| SNDCORE.DLL | 20,052 | `1e63539b9b990590a261794c2da223ac97dc400e31930d9b434b3c1996062356` |

The disc copies' whole `.text` equals the ROM's after their relocations: 0 of
27,648 and 0 of 15,872 bytes differ.

### DSOUND against World Party's

| World Party's RVAs | Here | Halfwords compared | Different |
|---|---|---:|---:|
| `0x16e8`-`0x2358` | the same | 1,422 | 0 |
| `0x2654`-`0x50f8` | 0x1c lower | 4,938 | 0 |

Every instruction in those ranges is equal, and so is every constant it loads
or, for an address inside the module, the place it means. They hold
DirectSoundCreate, the device methods, the callback at `0x1d64`, the active-mask
acknowledgment, the sweep and the owner-slot clear; and the buffer methods,
Stop, GetStatus, the stereo cleanup, the owner release and the callback's stop
branch. So the device and buffer field offsets, the lock order and the stop
sequence of World Party's contract hold here unchanged.

What differs: a 28-byte helper at `0x2358` is gone and its callers up to
`0x2628` do its work themselves; three small wrappers after `0x50f8` are placed
elsewhere; one import thunk is gone; the method tables come in another order.

- Object holder `0x810c` (World Party `0x8110`), found by the same instructions.
- Device methods at `0x112c`, with World Party's targets.
- Buffer methods at `0x11dc`: `29e0, 5764, 2b60, 2c4c, 2c94, 2ddc, 2e40, 2e4c,
  2e70, 2e7c, 1d40, 2f0c, 30a4, 3370, 349c, 34f4, 37c4, 3920, 39cc, 3ae0, 16e4`.
- EnterCriticalSection and LeaveCriticalSection imports stay at `0x801c` and
  `0x8020` (COREDLL ordinals 4 and 5).

### Witnessed code

32 bytes each, free of relocations, equal in the disc copy and the ROM.

| Entry | RVA | CRC32 | World Party's |
|---|---|---|---|
| DSOUND Create | `0x16e8` | `a2f5e2c9` | equal |
| DSOUND CreateBuffer | `0x1ad4` | `34718dd9` | equal |
| DSOUND Play | `0x30a4` | `eee481b4` | equal code, moved |
| DSOUND SetPosition | `0x3370` | `4f8e5e6b` | equal code, moved |
| SNDCORE DllEntry | `0x10d8` | `5ba8b52b` | equal |
| SNDCORE FInit | `0x11c8` | `69fe7f3f` | `8303faf9`: the function has one call fewer, so its constants lie closer |
| SNDCORE Release | `0x12b8` | `53f228af` | equal code, moved |

SNDCORE exports the same 72 entries. Besides FInit, one short
routine near `0x17b8` is scheduled differently. The player calls none of SNDCORE directly.

### WSEGACD

Another build than World Party's, with the section sizes of Armada's. Against
Armada's its instructions are equal; one pointer pair in a constant table and
the debug strings differ. The reader answers its GD commands as it does for
Armada, and reports the playing state as World Party's reader does, which is
what the hardware reports.

## Checks

`tools/wince_cdda_wwp_kernels.py` compares each kernel's sound DLLs with the
reviewed kernel of its build, then reads the section sizes, method tables,
object holder and code CRCs of `include/kui/wince_cdda_wwp_sound.h` from the
kernel itself. World Party's own values pass the same check.

## Build `URBAN_CHAOS`

Kernels: Urban Chaos US (`10a7d074a115`, the reviewed one) and Spirit of Speed
1937 US (`c625a8811ab2`); their three sound DLLs are equal apart from
relocation. Both discs carry the same copies, whose `.text` equals the ROM's
after relocation:

| Input | Bytes | SHA256 |
|---|---:|---|
| DSOUND.DLL | 33,363 | `cd10b909958f5c1532b59a1370525ec5f295638e2c8e1f5b1898ac9c21f32d1c` |
| SNDCORE.DLL | 20,052 | `d9be26b2258794c92425d4016b0693dce2e4507793cfb5f05b4558bd18a9e219` |

- **DSOUND** is World Party's, instruction for instruction at the same
  addresses. Only the device method tables come in another order: the device's
  own is at `0x117c` (World Party `0x112c`). The rest is the link date.
- **SNDCORE** has the sizes, FInit window and Release address of
  `ARCADE_HITS_2`'s; one short routine near `0x17b0` is scheduled as in World
  Party's.
- **WSEGACD** is World Party's except for its link date.
