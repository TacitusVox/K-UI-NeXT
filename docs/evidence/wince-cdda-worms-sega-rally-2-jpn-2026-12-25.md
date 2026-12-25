<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Sega Rally 2 (Japan): an earlier link of Worms Armageddon's system (25 Dec 2026)

**Host evidence only. Console: not run.** Only hashes, addresses, sizes and results
are recorded; the game's files stay outside this repository.

Kernel `26fd1b380981`, disc HDR-0010, 19 CD audio tracks (4 to 22). The first
comparison is in [the older build's record](wince-cdda-worms-older-build-2026-12-25.md#sega-rally-2-jpn-an-earlier-link-not-only-a-matter-of-values).
It named three things to add. All three are in source `886c844`.

## Admission

`tools/wince_cdda_worms_kernels.py` accepts this kernel by a rule of its own
(`OWN_BUILDS`), as strict as the group's:

- 537 of Worms Armageddon's 543 functions of `nk.exe` must be here with the same
  code. Every address in them must map to its counterpart, one to one, and every
  word of the kernel's data that they name must move by one amount, `+0x54000`.
  Three small ranges move by other amounts; no word that the player or the loader
  reads is in them.
- The three functions of its own (`0x8c02d874`, `0x8c02e060`, `0x8c02e528`) are named
  by the SHA-256 of their code, and the six missing ones by address.
- The places in `dsound.dll`, `sndcore.dll` and `coredll.dll` are read back from the
  kernel and from the disc's two files, which are known by SHA-256.

Derived values: [evidence](wince-cdda-worms-kernels-2026-12-25.json). The other
seven kernels' values are as before.

## A finished buffer keeps its voices

Read from the code, then run: the disc's real `dsound.dll` and `sndcore.dll` in the
host interpreter of [the sound restart](../wince-sound-restart.md#how-it-was-shown),
with the disc's own ARM driver on a model of the sound chip.

| Step | Active voices | The buffer's state (`+180`) | Its two entries in the device's table |
|---|---|---|---|
| Play | on | 4 | its own |
| Stop | on for 21 ms | 3 | its own |
| the callback's last read | off | 3 | its own |
| second GetStatus after it | off | 1 | **its own** (Worms Armageddon's: cleared, state 0) |
| SetCurrentPosition(0), Play | on | 4 | the same two; the position runs |
| idle, then a ninth buffer plays | | 0 | taken by the other buffer |
| Play while 16 voices play | | 0 | none; the call fails with `0x8878000a` |
| one other buffer idle, Play | on | 4 | takes that buffer's two |
| Release while idle | | | cleared |

The player waited until no entry names its buffer, so a stop would never have ended
here. With this build (`KUI_WORMS_CE_DSOUND_KEEPS_VOICES`):

- a stop ends when the callback has made its last read and the state is 1, or when
  the entries are gone, as before;
- a start counts the entries of idle buffers as free, as the library's own Play does.
  A buffer whose state cannot be read counts as playing.

`make test-worms-ce-stream` has the cases (`tests/test_worms_ce_stream_player_voices.c`).
Every other kernel compiles without this code.

## The sound restart

This game needs it as the US game does ([record](../wince-sound-restart.md)). Its
`sndcore.dll` keeps the user count at `0x50d0`, the sound memory at `0x50ac` and the
free method at `0x34e8` (Worms Armageddon's `0x50c8`, `0x50a4`, `0x3510`). The restart
takes them from `include/kui/wince_cdda_worms_dlls.h`.

The game's real sound routines and libraries, with the module's own compiled restart:

| | Result |
|---|---|
| 6 set loads, player without the restart | the first load already fails, and all sound is gone |
| 40 set loads without a player | 28 work, the 12 invalid set numbers fail |
| 40 with the player and the restart, above and below the game's priority | the same 28 work, with the same free memory; 28 restarts, 112 pieces freed, none refused |

Free sound memory after each set equals the US game's table. At one set in twelve the
music's position stood still for just over half a second while the banks were sent (the
US game: once in 40 loads). The model's sound transfers are not the console's.

## Its bootstrap 2

IP.BIN CRC32 `8ccefa63` has an older form of Virtua Cop 2's play-history recorder
([list](../wince-cdda-armada-group-test.md#its-bootstrap-2-writes-into-the-stream-pool)).
The disc's own bootstrap ran on the host 321 times over blank, used and random console
flash. Outside its own last kilobyte it wrote only `0x8cfbfd44` to `0x8cfc003c`,
`0x8cfd0000` to `0x8cfe0000` and `0x8cff0000` to `0x8cff6360`, the same as Virtua Cop
2's in the same run. This group's pool ends at `0x8cef0000` and the stage lies below it,
so no repair is needed.

## Module and checks

`ce-cdda-26fd1b380981.kui`, built from `886c84416886` with SCI3, the music by runs, the
video-memory paths and the sound restart: 139,444 bytes, payload CRC `3154027C`, SHA-256
`8a5e018ad04addf4...`.

- The linked instruction, loader layout, call and stream checks pass.
- `test-wince-packaged-prepare` with the real kernel: 939,571 checks each under this
  source and under the installed K-UI's.
- `test-wince-cdda-worms-group` (8 kernels) and `test-worms-ce-stream` pass. The restart
  and binder tests also run with this kernel's values.
- **Not run:** the console. No CD music module has run on this kernel.
