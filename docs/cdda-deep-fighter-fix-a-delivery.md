# Deep Fighter fix A: standalone reader 2397bf1951ca, delivery

Delivered 19 December 2026, 22:58 CST:
`KUI-Deep-Fighter-Fix-A-19DEC2026-2258-CST-2397bf1951ca.zip`
(91,729 bytes, SHA-256
`9b4c264d3de9babc8bb8c9c518bc854bcdce3f72bfa1ca0d3f7bbb46206a9dc6`).
Spec: [cdda-deep-fighter-fix-a-spec.md](cdda-deep-fighter-fix-a-spec.md);
diagnosis: [cdda-deep-fighter-ret-diagnosis.md](cdda-deep-fighter-ret-diagnosis.md).
Evidence: [evidence/cdda-deep-fighter-fix-a-build/](evidence/cdda-deep-fighter-fix-a-build/README.txt)
(S0, H1–H11, `independent-read-fix-a.md`, `package.py`, package
README/inventory/sums). Host checks only; nothing has run on a console.

## What it is

| Path | Build | Bytes | Payload CRC | Status |
|---|---|---:|---|---|
| `KUI/apps/games/retail-native-standalone.kui` | `2397bf1951ca` | 72,884 | `26862E0F` | replaced: the installed `5032d31d211d` plus fix A |
| `RESTORE/KUI/apps/games/retail-native-standalone.kui` | `5032d31d211d` | 72,784 | `C3E5A00E` | the installed file, for putting back; not copied now |

- **Source** (branch `dfa-build`, merged as `f21f836f`): `b3321ec9` fix A
  (switch `KUI_RETAIL_NATIVE_DISC_HEADER`, guards, the hook copy, recipe
  flag `STANDALONE_DISC_HEADER`, host tests); `c512b31e` the reader-inputs
  pin (now `09bb25b3ed7999719873db684e134e9a4d217c6e1d5253bed968e178db9007f9`);
  `2397bf19` the replay tool (the label).
- **No K-UI.** K-UI `8132389774cc` (installed) admits the new file with the
  installed file's answers [count: H10]; `check_gui_lines --installed-has
  8132389774cc` passes.
- **Host checks** [count]: the replay with the switch off reproduces the
  installed bytes; all 15 CD music readers, the installed CD music and dual
  readers, Test 84, the physical root and the 24 Windows CE recipes are
  unchanged; the hook copies 256 bytes only behind "SEGA" and writes nothing
  otherwise; two mutations fail; VGA unchanged.
- **Independent read: ready to package.** Notes:
  - The linker swapped two independent instructions (`stc sr,r0` and
    `mov.l .Lmenu_mask,r1`) in the function 1 stop path; both still come
    before interrupts are masked. Same behaviour [code].
  - The resident is now full: `.bss` ends exactly at the stack's bottom
    (`8C007EA0`), with 12 bytes of image growth left. Any later addition
    needs the room measured again [code].
  - The delivered reader excludes the 14-line CE read-ahead block in
    today's `retail_resident.S`, as the installed `5032d31d211d` does.
- **The B1 map build** shares this slot. The README has the owner set it
  aside if Part B is still running and put it back afterwards.

## The run

New (X), CD music Off, Virtual VMU Off, RAM patches Off; cold boot; one
launch each.
- **T1** Deep Fighter disc 1 (E, T17704D 05 V1.002, `A0CB8AAD`): no RET
  page; play into the first mission if possible.
- **C1** Speed Devils (US, T17702N V1.004, `5CC79176`), the control: the
  shifted resident layout still serves a game that worked on this reader on
  7 December.

Bring back `launch-timing.txt` first (it must name `2397bf1951ca` /
`26862E0F`), one line per game and a photo of any page.
Yield [estimate]: the RET page gone, high; play into a mission, about one
in two.

## Not established

- Anything on a console. What Deep Fighter does after its disc check.
- The real BIOS's exact extent and cache handling of the header write
  (spec section 2).
