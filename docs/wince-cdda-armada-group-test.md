<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music: Armada's group, Hello Kitty Lovely Fruit Park (25 Dec 2026)

**Status: module built and host checked at `6e93738e0484`; delivered with build
`4273cae13c8c` ([all games' test](wince-cdda-all-games-test.md)). Console: not
run.** Roadmap step S11 ([roadmap](wince-roadmap.md)), second
half: Star Trek: Armada's CD music adapter on its other kernels, in the pattern
of [Bust-A-Move 4's group](wince-cdda-bam4-group-test.md). The module has
[SCI3](wince-sci3.md) and [the music by runs](wince-music-runs.md).

## The group

| Kernel | Game | State |
|---|---|---|
| `a7628c78090f` | Star Trek: Armada (US) | the reference, `ce-cdda-armada.kui` unchanged |
| `e10fc4a68442` | Hello Kitty Lovely Fruit Park (JPN, HDR-0055) | `ce-cdda-e10fc4a68442.kui` |
| `4b01a13620c9` | Wild Metal (US) | the kernel fits, the game does not use DirectSound ([below](#wild-metal-does-not-play-through-directsound)) |

Wild Metal's PAL kernel is not at hand. The survey counts it to the same class.

## What admits a kernel

`tools/wince_cdda_armada_kernels.py --reference ARMADA.BIN NAME=KERNEL.BIN
--check-header`: Bust-A-Move 4's method with Armada's US kernel as the
reference. For Hello Kitty Lovely Fruit Park:

- `nk.exe`: no loaded word differs but the ROM header pointer (data shift 0);
- `coredll.dll` (46,009 words compared), `sndcore.dll` (3,849), `dsound.dll`
  (6,249) and `wsegacd.dll` (4,956): equal apart from relocation;
- the Win32 record, the callback sentinel, RAM end (`0x8cfd0000`) and the OEM
  globals are Armada's.

Derived values: [evidence](evidence/wince-cdda-armada-kernels-2026-12-25.json).
`KUI_WINCE_CDDA_ARMADA_KERNEL=NAME` on `Makefile.armada-stream` selects the
record. The module carries a `KUICDK01` record of sound profile 1, which the
installed K-UI already admits.

The game (`OS/KITTY.EXE`) imports DirectSoundCreate and starts its movies
through Sofdec. Its disc has three CD audio tracks (4 to 6) and no sound DLL, so
the ROM's copies are used, as in Armada.

## Its bootstrap 2 writes into the stream pool

The disc's bootstrap 2 is Virtua Cop 2's: the same bytes from `0x3700` to
`0x7fd0` of IP.BIN. Its play-history recorder uses the top of the pool as its
stack and buffers ([Virtua Cop 2's record](wince-cdda-bam4-group-test.md#virtua-cop-2s-bootstrap-2-uses-the-pools-top-as-scratch)),
and without a repair the module would stop at BOOTSTRAP ALTERED STREAM SOURCE
MAP before Windows CE starts. The module therefore has the stage's repair of the
map and work pages, tied to this disc's IP.BIN by its CRC32 (`22291cb2`), as Virtua
Cop 2's module has for its own.

**This concerned other modules too.** The IP.BIN files at hand show the same
recorder on these discs. Since `6cf1ee1` the modules of the first three have the
repair as well, each for its own IP.BIN; `KUI_CE_CDDA_BOOT2_SCRATCH=0` rebuilds
the shipped ones:

| Disc (JPN) | IP.BIN CRC32 | CD music pool |
|---|---|---|
| Get!! Colonies (HDR-0071) | `423ee20c` | Bust-A-Move 4's: the shipped module has no repair; repaired since `6cf1ee1` |
| Hello Kitty: Magical Block (HDR-0070) | `6ab42c7a` | Bust-A-Move 4's: the shipped module has no repair; repaired since `6cf1ee1` |
| Hello Kitty no Waku Waku Cookies (HDR-0090) | `eca0b521` | World Party's: repaired since `6cf1ee1` |
| Virtua Cop 2 (HDR-0061) | `3f7f1c3d` | has it, console-tested |
| Super Producers (T14303M) | `047b504c` | below `0x8cef0000`, clear of the recorder |
| Sega Rally 2 (HDR-0010) | `8ccefa63` | below `0x8cef0000`; an older form of the recorder with the same addresses, not read closely |

Also on Kitty GP (`df345ff4`), Sekai Fushigi Hakken Troia (`d40a2446`), Hundred
Swords (`d4a29994`, `6d76fc2a`), Marionette Company (`6450a759`), Morita no
Saikyo Reversi (`133c5ce9`) and Shougi (`af26f088`), Super Robot Wars Alpha
(`03d68c77`) and Daisessen (`276a66dd`), which have no CD music module. Get!!
Colonies', Magical Block's and Waku Waku Cookies' recorder differs from Virtua Cop
2's in one byte (the final FPSCR value, `0x60f8`) and two build dates. Neither of the first two has been
played with CD music On ([record](wince-cdda-bam4-group-test.md)); from the code,
both modules should stop where Virtua Cop 2's first one did.

Discs with the standard bootstrap include Kitahei Gold, Eisei Meijin III, Net de
Para, Miss Moonlight, Space Griffon VF-9, Puzzle Bobble 4, Marionette Company 2
and Wild Metal (US).

## Wild Metal does not play through DirectSound

Wild Metal's kernel would fit the group (data shift `0x200000`, all DLLs equal),
but there is nothing for the player to bind:

- Its program, `wmc_d6.exe` in the kernel ROM, imports no `dsound.dll`, no
  waveOut function and no LoadLibrary or GetProcAddress. The DirectSound
  identifiers in it are never used.
- It sends its sounds and music as MIDI: `midiOutOpen`, `midiOutLongMsg` and
  `midiOutShortMsg` of `CEMM.DLL`, which hands them to `SEGAMIDI.DLL` and that to
  the MIDI ports of `SNDCORE.DLL`, with the tone bank
  `DISKROOT\AUDIO\SFX.TB` (1,568,592 bytes).
- Its only COM object is the DirectShow movie player, which brings `dsound.dll`
  in while a movie runs.

This agrees with data session 1, where `dsound.dll` was not loaded
([record](wince-data-session-1.md)). The reader's player makes its buffer on the
game's DirectSound object, so Wild Metal needs a player that opens a port of
`SNDCORE.DLL` itself. Until one exists, the combined module of roadmap step C1
has no CD music to add for this game.

## Gates

- **Existing readers.** All 24 Windows CE recipes, built from `7c47fea` and
  again from `c689954` with the label `cecompare000`, match the payload digests
  recorded for `main`.
- **The module.** The linked instruction, loader layout, call, stream and repair
  checks pass with `--armada-kernel HELLO_KITTY_LOVELY_FRUIT_PARK`.
- **K-UI admission.** `test-wince-packaged-prepare --armada-kernel` runs the
  production preparation with this module and the owner's kernel, raw and
  2048-byte DATA: 927,687 checks. It refuses a kernel with one bit changed.
- **Host.** `test-wince-cdda-armada-group` (runtime admission, sound binder,
  native lease and the repair for both discs), the other groups' tests,
  `test-wince-runtime-families`, `test-armada-ce-excerpt` and
  `test-armada-ce-stream` pass.
- **Not run:** the console and the game's own program.

| Module | Bytes | SHA-256 |
|---|---|---|
| `ce-cdda-e10fc4a68442.kui` (`6e93738e0484`) | 137,328 | `89986046647876c8...` |

## Questions for the console test

With CD music On: does it start (the bootstrap repair), is there music at the
title and in the game, and does it stop on a stream piece into video memory, as
Virtua Cop 2 did after its memory-card check? That module can take the same
transfers if it does.
