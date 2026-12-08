<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix A: delivery (CD music reader only)

Status: **delivered 8 December 2026, 17:16 CST. Run on the console the
same day: as predicted ([result](cdda-fix-a-result.md)).**
Spec: [cdda-fix-a-spec.md](cdda-fix-a-spec.md).
Diagnosis: [H1's result, section 2](cdda-h1-result.md#2-spec-ops-why-the-music-was-absent-choppy-and-cut).
Evidence: `docs/evidence/cdda-fix-a/`.

The owner, 8 December 2026: "Build please."

Baseline:
- K-UI `945f4e0a836c`, installed and not changed.
- CD music reader `c542d3eebd59`, round H1 ([record](cdda-h1-delivery.md)),
  run on the console on 8 December.

## What changed

- **`1d54e560` (code): the place.** `SPARE_AUDIO64` goes from 0xd000 to
  0xd040 (`src/loader/toy_cdda_output.c`). It is compiled only with
  `TOY_CDDA_AUDIO64=1`, so only AUDIO64 games are affected.
  - AUDIO64's ring is now 0xD040..0xFFFF: 12,160 frames a plane (276 ms),
    planes at 0xD060 and 0xE820, guard lines at 0xD040 and 0xFFE0.
  - The comments that said the ring starts "from the end of the command
    history" now give the history's reach over a fill.
  - The tests:
    - the host model's place, frames, guard words and messages;
    - a new scenario, `audio64_history`. For a minute of a play, every
      second, it makes the history's stores (0xFFFFFFFF, then 0, at
      0xD000; words at 0xD004 and 0xD008). Required: no ring lost, begun
      again or rearmed; no wrong frame; all four guard words intact;
    - the AUDIO64 harness's ring (0xD040);
    - the corpus check's ring and frames, and a new scenario over the
      movie fill (below);
    - the take and pitch checks' ring and frames;
    - a new mutant that puts the ring back at 0xd000.
- **`e81ac59e` (tool): the decoder.** Under RETURN the report keeps RT in
  RING's place. The decoder now works out AUDIO64's place from the frames:
  0x10000 − 64 − frames. So 12,224 frames read as 0xD000 and 12,160 as
  0xD040, and reports from before and after fix A both read right.
  MANATEE and NAMIHEI keep their table entries. The slots harness gains
  slot 010 (AUDIO64 at 0xD040).
- **`36f0debb`:** the reader-inputs record.
- **Not changed:** K-UI; every other module and recipe; menus, start-up,
  branding and the updater. Manual copy only; no updater catalog entry.

### Where the build departs from the spec

- **The mutation check: the place mutants only.** The spec named
  `toy-cdda-output-mutation-check` "with the two place mutants". The tool
  cannot build any mutant on this tree or on B. Since Test 99 the host
  test uses `KUI_TOY_CDDA_RESERVE`, and the tool does not define it. So:
  - it was run through a scratch compiler wrapper that adds
    `-DKUI_TOY_CDDA_RESERVE=0`;
  - only the mutants named "AUDIO64's ring" were run (the old one, the
    new one, and the one into the DSP ring), in ways 1111, 11111 and
    111111;
  - all 3 were caught in each way.
  - The full lists (325 mutants) were not rerun, and the tool was not
    repaired. Both are left as they are.
- **The report-tool test** fails under the recipe's full switches, in B
  and in U alike, at its slot rows. This has been known since Test 102.
  Under Test 95's switches (without RESERVE, WAIT, PICKUP, SLIM, PAGE and
  WHOSE) it passes in both: 9 slots in B, 10 in U. U's extra slot is the
  new 0xD040 slot, and both read Test 93's and Test 94's console files byte
  for byte. The decoder also reads H1's console `STREAM.TXT` the same
  before and after (278 lines).
- **The take check** (`toy-cdda-output-audio64-take-check`) does not link
  under RESERVE, in B and U alike, as since Test 96. It is no evidence
  either way.

## Delivered

`KUI-CD-Music-AUDIO64-Ring-08DEC2026-1716-CST-1d54e56020a9.zip`: 431,772
bytes, SHA-256
`38ba184b4e6b7f5039e9d48e53474bbb4e0f01756ba90a008137c759cf1dbf8f`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `1d54e56020a9` | 361,576 | `6b3513a7…11bde423` | `C6FFC64B` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `c542d3eebd59` | 361,576 | `bc9a48b3…7f3c69e3` | `A99B790D` |

- `CONTROL/` is H1's delivered file, checked against its recorded hash.
- The new reader's bytes are also in
  `docs/evidence/cdda-fix-a/retail-native-cdda-1d54e56020a9.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 618a538c`
  passes with `945f4e0a836c`. The README's first step is to confirm the
  Diagnostics first line, and it asks for no photo.

## Room and stack

