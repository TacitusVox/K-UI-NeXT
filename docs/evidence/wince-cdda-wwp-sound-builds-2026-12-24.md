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
NFL Quarterback Club 2001 US (`70202952058f`), Hello Kitty no Waku Waku Cookies
JPN (`76f0d197dc6b`), Rainbow Six US (`f9fc0db1cda9`) and Nightmare Creatures II
US (`5908b5d30c5f`). In all five, the three sound DLLs are equal apart from
relocation. Only Greatest Arcade Hits 2's disc carries copies of them; in the
others' file lists there is none.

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

## Build `NET_DE_PARA`

Kernel: Net de Para JPN (`6f6a72907071`). Nothing in it is new, only the
pairing: DSOUND and WSEGACD are World Party's and SNDCORE is `ARCADE_HITS_2`'s,
each word for word apart from relocation, link dates included. The disc's file
list has no copy of the sound DLLs, so the ROM's are the ones it runs.

## Build `SNO_CROSS`

Kernel: Sno-Cross Championship Racing US (`b68a732a30ce`). The disc copies'
`.text` equals the ROM's after relocation:

| Input | Bytes | SHA256 |
|---|---:|---|
| DSOUND.DLL | 33,363 | `9b5b393266b5f0bdefbc8c8abc409cc34482659b4e13b0556da6d46ed53e4083` |
| SNDCORE.DLL | 20,052 | `5921d374184ff52e67bd54088d52f6ec5f6291a475c0055059421311c828bc63` |

- **DSOUND** is World Party's, instruction for instruction at the same
  addresses. Only the method tables come in another order (the device's own at
  `0x1194`, the buffer's at `0x11dc`, both with World Party's targets) and the
  link date differs.
- **SNDCORE** is `URBAN_CHAOS`'s and **WSEGACD** World Party's: only SNDCORE's
  link date differs.

## Build `GUNSHIP_ELITE`

Kernels: Bang! Gunship Elite US (`e6f4e1b3830e`, the reviewed one) and Miss
Moonlight JPN (`e4a4e5f9e588`); their three sound DLLs are equal apart from
relocation. Both discs carry the same copies, whose `.text` equals the ROM's
after relocation:

| Input | Bytes | SHA256 |
|---|---:|---|
| DSOUND.DLL | 33,363 | `5a8c94b3015b0fb902b1b57499dad4515d8e281d373801c1e9f39d6f373dcea7` |
| SNDCORE.DLL | 20,052 | `42164c12674ff92e455e777a3de320e4645076ed992d3db65c2a4e44209af031` |

**Play is not World Party's here.** Of the 21 DSOUND functions the player calls
or depends on, 20 are the same. Play (`0x30c0`) has the same instructions of its
own, but the volume routine it ends in (`0x3570`) is longer, which also moves
everything after it `0x18` later.

The routine sets the two levels of the sound processor's port mixer
(`SndSetPortMixer`), then the volume. A buffer with mixer levels of its own
(field `0x120`) gets those in both builds. For every other buffer it depends on
three things: whether it has a 3D interface (field `0x13c`), a field `0x12c`,
and whether the caller forces the setting, as Play does.

| Buffer | World Party | Here |
|---|---|---|
| no 3D interface, forced | mixer 0, 15 | the same |
| 3D interface, `0x12c` nonzero, forced | mixer 0, 15 | the same |
| 3D interface, `0x12c` zero, forced | mixer left alone | mixer 15, 0 |
| not forced | mixer left alone | the same |

Field `0x13c` is written only when a program asks a buffer made with
`DSBCAPS_CTRL3D` for its 3D interface. The player makes its buffer with flags
`8` and never asks, so its Play takes the first row, which is unchanged. This
was read in the code. No console has run this pairing.

SNDCORE is World Party's except for its link date, and WSEGACD is World Party's.

Atari Anniversary Edition US carries these two disc copies too, beside a ROM
with World Party's DLLs. Its record names the ROM's, so a copy loaded from the
disc is refused and the game runs without CD music. Which one it loads is
not known.

## Build `KISS_PSYCHO_CIRCUS`

Kernel: KISS Psycho Circus: The Nightmare Child US (`0fe894cfd697`). SNDCORE and
WSEGACD are `ARCADE_HITS_2`'s, word for word apart from relocation. The disc's
file list has no copy of the sound DLLs, so the header gives the size of a disc
copy's `.reloc` as 0, which admits none.

**DSOUND's Play is not World Party's here either.** Again 20 of the 21 functions
are the same, at World Party's addresses up to Play, `0xc` lower after it and
`0xc` later after the volume routine. Play differs in two ways, both read to
their end:

1. Its volume routine (`0x3564`) is `GUNSHIP_ELITE`'s, above.
2. It does not wait for the sound processor. World Party's Play starts the port,
   then calls `SndPortPlayWait`, which polls the processor's playing byte, and
   only then marks the buffer as playing. This DSOUND marks it at once and does
   not import that function (65 imports against 66, no other difference).

What the missing wait can do: a position read right after Play may still be the
one from before the start. At worst the player takes it for a jump and stops,
refills and starts the buffer once more, its ordinary recovery. Worms
Armageddon's Play has no such wait either, and the same player runs its music on
the console. That is the reason to expect it to work here, not a proof: this
pairing has not run. Stop still waits (`SndPortStopWait`), and the player's stop
sequence depends on that one.

## How the builds were compared

`tools/wince_cdda_wwp_kernels.py` compares each kernel's sound DLLs with the
reviewed kernel of its build, then reads the section sizes, method tables,
object holder and code CRCs of `include/kui/wince_cdda_wwp_sound.h` from the
kernel itself. World Party's own values pass the same check.

`tools/wince_sound_build_compare.py REFERENCE.BIN KERNEL.BIN` compares a build
with World Party's function by function: the 21 DSOUND functions the player
calls, waits for or depends on, each followed through everything it calls. "The
same" means every instruction is equal and every constant and branch means the
same: an equal number, the same import, the same function again or an address in
the module's data. Its results:

| Build | The same | Differs | Imports |
|---|---:|---|---|
| `ARCADE_HITS_2` | 21 | - | 65, without `SndSetMasterVolume` |
| `URBAN_CHAOS` | 21 | - | the same 66 |
| `NET_DE_PARA` | 21 | - | the same 66 |
| `SNO_CROSS` | 21 | - | the same 66 |
| `GUNSHIP_ELITE` | 20 | Play | the same 66 |
| `KISS_PSYCHO_CIRCUS` | 20 | Play | 65, without `SndPortPlayWait` |

The tool cannot admit a function that differs. The two were admitted by reading
them, as described above.
