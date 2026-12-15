<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the sound-memory read spec

For [cdda-sound-memory-read-spec.md](../../cdda-sound-memory-read-spec.md),
15 December 2026 (CST). Host reading only. No build, no source change, no
console request.

## Files

- `check_reads.py`: the program facts of the spec's section 1. Run as
  `python3 -I check_reads.py <US game dir> <PAL game dir>`. It reads the
  owner's `1ST_READ.BIN` and `startup-info.json` in place and prints
  addresses, words, sizes and verdicts only.
- `check_reads.txt`: its output. 35 checks, all pass.

## Inputs

| Input | SHA-256 | Committed |
|---|---|---|
| Roadsters US `1ST_READ.BIN` (1019, T22901N, CRC `F918AAE8`, 815,104 bytes) | `6534c7c7…da56` (as in the round 2b diagnosis) | no |
| Roadsters PAL `1ST_READ.BIN` (1018, T22901D 50, CRC `702D56A6`, 840,576 bytes) | `3ef48a63…595d` (as in the round 2b diagnosis) | no |
| Each program's `startup-info.json` (the image's file table) | not pinned | no |
| Round 2b's reader `retail-native-cdda-9d30e9155a1e.kui` | `ed8915b1954d012e26e1003fe5c951d4ffa85807d25a37059283088e8e30d03c` | yes, in `../cdda-f1-later-round-2b/` |
| Its low resident, from a local rebuild by round 2b's recipe | `68c11f86…` (held whole in the module, as in the diagnosis) | no |

The low resident's layout (section 4.6 of the spec) and the worker's
trace table (4.3) were read from that local rebuild with the toolchain's
`nm`, `readelf` and `objdump`: image end `8C007DFC`, `.bss` `8C007E00` to
`8C007E80` (32-byte aligned), hook stack `8C007E80` to `8C007FE0`;
worker `.bss` end `AC10FB20`, stack `AC110840`; trace table at
`8C10CEC8` with `KTR1`, `KLT1` (+40), `KCD1` (+52), `KHR1` (+68).

No game byte is in this folder.
