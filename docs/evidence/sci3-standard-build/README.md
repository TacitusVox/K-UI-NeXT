# SCI3 in the Standard reader: build and host gates (20 December 2026)

Source commit `7bb47ec` ("SCI3: the KUI_SCI3 switch for the Standard reader").
Recipe `Makefile.vmu-native-vmu-lite-paced-sci3-test`, which includes
`Makefile.vmu-native-vmu-lite-paced`, the recipe `tools/build_vga_sd.py` names
for `retail-boot.kui`. Everything here is host-checked. Nothing in this record
ran on a console.

## Modules [host]

See `modules.txt` (sha256, build, payload bytes, CRC32).

| | Build | Payload | CRC32 |
|---|---|---|---|
| KUI_SCI3=0 (control) | 7bb47ec8a800 | 264,356 | d8c895a8 |
| KUI_SCI3=1 | 7bb47ec8a800 | 261,396 | d1dcd6bd |

- The control is byte-identical to `Makefile.vmu-native-vmu-lite-paced` built
  from the same commit (`cmp`).
- Neither is the delivered `retail-boot.kui` (binding build 5032d31d211d,
  261,376 bytes). `build_vga_sd.py` rebuilds that file from older revisions
  with patches; this record compares against Main's recipe as it is today.
- The reader-inputs digest is unchanged:
  `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
- The stage-1 stand-alone module rebuilds to its delivered sha256
  (`553b2b0b...07cc`) with `BUILD_ID=2b6b9115bd54`, so the commit leaves the
  stream profile's bytes alone.

## Budgets against spec 14.1 [host]

Measured as `docs/evidence/sci3-spec/sizes.sh` measures them.

| Standard, Virtual VMU On | Today | Sketch | Built | Rule |
|---|---|---|---|---|
| Code | 12,104 | 11,304 | 11,364 | at most sketch + 64: met (+60) |
| BSS | 2,112 | 2,112 | 2,112 | unchanged |
| Free under the hook stack | 96 | 896 | 832 | |
| Resident stack walk (gate, of 1,232) | 768 | 664 | 672 | not deeper than today: met |
| Frame sum (package audit, of 1,232) | 1,160 | | 1,060 | |
| Save worker's private stack (of 4,096) | 1,492 | | 1,384 | |
| Worker stack walk (of 4,096) | 1,936 | | 1,936 | |

The first link forced SCI3's run reader out of line (`-u _kui_retail_sd_read_run`,
copying the old recipe's export of the old engine's entry point). That cost
180 bytes (code 11,544) and broke the code rule. The recipe exports only the
image reader; no gate needs the run reader as a separate frame.

## Gates [host]

`make -f Makefile.vmu-native-vmu-lite-paced-sci3-test KUI_SCI3={0,1} sci3-gates`,
both exit 0. Outputs: `gates-sci3.json`, `gates-control.json`.

- `tests/test_native_vmu_sci_rx_policy.py`: 5 tests, including the new SCI3 twin.
- `check_native_vmu_only.sci_rx_policy`: paced; `_feed_read` 104 bytes,
  `_wait_flag` 36 bytes, read by their base addresses; 6 of 6 mutations refused.
- `check_native_vmu_only.callgraph_stacks`: the whole walk, SCI3 as provider.
- `package_vmu_maple_observe.check_sd_stacks`, with the old entry point's
  name dropped from its frame list for SCI3.
- `make test-sci3`: 10 builds pass their own checks; transcripts differ only
  on lines marked by design (`test-sci3.log`). `make test-sci3-faults`: 48 of 48.
- `tests/test_native_vmu_only.py`, `test_native_vmu_lite.py`,
  `test_native_vmu_sci_rx_pacing.py`: pass with the edited audit.

## Not run, and why

- The whole `tools/check_native_vmu_only.py` audit refuses the control too,
  at the stage's resume publication ("linked game_resume cache
  mode/publication/owner restoration changed"), before its stack walk. It is
  not a driver check. The driver parts were run separately, as above.
- `package_vmu_maple_observe.py` as a whole belongs to the toy family: its
  gateway proof refuses the control. Only its stack check was run. It is a
  reader input (named by `Makefile.vmu-toy`), so it was not edited.
- `check_native_session_controls.py` and `check_vmu_native_persistent.py`'s
  lent-table checks are for the Background readers (spec 13.2).
- No VGA check and no `check_gui_lines`: no module from this build is being
  delivered. The owner chose to go to SCI4 for the Standard reader, so the
  console test will be SCI4's.
