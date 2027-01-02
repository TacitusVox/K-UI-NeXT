<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music round 4: other RAM ends, Q\*bert and Tomb Raider Chronicles (24 Dec 2026)

**Status: test build `1e8348ff85d5`, host checked only. Console: not run.**
Roadmap step S18c ([roadmap](wince-roadmap.md)): the first two kernels of
[World Party's group](wince-cdda-wwp-group-test.md) whose Windows CE RAM does
not end at `0x8cfd0000`.

| | World Party | Q\*bert (US, T40403N) | Tomb Raider Chronicles (US, T36812N) |
|---|---|---|---|
| Kernel | `189719d8d376` | `46d1ef5e8559` | `e4a5f96869ad` |
| RAM end | `0x8cfd0000` | `0x8cad0000` | `0x8cdd0000` |
| OEM globals | `0x30000` | `0x40000` | `0x30000` |
| Stream pool | `0x8cf50000` | `0x8ca50000` | `0x8cd50000` |
| Stream controller | `0x8cfa7000` | `0x8caa7000` | `0x8cda7000` |
| Data block shift | 0 | `-0x84000` | `-0xa8000` |

The PAL Tomb Raider Chronicles discs carry the same kernel and no CD music.

## Sound code

`tools/wince_cdda_wwp_kernels.py --reference WWP.BIN NAME=KERNEL.BIN
--check-header`: in both kernels 1,014 `nk.exe` words differ, all moved by the
data shift, and `coredll.dll`, `sndcore.dll`, `dsound.dll` and `wsegacd.dll`
equal World Party's apart from relocation.
Derived values: [evidence](evidence/wince-cdda-wwp-ram-end-kernels-2026-12-24.json).

## Placement

The pool stays the last 512 KiB below the kernel's own RAM end, taken by
lowering RAM end in the ROM header as in every other module. The memory above
the OEM globals is not used: Windows CE does not manage it there, and nothing
shows that the game leaves it alone. Each game therefore loses 512 KiB of
Windows CE RAM, out of less than World Party has. Whether it can spare it is a
question for the console.

Both pools lie below the loading stage (`0x8ce10000`) instead of above it.

K-UI recognises a module's blank seed and `KUICDK01` record by World Party's
pool address, so both keep it and **no K-UI change is needed**. The stage moves
the seed's two addresses to the real pool once, then checks and copies it
(`kui_armada_ce_stream_seed_move`). An unexpected address stops with
`ARMADA STREAM SOURCE CONTRACT FAILED`.

## Test build `1e8348ff85d5`

| Module | Bytes | Payload CRC | SHA-256 |
|---|---|---|---|
| `ce-cdda-46d1ef5e8559.kui` | 136,068 | `C489DF01` | `bf66fc30db31312c...` |
| `ce-cdda-e4a5f96869ad.kui` | 136,100 | `FBC818DD` | `17b5efaca51f3475...` |

Delivered: `KUI-WinCE-CD-Music-Qbert-Tomb-Raider-24DEC2026-1513-CST-1e8348ff85d5.zip`
(164,286 bytes, SHA256 `9728d177f34ddb3210ef349659c16c483a845e021d9205f8a7d9803651c50e8a`).
Two added files; no K-UI and no other reader changes.

## Gates

- **Existing readers.** All 24 Windows CE recipes, built from `1e8348f` with
  the label `cecompare000`, match the payload digests recorded for main in
  [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt).
- **The modules.** The linked instruction, loader layout, call and stream
  checks pass with `--wwp-kernel` at each kernel's own addresses. No resident
  or controller word names World Party's pool; the stage names it only in the
  packaged seed and in the move's comparison.
- **K-UI admission.** `test-wince-packaged-prepare --kernel` with each module
  and the owner's kernel, raw and 2048-byte DATA, under this source and the
  installed K-UI's (`90dc5a7618f5`): 921,347 checks (Q\*bert) and 921,451 (Tomb
  Raider Chronicles) each.
- **Host.** `test-wince-cdda-wwp-group` (14 kernels, now with the seed move and
  pool limits), the Worms and Bust-A-Move 4 groups,
  `test-wince-runtime-families` and `test-armada-ce-excerpt` pass.
- **Not run:** the console, and the games' own executables. Neither game was in
  the data session of 19 Nov 2026, so that they load `dsound.dll` rests on
  their static import of it.

## Questions for the console test

With CD music On: does each game boot, is there music at the title and in
play, are the other sounds right, and is there lag, a gap or missing graphics
against CD music Off?
