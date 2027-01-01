<!-- SPDX-License-Identifier: GPL-3.0-only -->
# An older build of Worms Armageddon's system (25 Dec 2026)

Static comparison of privately supplied kernels and disc DLLs. Only hashes,
addresses and sizes are recorded. Nothing here has run on a console with the
CD music reader.

Three Japanese games carry a Windows CE 2 system that the scope called "WebTV x
CE2-B, unreviewed kernel build": Kitahei Gold (`f567fb8938cc`), Eisei Meijin III
(`a77326593383`) and Super Producers (`45ffe778a6d0`). Their `nk.exe` was linked
on 16 February 1999, Worms Armageddon's (`39b80e305947`) on 12 May 1999. It is
the same source, and what the CD music reader and player depend on differs only
in where it lies.

## NK.EXE

The three kernels hold one build: 1,031 words differ between any two, all moved
by the data block. Against Worms Armageddon's:

- **One function differs, the entry at `0x8c0120e0`** (92 bytes instead of 28,
  SHA-256 `f0b963bf1f19...`). Before the same code it asks the drive's state
  through the BIOS GD entry (`0xac0010f0`, function 4), asks again while the
  answer is 0, 8 or 9, and resets the console on 6. This runs once, before CE's
  memory management. The resident answers it as any status call: in the CD music
  module only REQUEST, EXEC and CHECK reach the music code, and none of it reads
  a kernel word there. The generic reader answered the same call on the console
  in Kitahei Gold and Super Producers ([data session 1](../wince-data-session-1.md)).
- The text behind it lies `0x40` higher, so 2,526 words are moved by `0x40`,
  1,031 by the data block and 5 are link dates and a path length in the debug
  directory. Every other word is equal.
- The Win32 record `0x8c011b7c`, its methods `0x8c01193c` and the callback
  sentinel `0x8c011b00` lie before the entry function, at Worms Armageddon's
  addresses. The kernel's variables are Worms Armageddon's plus the data shift.
  The loader's search finds the same interrupt words in all three.
- RAM ends at `0x8cef0000` with the same OEM globals, so the stream pool stays at
  `0x8ce70000`.

## DSOUND.DLL

Kitahei Gold's ROM holds it, and all three discs hold the same file (35,678
bytes, SHA-256 `f396a9238dd4...`), whose code equals the ROM's after relocation.
Function by function, with everything each calls:

| Function | Worms Armageddon | Here | |
|---|---|---|---|
| Create | `0x1598` | `0x14c4` | same code |
| CreateBuffer | `0x1924` | `0x1850` | same code |
| callback, voice sweep, stop branch | `0x1c58`, `0x1d44`, `0x42b0` | `0x1b84`, `0x1c70`, `0x4180` | same |
| GetCaps, GetPosition, GetStatus | `0x283c`, `0x2884`, `0x2980` | `0x2768`, `0x27b0`, `0x28ac` | same |
| Lock, Unlock | `0x2a10`, `0x3744` | `0x293c`, `0x3660` | same code |
| Play | `0x2bac` | `0x2ad8` | no debug message after a wait of more than 500 ms |
| SetPosition, Stop | `0x2f00`, `0x364c` | `0x2e1c`, `0x3568` | same |
| Release of a buffer | `0x2744` | `0x2670` | same code; its destructor differs only for a duplicate buffer |

What else differs: the constructor of a duplicate buffer makes no notify object
(the player makes no duplicate), a second wait has no debug message either, and
the floating-point library comes in another order. The device's fields `+88`,
`+108`, `+112` and the buffer's `+116` are used by the same instructions.

**The imports moved.** Without the debug message's import the list has another
order: EnterCriticalSection and LeaveCriticalSection are at `0x900c` and
`0x9010`, not `0x9008` and `0x900c`, where this build has Sleep and
EnterCriticalSection. The binder checks the code each entry reaches, so the old
places would have been refused, not used.

Places and sizes: `include/kui/wince_cdda_worms_dlls.h`. Witnessed code, 32 bytes
each without relocations, equal in the ROM and the disc copy:

| Entry | RVA | CRC32 | Worms Armageddon's |
|---|---|---|---|
| Create | `0x14c4` | `3486e9e0` | equal code, moved |
| CreateBuffer | `0x1850` | `06c05de7` | equal code, moved |
| Play | `0x2ad8` | `95d1cc5f` | `17ca5406` |
| SetPosition | `0x2e1c` | `3f18ba2d` | equal code, moved |

## SNDCORE.DLL, WSEGACD.DLL

- **SNDCORE** is Worms Armageddon's build with another link date: four words
  differ (`0x1004`, `0x1020`, `0x102c`, `0x4114`). Disc copy: 19,295 bytes,
  SHA-256 `7f2a90b8495f...`.
