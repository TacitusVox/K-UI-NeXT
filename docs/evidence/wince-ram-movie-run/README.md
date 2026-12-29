<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Maximum Pool's opening movies from RAM (29 December 2026)

**Status: console-run on 29 December: Maximum Pool crashed at the SegaNet screen, before the first movie. Dropped, and the code removed. The host checks below did not show this fault.** Spec: [RAM movie test](../../wince-ram-movie-test.md). Switch: `KUI_CE_FILM`, default 0.

`KUI-WinCE-RAM-Movie-Test-29DEC2026-1515-CST-25716576308a.zip`, 150,974 bytes, SHA-256
`8d3c7a0e0d9e86f65c5e5e9e81e9171d66fcec74f2cd2640cf0188b43263f619`.

- `1-COPY/`: the measuring `ce-boot.kui` `25716576308a` with the movies from RAM (94,344 bytes, SHA-256 `4ff72e51d710f47a...`) and a blank `WCEDATA.BIN` of 3 slots.
- `2-BACK/`: the normal `ce-boot.kui` `3745ff510b53`.
- No K-UI. It needs `fd3df5a0f801`.

## Checks

- **The whole reader** on SCI3 with the faster check: its suite with the switch on and movies off, then the movies' own tests, 70,950,016 checks. Every other suite and the 300 lives with faults: unchanged.
- **Faults put in on purpose:** 10 changes to the new code, one at a time. 8 are caught. The other 2 only decide whether a read from RAM waits for a stray block of an abandoned read; the data are right either way.
- **The stage's reservation,** 5 cases, with the movies' RAM unmapped so that one access to it would end the test.
- **The measuring session** end to end with the switch: the movies get RAM only on the stage's word and only once Windows CE runs; the record decodes.
- **K-UI admission** of the module's own bytes: 7 cases on FAT32 and exFAT. Layout, stack and instruction checks pass. 64 bytes are free in the reader.
- **Accepted readers, switch off:** 82 built again, all the same bytes; the 49 CD music modules too; the normal `ce-boot.kui` but for its version text. Built from `e240413e`. After it only the build
  stamp changed, and only when the switch is on. The measuring and everyday modules of `b05740c75bb8` are also the same bytes with the switch off.
- **`make -k test`:** all pass but the three known to fail the same way on Main: `test-ce-gd-completion-lifecycle`, `test-ce-virtual-vram-copy`, `test-toy-test-switches`.
- **One independent read.** No fault that would hang, crash or corrupt the game. Taken from it: the build stamp now names the switch. It also asked whether the game might read two movies in turn, which would load both again and again:
  in the three recorded sessions it never does.

## The console round

One launch of Maximum Pool. No control: the change acts on this disc only, and the checks above cover the others. [README of the ZIP](package-README.txt).

A pause before each movie shows that the test works. The record then shows it too: one long read at each movie's start, and none of the later ones waiting for the card.
