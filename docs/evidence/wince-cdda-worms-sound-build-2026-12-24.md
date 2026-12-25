<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Another DirectSound build on Worms Armageddon's kernel (24 Dec 2026)

Static comparison of privately supplied kernels. Only hashes, addresses and
sizes are recorded. Nothing here has run on a console.

Kernel: NFL Quarterback Club 2000 US (`3bc1b35610c9`, T-8101N), against Worms
Armageddon's (`39b80e305947`). In `nk.exe` 1,031 words differ, all moved by the
data shift `-0x8000`. `coredll.dll`, `sndcore.dll` and `wsegacd.dll` are equal
word for word apart from relocation (26,819, 3,617 and 4,880 words).
`dsound.dll` is another build of the same source. The disc's file list has no
copy of the sound DLLs, so the ROM's are the ones it runs, and the header gives
the size of a disc copy's `.reloc` as 0, which admits none.

Derived values: [kernels](wince-cdda-worms-kernels-2026-12-24.json).

## What differs

`tools/wince_sound_build_compare.py` followed 26 DSOUND functions, those that
the CD music player calls, waits for or depends on, each through everything it
calls:

| Worms Armageddon's functions | Here |
|---|---|
| `0x1598`, `0x181c`, `0x18dc`, `0x18e4`, `0x1924`, `0x1b08` | the same, same address |
| `0x1b78`, the callback of SNDCORE's sound thread | **differs**, `0xc` bytes longer |
| `0x1c58`, `0x1c64`, `0x1d44`, `0x2744`, `0x283c`, `0x2884`, `0x2980`, `0x2a10`, `0x2bac`, `0x2f00`, `0x364c`, `0x3744`, `0x38d8`, `0x42b0`, `0x43c0`, `0x4400`, `0x490c`, `0x4a74`, `0x4b90` | the same, `0xc` later |

"The same" means every instruction is equal and every constant and branch means
the same. The 40 imports are the same.

## The callback, read to its end

SNDCORE's sound thread calls it with a mask of the voices whose interrupt came.
For each of the 16 voices that has a buffer:

| | Worms Armageddon | Quarterback Club 2000 |
|---|---|---|
| voice in the mask and waiting for an event (`device + 0x6c`) | handles it (`0x43c0`) | the same |
| otherwise, voice active (`device + 0x70`) and an active voice is in the mask | refills the buffer (`0x4400`) | the same |
| otherwise, voice active and the mask is zero | nothing | refills the buffer |

Both then run the same last step (`0x1c7c`, here `0x1c88`), only when an active
voice is in the mask.

The mask is zero when the thread was woken without a sound interrupt
(`SndForceInterrupt`). Both DSOUNDs call that function in two places, one of
them Stop. So in this one a stop, or the other forced wake-up, also tops up the
buffers that still play.

What the player relies on holds with it:

- **An extra refill is an ordinary one.** It is the same function (`0x38d8`,
  here `0x38e4`): it takes at most 11,072 bytes, and returns without a copy when
  the sound memory is far enough ahead of the read position.
- **A stopped buffer's active bit** is still cleared by the same function
  (`0x1c58`, here `0x1c64`) and only after the last read of the buffer's memory.
  The player waits for that bit before it lets go of the buffer.

This was read in the code. No console has run it.

## Checks

`tools/wince_cdda_worms_kernels.py` compares each kernel's other DLLs with Worms
Armageddon's, then reads the section sizes, method tables, object holder and
code CRCs of `include/kui/wince_cdda_worms_sound.h` from the kernel itself.
Worms Armageddon's own values pass the same check. Only `dsound.dll` may be
another build in this group.