- **WSEGACD** (the CD driver) lacks two debug messages (at `0x4966` and
  `0x4a10`), their text and the import they use. All other code is equal, so the
  game's CD audio requests reach the reader in the same form.

## COREDLL.DLL

Two other builds. All 13 functions the player uses are the same as Worms
Armageddon's, with everything they call:

| | Worms Armageddon | Eisei Meijin III, Super Producers | Kitahei Gold |
|---|---|---|---|
| Loaded size | `0x21000` | `0x21000` | `0x29000` (with the Japanese language support) |
| Code bytes | `0x1a0ef` | `0x1a04f` | `0x2153f` |
| The 13 functions | | at the same places | `0x528` lower |

## The kernels without sound DLLs

Eisei Meijin III's and Super Producers' kernels hold no `dsound.dll` and no
`sndcore.dll`. Their games load both from the disc, so their records have no ROM
table entry for them, and the binder admits only the disc's files, by layout and
code. No console run of the CD music reader has had both DLLs from a disc yet.

## Checks

`tools/wince_cdda_worms_kernels.py` accepts these kernels only by the rule above:
the entry function's SHA-256, every other word of `nk.exe` accounted for, the DLLs
equal to the reviewed kernel of their build, and the header's sizes, method
tables, imports, object holder, exports and code CRCs read back from the kernel's
own DLLs and from the disc's files, which are known by SHA-256. Worms Armageddon's,
Sega Rally 2's and Space Griffon's values pass the same check. Derived values:
[evidence](wince-cdda-worms-kernels-2026-12-25.json).

## Sega Rally 2 (JPN): an earlier link, not only a matter of values

Kernel `26fd1b380981`, disc HDR-0010, 19 CD audio tracks (4 to 22). Its `nk.exe`
is of 16 December 1998, its DLLs of December 1998 and January 1999. It is the same
source again. Compared function by function, everything the reader and the player
use fits as values, **except how a stopped buffer is finished**.

- **`nk.exe`.** 537 of Worms Armageddon's 543 functions have a counterpart with the
  same code, most of them `0x60` lower. The other six are the OEM start and the two
  functions it now contains (the serial port's four interrupt handlers, the same
  ones), the debug adaptor's read, and two that store and return a pair of words;
  their table is two entries shorter. The reader's kernel variables move with the
  data block (`+0x54000`), and the loader's search finds the four interrupt words
  there. The Win32 record, its 144 methods and the callback sentinel are at Worms
  Armageddon's addresses. Variables between `0x8c121ea4` and `0x8c1220ec` moved by
  other amounts; the reader uses none of them.
- **`coredll.dll`.** A third layout (`0x18000` loaded, `0x12d46` of code). Eleven
  of the 13 functions are the same code. EnterCriticalSection, LeaveCriticalSection
  and two helpers of Sleep are compiled differently and were read: same fields, same
  exchange, same kernel calls. The first two need their own CRC32s (`8ee8e1a0`,
  `01916477`).
- **`sndcore.dll`.** The same exports; Init's code differs (CRC32 `d0af4b0c`). Its
  command queue to the sound processor has 16 entries, not 32, and it reads the
  play position from sound memory without the newer one's guarded read.
- **`wsegacd.dll`.** One function differs: finishing a request does not report a
  changed or missing disc. One error code differs. The other code is equal.
- **`dsound.dll`** (the disc's file equals the ROM's code). Every method is at
  Worms Armageddon's place with the same first bytes; the method tables lie elsewhere
  (device `0x1198`, buffer `0x1258`).

**The stop differs** (`0x4264`, Worms Armageddon's `0x42b0`). Worms Armageddon's
DirectSound closes a stopped buffer's two hardware voices and clears their entries in
the device's owner table. This one keeps them. It sets the buffer's state word
(`+180`) to 1, and the next Play uses the same voices again, or another buffer takes
them. The player finishes a stop only when no owner entry names its buffer
(`stopped()` in `src/loader/armada_ce_stream_player.c`), so here the first stop would
never finish and the music would not start again.

To fit, it needs:

1. a player change for this build: a stop is finished when no active voice bit is
   left and the state word is 0 or 1, with host tests of the kept voices;
2. a third set of values in `include/kui/wince_cdda_worms_dlls.h`, `sndcore.dll`'s
   sizes and Init CRC32 among them (one set serves all kernels today), and the disc
   files' SHA-256s (`3f8561542297...`, `669ebfd50c29...`);
3. an admission rule in the kernel tool as strict as the one above, with each of the
   changed kernel functions named by its SHA-256.

It is part of roadmap step S15. All three were added on 25 Dec 2026
([record](wince-cdda-worms-sega-rally-2-jpn-2026-12-25.md)).
