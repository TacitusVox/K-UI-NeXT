# Deep Fighter diag A: standalone reader a23c0014c59d, delivery

Delivered 20 December 2026, 03:24 CST:
`KUI-Deep-Fighter-Diag-A-20DEC2026-0324-CST-a23c0014c59d.zip`
(92,202 bytes, SHA-256
`5298c8278187f0842e5ad4710caf824627f8638cedf7edd5343eb8972c25665c`).
Spec: [cdda-deep-fighter-diag-a-spec.md](cdda-deep-fighter-diag-a-spec.md);
diagnosis: [cdda-deep-fighter-gd-stop-diagnosis.md](cdda-deep-fighter-gd-stop-diagnosis.md).
Evidence: [evidence/cdda-deep-fighter-diag-a-build/](evidence/cdda-deep-fighter-diag-a-build/README.txt)
(S0, trials, H1–H13, `independent-read-diag-a.md`, `package.py`, package
README/inventory/sums). Host checks only; nothing has run on a console.

This is a diagnostic build, not a fix. Deep Fighter is still expected to
stop with GD STOP.

## What it is

| Path | Build | Bytes | Payload CRC | Status |
|---|---|---:|---|---|
| `KUI/apps/games/retail-native-standalone.kui` | `a23c0014c59d` | 72,860 | `F6E10287` | replaced: fix A `2397bf1951ca` plus diag A |
| `RESTORE/KUI/apps/games/retail-native-standalone.kui` | `2397bf1951ca` | 72,884 | `26862E0F` | fix A, the file of the 19 December runs; not copied now |

- **Source** (branch `dfdiag-build`, merged by fast-forward):
  - `0dd4c97e`: diag A. Switch `KUI_NATIVE_STOP_STEP` (recipe variable
    `STANDALONE_STOP_STEP`, default 0), guards, the STEP recording at the
    four failure sites, the clear at read start, three counters and
    `++diag.rejected` left out under the switch, the trimmed stop-page
    renderer, the STEP row, host tests.
  - `521fa13c`: the reader-inputs pin, now
    `8d89cc28564594e9530e4f674d304f62b8a738dc93a6f999183b7f7735fe405c`.
  - `a23c0014`: the replay tool `tools/build_standalone_stop_step.py` (the
    label).
- **No K-UI.** K-UI `8132389774cc` (installed) admits the new file with
  fix A's answers [count: H11]; `check_gui_lines --installed-has
  5032d31d211d…` passes.
- **Room** [count: H4, H9]. Every room piece kept, nothing dropped. The
  image shrank 24 bytes. `.bss` keeps its size (0xE80) and moved to
  8C007000–8C007E80; the stack bottom stays 8C007EA0. STEP is at
  8C0073E4 (region offset 0x3C4).
- **Host checks** [count]: switch off reproduces fix A byte for byte; all
  15 CD music readers, the installed non-CD readers, the physical root and
  the 24 Windows CE recipes are unchanged; the linked page draws the
  spec's rows; ten harness cases pass; two mutations fail; VGA and
  admission pass; stack margin 88 bytes.
- **Independent read: go.** No code fix. Notes:
  - Register allocation moved in `deliver` and `gd_dispatch` (same logic,
    cycle-level only). One more reason for the control.
  - Two README additions taken: `1010` (bus open failed and the bus
    latched a fault), and the edge case where an old STEP can show on a
    later refusal page (the FN CMD row tells them apart).
- **Builder deviations** (none change the console question): the harness
  runs with 64 slots, not the standalone's 128; the page test is a sibling
  tool; H3 used empty stub headers for two VC2 Windows CE recipes on both
  sides; stage objects differ only through generated symbols.

## Console round

Settings: Background loading New (X), CD music Off, Virtual VMU Off, RAM
patches Off. Cold boot before each launch. One launch per game.

| Run | Game | Look for |
|---|---|---|
| T1 | Deep Fighter disc 1, Europe (T17704D 05 V1.002, executable CRC-32 `A0CB8AAD`) | GD STOP, likely at LBA `5750D`, COUNT 8. A photo of the whole page |
| C1 | Speed Devils (US, T17702N V1.004, `5CC79176`) | It boots and races |

**Why this control.** Every read start runs the new clear, three counters
are gone, and the resident layout moved. Speed Devils played on the
standalone on 7 December and works the reader hard.

Bring back: `launch-timing.txt` first, the stop page photo, a line on
Speed Devils, and any refusal text with `diagnostics.txt`.

## Not established

- Everything on the console, including whether Deep Fighter stops at the
  same read and shows STEP.
- Whether the SSR byte still holds an error bit when STEP is recorded.
- The stack check's coverage of the SDK SCI root.
