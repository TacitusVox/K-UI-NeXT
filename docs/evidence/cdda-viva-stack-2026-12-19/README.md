<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Viva Rock Vegas's stack reaches the reader (19 December 2026)

- Input, read in place with `python3 -I` and never copied here:
  `1ST_READ.BIN` of corpus entry 457-T-45003D50-VIVA-ROCK-VEGAS,
  1,581,356 bytes, SHA-256
  `de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c`
  (the SHA-256 K-UI's Viva row pins).
- `frames.py`: lists the largest fixed stack frames (prologue `sts.l pr`
  followed by `sub rN,r15` with a constant size).
- `frames.txt`: its output. Addresses and sizes only, no game bytes.
- The owner's photo of the stop page was read, not committed. Its rows are
  copied in [../../cdda-viva-stack-diagnosis.md](../../cdda-viva-stack-diagnosis.md).
