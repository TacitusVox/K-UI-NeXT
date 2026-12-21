# SCI3 build record: the stand-alone New reader (20 December 2026)

What was built from [`docs/sci3-spec.md`](../../sci3-spec.md) and what the host checks show. Every
figure here is host-checked or a count of a link. Nothing here ran on a Dreamcast.

## Commits

| Commit | What | Shows |
|---|---|---|
| `231f058` | SCI3: the driver and its host tests (`src/experimental/sci3/sci3.c`, `tests/`, `make test-sci3`, `make test-sci3-faults`) | 8 comparisons with today's driver identical, 10 own-check builds pass, 48 of 48 deliberate faults caught. Digest unchanged. |
| `2b6b911` | SCI3: the `KUI_SCI3` switch for the stand-alone New reader (`Makefile.native-standalone-sci3-test`), the marker, the gate twins of spec 13.1 | Below. Digest unchanged. |

Main `fa29279` is in the branch (nothing on Main after the merge base). The reader-inputs digest prints
`e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273` after both commits, as before: no
delivered recipe changed. `sci3.c` and the test recipe are not reader inputs.

## The two modules

Both from `2b6b911`, `make -f Makefile.native-standalone-sci3-test KUI_SCI3=1` and `KUI_SCI3=0`.
Installed path for either: `KUI/apps/games/retail-native-standalone.kui`. [modules.txt](modules.txt)

| Module | Build | Payload | CRC32 | SHA-256 |
|---|---|---|---|---|
| SCI3, with the SD counters on the return screen | `2b6b9115bd54` | 73,492 | `f5a42ddf` | `553b2b0bf64af7cf72cd0b73f7da66810dd25fb301426fe7ee6e2917658407cc` |
| Control: today's driver, the delivered recipe unchanged | `2b6b9115bd54` | 74,412 | `71d8f5c8` | `8a6b2b9ee40f175eabf078303cbe64a7fc05179e714dafec4576add11aaf0567` |

The control is byte-identical to `make -f Makefile.native-standalone-general` from the same commit
(checked). Only the SCI3 module carries `__kui_sci3_resident` and `__kui_native_stream_report_resident`.

## Budgets (spec 14) [count]

| | Today (control) | SCI3, no counters | Spec's sketch figure | SCI3 with counters (the test module) |
|---|---|---|---|---|
| Code (resident image) | 12,272 | 11,216 | 11,216 | 11,352 |
| BSS (data: 4 bytes in all four) | 3,712 | 3,712 | unchanged | 3,712 |
| Free below the hook stack | 32 | 1,088 | 1,088 | 960 |
| Stack, `check_retail_stack.py` worst | 220 | 204 | 204 | 208 (the counters' screen; 204 on the driver's path) |

Stop rules 2 to 4 hold: code equals the sketch figure, data unchanged, stack below today's 220. With the
64-byte margin the test module needs 272 of its 304 bytes. [stack-sci3.json](stack-sci3.json),
[stack-control.json](stack-control.json)

The SCI3 figures without counters are from a throwaway build of the same recipe with
`-DKUI_NATIVE_STREAM_REPORT=1` filtered out; it is not packaged.

## Gates (spec 13.1) [host]

`make -f Makefile.native-standalone-sci3-test sci3-gates` passes ([sci3-gates.log](sci3-gates.log)):

- **Stack walk** (kind 2). `tools/check_retail_stack.py` drops the old stream's indirect-call line for a
  call graph that holds `sci3.c`, refuses one that holds both drivers, and takes one reader's `.ci` file.
  Three unit tests in `tests/test_retail_stack_graph.py`. Today's reader walks as before (220).
- **The report's checks.** `tests/test_native_stream_report_scope.py` (kind 2: `sci3.c` added, it
  preprocesses identically with and without the report flag) and `tools/check_native_stream_report.py
  --self-test` (kind 1, unchanged) pass on the SCI3 module.
- **The demand proof** (kind 3). `tests/run_sci3_demand.py` builds the delivered test file
  `tests/test_retail_async_standalone.c` and the scheduler with `sci3.c` in place of `sci_stream.c`, on
  the same model (`tests/sci_stream_model.h`) with SCI3's registers added
  (`tests/sci3_demand_model.h`). Its result rows are identical to `tools/run_native_standalone_demand.py
  --structural` in both modes (15,838 and 10,468 checks, 17 and 15 byte-exact requests, 5 route-loss and
  3 cancel cases). No expectation changed. Two faults planted by hand in `sci3.c` (the CRC check
  skipped; one byte of a programmed block flipped) both failed it. [sci3-demand.json](sci3-demand.json)
- **`tools/native_standalone_symbols.py`** and **`tools/runtime_package.py verify`** pass in the build.

Not run, with the reason:

- `tools/check_native_standalone_reader.py` is the Dead or Alive 2 pilot's audit: it requires the
  pilot's 64-slot geometry and the original DOA2 executable. The general reader is never audited by it.
  Unchanged.
- `tests/test_native_standalone_relay_publication.py` fails with "Wrong C relay target/alias" on both
  modules and on the delivered recipe's own build from this commit: a stage check, failing on this Main
  before SCI3. Not investigated here.

## Found on the way

- `Makefile.native-standalone-stream-report` does not link on this Main: the resident ends 96 bytes into
  its guarded stack with today's driver (64-slot map). With SCI3 the same counters fit with 960 bytes to
  spare beside the 128-slot map. This is why the stage's control has no counters (spec 17.2, amended).

## VGA and K-UI

- `make test-game-vga` passes (64 profiles). Both stages link the same 159 VGA symbols; every one has
  the same bytes in both except `_kui_native_vga_handoff`, whose literal pool points at three BSS words
  that moved 0x3a0 lower with the smaller resident. The 2,816-byte profile table is identical.
- `python3 tools/check_gui_lines.py --installed-has 7423a8b`: PASS, the installed K-UI `67db511b7a9d`
  contains the stand-alone reader's admission. K-UI is not changed.

## Unmeasured

Everything on the console: the stage (spec 17.2) is the first time SCI3 runs on a Dreamcast. The save
worker's stack gates do not apply (this reader lends nothing).
