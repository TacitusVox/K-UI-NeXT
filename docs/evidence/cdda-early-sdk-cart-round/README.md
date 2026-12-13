<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Early SDK CART fix: build evidence

13 December 2026 (CST, America/Chicago). Host and linked evidence only.
**No console test has run.** The spec is
[docs/cdda-early-sdk-cart-spec.md](../../cdda-early-sdk-cart-spec.md); the
diagnosis it builds on is
[cdda-early-sdk-cart-2026-12-12](../cdda-early-sdk-cart-2026-12-12/README.md).
Packaging and the independent read are later steps, not recorded here.

The originals (the owner's CD-audio bundle of 20 November) were read in place
with `python3 -I` and by host programs that take their paths as arguments,
from scripts kept here, outside the game folders. No program, disc data or
save is in this folder.

## Baseline

- Remote Main `2a1679b4`, unchanged since round 1 and an ancestor of the
  branch: no merge.
- Base: `28836e05` (round 1's source; only docs changed after `daa1ec03`).
  Round 1's reader rebuilt there by `build.sh base` gives
  `2fa4d805…9a702865`, the accepted `2e92c839c1aa` bytes
  (`outputs/check4-switch-off.txt`).
- K-UI: `daa1ec0316e1`, not rebuilt.

## Commits

| Commit | What it holds |
|---|---|
| `8f3c7caca525` | The stage change (spec 3.1) in `src/core/native_sdk_sci_family.inc`, under `KUI_NATIVE_SCI_EARLY_LOOP`, and its host test in `tests/test_native_sdk_sci_early_family.c` |
| `77142457` | The reader-inputs record: `reader_inputs_sha256` `1e6cb02c8e923b60c108d3e69a7f8548063547cda3acbc5ebfd3be2c71e23a81` from `tools/stage_distribution.py --print-reader-inputs` at `8f3c7cac` |
| this one | This folder |

## The new reader

| File | Build | Bytes | SHA-256 | Payload |
|---|---|---:|---|---|
| `retail-native-cdda-8f3c7caca525.kui` | `8f3c7caca525` | 366,372 | `8af846530b7cb2496d674fa854b35dedf55eb8f1732a9c8fc14fb2a88620c49d` | 366,308 bytes, CRC32 `50288D09` (`outputs/check6-admission.txt`) |

Built by `build.sh new` (round 1's recipe: the stream-ports recipe with
`TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1`) in a clean worktree at
`8f3c7cac`. The reader-inputs commit changes no build input.

## Room (spec 3.3, check 7)

`outputs/room.txt`, against `2e92c839c1aa` rebuilt at the base:
- stage: `stage.bin` 357,864 → 358,116 bytes (**+252**; `.text` +192,
  `.rodata` +60); stage end `8CED59E8` → `8CED5AE8` (+0x100). Under the
  1 KiB stop.
- worker: `native-worker.bin` 52,512 bytes in both, and byte-identical with
  each build's label masked; free to the stack 3,940 bytes in both.

## Checks (spec 4.2)

| # | Kind | Result | Output |
|---|---|---|---|
| 1 | original-backed, production code | **PASS.** The diagnosis's rerun (steps 1 to 5) with the prototype's two builds replaced by builds of the new source: all eight outputs equal the stored ones, `all.jsonl` and `compare.txt` included. At the 354 start-up calls the model reaches, the new source changes exactly the 10 answers from −1 to 1 (455, 1280, 1289-1296); 344 unchanged; switch off, 354 of 354 equal to the base | `check1.sh`; `outputs/check1.log`, `check1-compare.txt` |
| 2 | original-backed | **PASS.** `static_all.py` with the new source: equal to the stored `static-all.txt` (−1 10, 0 256, 1 in 160: 129 reviewed, 31 loop with syInt 1.05's routine). On the memory at the start-up call, `early_family()` gives 1 with the nesting handler selected: CART `8C0DBDC4`, Super Speed Racing `8C0DBB44` | `check1.sh`, `live_family.c`; `outputs/check2-static-all-new.txt`, `check2-live.txt` |
| 3 | authored model | **PASS.** Switch on: the four cases (loop fixture with syInt 1.05's routine admitted with the nesting handler; each of the nine loads naming another word, the reviewed routine before the loop initializer, and the 1.05 routine before the reviewed initializer, each −1 for the nesting handler while the plain one stays admitted). The existing cases pass: 827,803 checks with the switch off, equal to the base test on the base source | `check3.sh`; `outputs/check3-host-test.txt` |
| 4 | linked | **PASS.** New source, `TOY_EARLY_SDK=0` at label `87b0cf7e4123`: `971504bf…a702a701`, the accepted bytes. Round 1's source at label `2e92c839c1aa`: `2fa4d805…9a702865`. Without the switch the preprocessed `native_sdk_sci_family.c` and `native_sdk_sci_route.c` equal the base's. The other readers (CD music `2169b7ca8619`, installed dual, Test 84 dual, physical) are equal before and after, and the 24 Windows CE recipes do not differ | `build.sh`; `outputs/check4-switch-off.txt`, `check4-readers.txt` (`docs/evidence/cdda-f1-round-1/readers.sh 28836e05 8f3c7cac`) |
| 5 | linked | **PASS.** `make test-game-vga` (64 profiles); `tools/check_native_test_vga.py` on the new build: VGA handoff, catalog and packaged boot stage | `check56.sh`; `outputs/check5-vga.txt` |
| 6 | linked | **PASS.** `runtime_package.py verify` on the new module (build `8f3c7caca525`, CRC32 `50288d09`) and on K-UI `daa1ec0316e1` (round 1's evidence copy, CRC32 `4703a32c`); `stage_distribution.py --output`, then `--verify-gui` of that K-UI against the staged modules; K-UI's production CD music route admission of the exact new module, 122 cases; `check_gui_lines.py --installed-has c0f17b54` | `check56.sh`; `outputs/check6-admission.txt` |
| 7 | linked | **PASS.** Stage +252 bytes, under the 1 KiB stop; worker unchanged | `room.sh`; `outputs/room.txt` |

## Known failures seen

None: the known failing targets (the witness test, `toy-wire-linked-check`
at `test_toy_cdda_page_relocate.c:135`, the route re-bind test with its
built-in sizes, `make test-toy-test-switches`) are not among checks 1 to 7
and were not run.

## Where the spec was wrong

Each time the reading that changes least was taken.

1. **Check 4's switch.** The change has no switch of its own: it sits under
   `KUI_NATIVE_SCI_EARLY_LOOP`, which `TOY_EARLY_SDK=1` sets. So "switch off"
   gives `87b0cf7e4123`'s bytes, as check 4 says, and `2e92c839c1aa`'s bytes
   come from round 1's source (`build.sh base`). The preprocessed source
   without the loop switch equals the base's, so every build without it
   (K-UI, the other readers) compiles today's code.
2. **The prototype's parameter.** `proto.py` adds `bool loop` to
   `early_nesting_common()` unconditionally. The build makes the parameter,
   the argument and the fingerprint choice macros, empty without the switch,
   so 3.1's "off the switch the preprocessed source is today's" holds
   token for token. The answers are the prototype's (check 1).
3. **The nine-role table (section 8).** It sits in `early_nesting_common()`,
   as a static 27-byte table (offset, register, value index) over six
   computed values, beside today's four-entry table.
4. **Check 1's labels.** `compare.py` names its second build "prototype"; in
   this run that build is the new source.
5. **Check 3's fixture.** The test has always built its fixture from an
   original (none of its bytes are embedded). The loop fixture keeps the
   reviewed fixture's stubs and handlers (Monaco Grand Prix (US), which pass
   the same fingerprints) and takes the loop initializer and syInt 1.05's
   routine from CART (`--loop PATH`, required when the test is built with the
   switch). "One of the nine loads naming another word" is run for each of
   the nine loads in turn (its literal + 4), not as a bit sweep. The test has
   no make target, before or now; `check3.sh` builds and runs it.
6. **Check 6's admission.** The CD music reader is manual-copy only and not in
   the staged distribution, so `--verify-gui` checks K-UI against the staged
   modules alone. The exact new module's admission by K-UI's production code
   is `make test-games-native-cdda-route CDDA_READER_MODULE=...`, as round 1
   ran it; the K-UI source there is `daa1ec03`'s (the one source change is
   the stage's, built into K-UI without the switch).
7. **The room estimate.** +0.2 to 0.4 KB estimated; +252 bytes measured.

## Not established

- Any console behaviour. Whether CART and Super Speed Racing start, keep
  their pad and play their music on the nesting handler is the console
  round's question (spec 5.2), with everything under the spec's "Not
  established".
- The stage-end tests (`tests/test_stage_tv60.py`,
  `test_stage_memory_fit.py`, `test_stage_low_keep.py`) and the linked
  re-bind test at the new stage end `8CED5AE8` were not run: the spec's
  checks do not name them (round 1 ran them under its own check 8). The stage
  end moved by 0x100 bytes.
- The stage's own SH code was not executed; the route code was, on the host.
- The independent read and packaging: separate, later steps.
