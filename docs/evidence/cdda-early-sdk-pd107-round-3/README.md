<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Early SDK pd 1.07 round 3: build evidence

13 December 2026 (CST, America/Chicago). Host and linked evidence only.
**No console test has run.** The spec is
[docs/cdda-early-sdk-pd107-round-3-spec.md](../../cdda-early-sdk-pd107-round-3-spec.md)
(the RAM-end tolerance); step 0, the deeper memory check, is
[cdda-early-sdk-pd107-round-3-step0](../cdda-early-sdk-pd107-round-3-step0/README.md).
The delivery is [docs/cdda-early-sdk-pd107-round-3-delivery.md](../../cdda-early-sdk-pd107-round-3-delivery.md).

The originals (the owner's CD-audio bundle of 20 November, 426 start-up
programs) were read in place by host programs that take their paths as
arguments and by `python3 -I`, from scripts kept here, outside the game
folders. No program, disc data or save is in this folder. The outputs
hold ids, results, addresses, counts, log lines and SHA-256 values.

## Baseline

- Base reader: `372697beaff9` (source `372697be`), accepted 13 December.
- Base K-UI: `3ec361b0fabb` (source `3ec361b0`), installed and accepted.
- The CART lease reader `be05b52800ec` stays on the card.
- Round start: the spec commit `4f425360`; `check_gui_lines.py` passes
  for the new K-UI (`outputs/gui/check-gui-lines.log`).

## Commits

| Commit | What it holds |
|---|---|
| `d4b26536` | Step 0: the deeper memory check (evidence) |
| `36dda6dc` | The reader's side (spec 3.3's switch `KUI_NATIVE_PD107_RAM_END`, bit 27 and recipe flag `TOY_PD107_RAM_END`; 3.5; 3.6), with host tests. The base K-UI still refuses the five |
| `fa18c7ba` | K-UI's side (3.4: `KUI_NATIVE_PD107_RAM_END_ALLOWED`, set on `games_retail.o` only; the span arm, the overlap arm and the log line), with host tests |
| `98e7183e` | The reader-inputs record: `34c33b165cf341dde69d988527ce12495d6b49666dd35de83d9cdaf7690b1e38` |
| this one | This folder |

## The two modules

| File | Build | Bytes | SHA-256 | Payload |
|---|---|---:|---|---|
| `retail-native-cdda-36dda6dc085a.kui` (the CD music reader) | `36dda6dc085a` | 368,584 | `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1` | 368,520, CRC32 `E09EB6B7` |
| `kui-runtime-98e7183e1f40.kui`, `kui-boot-98e7183e1f40.kui` (K-UI, identical) | `98e7183e1f40` | 3,896,288 | `b4fb080b24685837ded06f5a7c6516e7caa8cdfb84d1b7b904130b6bca41f3bd` | 3,896,224, CRC32 `1A03FAF3` |

