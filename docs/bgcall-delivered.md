<!-- SPDX-License-Identifier: GPL-3.0-only -->
# The stand-alone New reader with SCI3, runs and the call rule: delivered (22 December 2026, CST)

The owner, 22 December 2026, 07:30 CST, asked "Does this become the new background reader?", and to "make it the
default now": "Yes, go for it".

## What is distributed

`resources/distribution/apps/games/retail-native-standalone.kui` becomes the file the console ran as module 2 of
[bgcall-test.md](bgcall-test.md) and of [bgcall-games-test.md](bgcall-games-test.md): build `8ba142e721b5`, 76,232
bytes, payload 76,168, CRC32 `bd31b1e7`, sha256 `0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0`.
Its parent, `0b657f02…` (build `5032d31d211d`, the old driver, single blocks), is what `tools/build_vga_sd.py` still
makes for this role.

- It is SCI3 stage 1 with runs (`KUI_BG_RUN`) and the call rule (`8ba142e7`), with the read timer and its `MAXC`
  word on the return page. The timer is measuring only; it is kept so that the delivered bytes are the bytes the
  console passed, as with SCI4 in the Standard reader.
- K-UI selects it as before: Background loading New, Virtual VMU Off, CD music Off. CD music On, Virtual VMU On,
  Background Legacy and Plain use other readers, which have no runs; the rule does not reach them.
- `tools/build_standalone_runs.py --revision <commit>` rebuilds it (`Makefile.native-standalone-bgtime-test
  KUI_BG_RUN=1 BUILD_ID=8ba142e721b5` with its gates, the VGA stage required) and requires those bytes. It reads
  `ab14b1b1`, so that commit must stay reachable: merge its pull request with a merge commit.

## Console evidence [console]

- Dead or Alive 2 ([bgcall-result.md](bgcall-result.md)): `MAXC` 6.89 ms, the intro without a held run over one
  frame against the baseline's 117 ms, time inside calls 42% less a sector; reads 6% slower a sector than the
  single-block reader, inside the 10% line. Counted as a pass by the owner with one CRC and one token retry.
- Star Wars Demolition and Vigilante 8: Second Offense ([bgcall-games-result.md](bgcall-games-result.md)):
  `MAXC` 7.36 and 7.60 ms; no baseline with CD music Off, so the clip half of the gate was not scored. The owner:
  "this doesn't make things worse"; their input lag is a separate problem.

## Proof [host]

[evidence/bgcall-delivered/proof.txt](evidence/bgcall-delivered/proof.txt), at `ab14b1b1` (current Main `7df0af48`
merged; it changed no file):
- the input list gains exactly the tool, the three test recipes that build the module, `bg_time.c` and
  `retail_resident_bgrun.ld`; the run reader's code in `src/loader` and `sci3.c` (behind `KUI_BG_RUN`) also moves
  the digest. `reader_inputs_sha256` becomes `a3f1f652…99f4`.
- `tools/build_standalone_runs.py --revision ab14b1b1`: identical to the distributed file; gates PASS; VGA stage
  present.
- `tools/build_vga_sd.py --revision 5032d31d211d`: the five other SD readers identical; this role and
  `retail-physical` give their parents, as expected.
- `tools/build_sci4_physical.py --revision 9209cc9e1e42`: `retail-physical.kui` identical.
- `make test-game-vga` PASS; `stage_distribution` inventory and routes OK (74 files);
  `check_gui_lines.py --installed-has 63b5e1f4` PASS.
- `tools/build_startup_fixes.py` (round 1 of the start-up fixes) compares its replay with the distributed file and
  now stops at this role, as it already did at `retail-physical` after SCI4. It is a record of a finished round.

## Delivery

`KUI-StandaloneReader-CallRule-22DEC2026-0736CST-8ba142e721b5.zip`: the module only, for the K-UI the owner has
(`8132389774cc`, or `90dc5a7618f5`). The owner already has these bytes as `2-CALLRULE`.

## Not run

Other games beyond DOA2, Star Wars Demolition and Vigilante 8; long sessions; saves.
