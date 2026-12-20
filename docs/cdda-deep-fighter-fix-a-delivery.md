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

## Console, 19 December 2026 (CST)

Run from the combined ZIP
([cdda-lt-df-combined-delivery.md](cdda-lt-df-combined-delivery.md)).
The owner ran disc 1 of all four pressings: "Three PAL versions of Deep
Fighter and one NTSC". Pages transcribed in
[pages.txt](evidence/cdda-deep-fighter-fix-a-build/console-2026-12-19/pages.txt).

| Photo | Page | FN, CMD | LBA, count, destination |
|---|---|---|---|
| 1 | GD STOP | 0 (request), 0x10 PIO read | `5750D`, 8, `AC4B5DA8` |
| 2 | GD STOP | 0 (request), 0x11 DMA read | `AF0F`, 1, `0C493A40` |
| 3 | GD STOP | 0 (request), 0x10 PIO read | `5AE68`, 8, `AC4B5DA8` |
| 4 | GD STOP | 0 (request), 0x10 PIO read | `5750D`, 8, `AC4B5FC8` |

- **The RET page is gone on all four** [console]: every page names the
  fix A reader `2397BF1951CA`, and none is RET. The disc check passed
  and the game went on to request reads. Fix A did what it was built
  for.
- **A new stop** [console, code]: each stopped when the game asked for
  a read (function 0). In this reader the GD STOP page carries no
  reason, so it is either IMAGE READ FAILED (the card read of the image
  failed) or GD REQUEST REJECTED (the request was not taken). The page
  does not say which [not established].
- **Launch records** [records: late-2/launch-timing.txt, 59 to 65]:
  K-UI `8132389774cc`; runs in the order Europe, France, Germany, USA,
  each on `retail-native-standalone.kui` `2397bf1951ca` (`26862E0F`).
  If the photos follow that order, photo 2 (the DMA read) is France and
  photo 4 is the USA disc [inference]. Before each PAL run the owner
  first tried CD music On; the CD music reader refused all three in
  preparation (text not saved).
- **Not recorded:** how far each got before the page (intro, menus).
- Looney Tunes (T1) and the Speed Devils control (C1) were not
  reported with these pages.