| Build | Code | Read-only data | Data | Stack | Stage ends |
|---|---|---|---|---|---|
| `c542d3eebd59` rebuilt in B (= delivered) | `0xBF3C` | `8C10BF8C`, 0xAAC | `AC10CA40` | 0x7C0 | `8CED4828` |
| `1d54e56020a9` (fix A) | `0xBF3C` | `8C10BF8C`, 0xAAC | `AC10CA40` | 0x7C0 | `8CED4828` |

- No growth: 8 bytes of worker code and 32 of data are still left.
- `stack_depth.py` passes on both.

## Checked on the computer

In clean worktrees: B at `73acbaba` (build inputs equal `c542d3ee`'s; none
changed between them) and U at `36f0debb` (`build.sh`, `build-output.txt`,
`checks.txt`).

| Check | Result |
|---|---|
| 1. Control | In B, H1's recipe at H1's label gives H1's delivered bytes (`bc9a48b3…`) |
| 2. One word | In U, the same recipe at H1's label: the worker differs in **one byte**, offset 44,677, 0x00 → 0x40 (`place()`'s literal 0xD000 → 0xD040). In allocated sections only `toy_cdda_output.o`'s heartbeat text (same size) and the stage's worker blob differ. The stage's 36 differing bytes are that one byte and the worker's header in its reloc table (`KUIVRL01`): a 4-byte check and the worker's SHA-256. Every other binary of the build is the same |
| 3. The new reader | U at `1d54e56020a9`: `runtime_package.py verify` gives build `1d54e56020a9`, payload 361,512 bytes, CRC32 `C6FFC64B` |
| 4. Room and stack | Above |
| 5. Other readers | The installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same in B and U, and so are all 24 Windows CE recipes |
| 6. Host | All nine ways pass, the new `audio64_history` scenario in each of the four AUDIO64 ways. Place mutants, report tool: above |
| 7. Corpus (the owner's 178 sound-driver files, read in place) | AUDIO64 check: 18 admitted at 0xD040 with 12,160 frames, 6 refused. **Over the movie fill, all 18 standalone builds ran 1,000 commands: index 0x744 after the start-up in each, 16 stores, all at 0xD000, 8 from each of two instructions of the build's own history writer; none in 0xD010..0xFFFF; 0 not established.** Each build first reached outside sound memory twice: a read at 0x44504D44 and a write at 0x44511544, the first record (the model counts the first touch of each page). Pitch check passes. U equals B in both apart from the place. Take check: does not link in B or U |
| 8. Linked, on the new reader | The CD music route, the reader's VGA and `make test-game-vga`, hook put-back, TV 60, memory fit, the data-word proof (`xrl`) |
| 9. Reader inputs | `tests/test_stage_distribution.py` and `tests/test_nightly.py` pass |
| K-UI | `check_gui_lines.py --installed-has 618a538c`: PASS (`945f4e0a836c`) |

None of the spec's stop conditions occurred.

**Not rerun, as the spec says:** H1's routine and restart tests, S's
driver restart, 5b's memory fit on the originals, and the free
differential. Check 2 shows the worker differs only in the output's
literal. No independent review was run, and none was asked for. Fix A
does not touch launching, so there are no launch timings.

## Inputs

The originals were read in place; none is in the repository.

| Input | Used for |
|---|---|
| The owner's sound-driver archive: 178 files named by SHA-256, of which the 24 AUDIO64-lineage images (18 standalone builds, 6 hybrids and ARMCOM) are listed with full SHA-256 in `checks.txt` | Check 7 |
| CD music reader `c542d3eebd59` (delivered): 361,576 bytes, `bc9a48b3418a6f19f22d70fccfa1acdd2767c249c0d59332b2936b9e7f3c69e3` | CONTROL; rebuilt to the same bytes |

**Kinds of evidence:**
- **On the originals (ARM7 model):** each standalone build's history
  over the fill, and the output admitted on each.
- **Host model:** the history's stores against a running ring.
- **Linked admission:** route, VGA, put-back, TV and memory-fit tests on
  the packaged module.
- **Console:** none yet.

## On the console (asked for in the README)

Background loading On - New, CD music On, Virtual VMU Off, a cold boot each
time ([spec, section 5](cdda-fix-a-spec.md#5-the-console-run)):
- the Diagnostics first line, checked by the owner (no photo);
- **Spec Ops US:** two mission starts; music before the volume is touched;
  whether it is continuous and whether effects cut it; the report saved in
  a mission;
- **Toy Commander PAL:** five minutes, with the report saved while music
  plays;
- optional: Spec Ops' report saved at once if its music is missing at a
  mission start; a quiet MANATEE 2 game;
- `KUI/SURVEY/STREAM.TXT`.

The prediction is in [the spec, section 6](cdda-fix-a-spec.md#6-prediction-and-how-the-result-will-be-read).