The reader: `build.sh new` in a clean worktree at `98e7183e` (round 2's
recipe, the stream-ports recipe with `TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1
TOY_EARLY_SDK=1 TOY_PD107=1`, with `TOY_PD107_RAM_END=1`; label the
reader's side). Its descriptor: lease 0x47000, no title flag, published
word `0xF80003FF` (bit 27 beside round 2's `0xF00003FF`). K-UI: `gui.sh`
in a clean worktree at `98e7183e` (`source_dirty` false; ELF SHA-256
`d56de572…6e6c7d`, `outputs/gui/gui-receipt.log`).

## Room (spec 3.11, check 8)

`outputs/room.txt`, against `372697beaff9`:
- stage: `stage.bin` 360,072 → 360,328 (**+256**); stage end `8CED6288`
  → `8CED6388`. Under the 1 KiB stop.
- worker: `native-worker.bin` 52,768 → 52,864 (**+96**); free to the
  stack 3,684 → 3,588 bytes. Under the 512-byte stop.

## Checks (spec 5)

| # | Kind | Result | Output |
|---|---|---|---|
| 0 | original-backed host model | **PASS**, the stop rule did not fire: in all five, every allocator entry is the same with and without the lease, no request fails. Incoming's lowest free with the lease is 306,656 bytes. Incoming reads its top unit 32 times from `8C04F42C` (a line-feed walk over text the model does not load), recorded as the spec directs | step 0's folder |
| 1 | linked | **PASS.** `build.sh base` at `3ec361b0` gives `df4e520a…d65dbba5` (`372697beaff9`'s recorded bytes); K-UI rebuilt by gui-lines.md's recipe at `3ec361b0` gives `79bbe379…a1a14d24` (`3ec361b0fabb`'s) | `outputs/check1-builds.txt` |
| 2 | linked | **PASS.** `build.sh off` (the new source without `TOY_PD107_RAM_END`, label `372697beaff9`) is byte-identical to `372697beaff9`. Preprocessed without the switch by the off build's own three compile lines, `vmu_native_heap.c` (native and stage) and `vmu_native_stage_placement.c` equal `3ec361b0`'s, 3 of 3 | `check2.sh`; `outputs/check2.txt` |
| 3 | authored models | **PASS** in a clean worktree at `98e7183e`, switch on and off. Heap bottom (`heap-bottom`, `-pd107`, `-ramend`: 26,281, 28,791, 30,783 checks; the read callback fails the case on any address at or above `0D000000`); stage placement and bottom placement in their v201, pd107 and ramend states; the prepared release check (201,538,086 checks with the switch) and its worker copy (203,435,860, against the body with the switch off and on); `tests/run_native_exit_rules.sh` in all eight states, the new `ramend` included, each running `tests/test_games_native_cache.c` | `check3.sh`; `outputs/check3*.txt` |
| 4 | original-backed, production code | **PASS.** K-UI's launch check over the 426 with the packaged reader's bytes, base K-UI `3ec361b0` against `98e7183e`: exactly 583, 940, 941, 1107 and 1315 go from UNSUPPORTED to READY (driver 5, heap 7/4, exit 21, replayed, stored), each with "Native reader: SDK pool %08X+%u ends 32 bytes past main RAM (1.01's last unit)"; every other row equal apart from the module word (`0xF00003FF` → `0xF80003FF`); 868 to 870 READY as before; 292, 502 and 753 refused as before; READY 175 → 180. K-UI's production admission of the CART title route on `be05b52800ec`'s actual bytes: 140 cases pass | `route426.sh`, `route426.c`, `check4_compare.py`; `outputs/check4-*`, `outputs/gui/route-packaged.log` |
| 5 | linked | **PASS.** `f5052fc8` → `98e7183e`: the installed CD music reader `2169b7ca8619` (= its packaged bytes), the installed dual, the Test 84 dual and the physical root equal; the 24 Windows CE recipes do not differ; the CART lease reader rebuilt at `98e7183e` equals `be05b52800ec`'s packaged bytes | `check8.sh`; `outputs/check5-readers.txt` |
| 6 | linked | **PASS.** `make test-game-vga`; `tools/check_native_test_vga.py` on the new reader: VGA handoff, catalog and packaged boot stage | `outputs/gui/game-vga.log`, `outputs/check6-vga-module.txt` |
| 7 | linked | **PASS** as round 2's check 10 read it: the pins read the same at `3ec361b0` and `98e7183e` (Maple discovery, extent and the stage's check hold; the layout step and the relay as at the base). The witness test fails at its old statement, line 181 (175 at the base; this round's statement before it passes) | `outputs/check7-*` |
| 8 | linked | **PASS**, as Room above | `room.sh`; `outputs/room.txt` |
| + | linked | `runtime_package verify` on the K-UI, the new reader and `be05b52800ec`; `--verify-gui` of the K-UI against the staged software (1,556 checks); the CD music route test with synthetic modules (142 cases); `check_gui_lines.py` | `outputs/gui/` |
| + | linked | The switches' reach in K-UI's 264 compiles: `KUI_NATIVE_PD107_RAM_END_ALLOWED=1` on `games_retail.c` only; the reader's `KUI_NATIVE_PD107_RAM_END=1` on none; the RAM-end log line in the K-UI image | `outputs/gui/switch-reach.log`, `outputs/gui/new-line.log` |

The package's extract-and-verify is `package-verify.txt`.

## Where the spec was read

- `kui_vmu_native_pool_ram_end()` also requires the pool to begin at or
  above `0C000000`, so the tolerance cannot apply to a pool outside main
  RAM. The five's pools all do.
- The lifetime test: the generic `lease_valid_with_release` reads the
  release header through its callback; spec 3.6 leaves that path
  unchanged and bounded by the reader. For payload `8D000020` the test
  checks the prepared body (refused, no read) and the generic proof
  through a reader that refuses addresses at or above `0D000000`.
- The heap-bottom fixture uses Incoming, Puyo Puyo 4 (940) and Seventh
  Cross's pools; Tetris 4D's pool would overlap the fixture's owner
  cells at `0C300000`. The placement test covers all four pools.

## Known failures seen

Failing before this round, not repaired:
- `tests/test_games_native_witness.py` at its old statement (above).
- `tests/test_native_stage_discovery_scope.py` (stale source pin).
- Not run (the spec's checks do not name them): `toy-wire-linked-check`
  (known stop at `test_toy_cdda_page_relocate.c:135`), the route re-bind
  linked test at default sizes, `make test-toy-test-switches`, and the
  stage-end tests at the new stage end `8CED6388`.

## The independent read

Not run by this build. Run afterwards on 13 December 2026 by a separate
agent at high effort: no defect, four low-severity notes. See the
delivery record.

## Files

- `build.sh`: `new`, `off` and `base` reader builds.
- `check2.sh`, `check3.sh`, `check4_compare.py`, `check8.sh` (check 5),
  `room.sh`, `route426.sh`, `route426.c`, `gui.sh`.
- `package.py`: the archive; `package-README.txt`,
  `package-INVENTORY.json`, `package-SHA256SUMS.txt` are its copies;
  `README.template.txt` the console README's source.
- The two modules above.
