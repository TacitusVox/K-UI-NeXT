# SCI4 in the Standard reader: build and host checks (20 December 2026)

What was built from [`docs/sci4-spec.md`](../../sci4-spec.md) (section 15) and what the host checks
show. Everything here is host-checked or a count of a link. **Nothing here ran on a Dreamcast.**

## Commits

| Commit | What |
|---|---|
| `a8da35c` | Commit 0. SCI3: TDRE read again after a capture has turned the transmitter on (spec section 17, finding 1). Block profile only. |
| `8a63c0d` | Commit 1. SCI4 behind `KUI_SCI4`: bytes as sent, the CRC16 taken while the block arrives, the bit-order question. SCI3's wait order. The test recipe `Makefile.vmu-native-vmu-lite-paced-sci4-test`. |
| `0f22e11` | Commit 2. SCI4's shorter wait between two bytes; the marker `__kui_sci4_credit_max_polls` = 200000 and the audit's bound. |

After each commit the reader-inputs digest printed
`e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`: no delivered recipe changed.
Main `fa29279` is in the branch.

## Modules [host]

Built from a clean checkout of each commit, `BUILD_ID` the commit's first twelve hex digits.
[modules.txt](modules.txt) has the sha256 of each file.

| Module (`retail-native-vmu-lite-paced.kui`) | Recipe | Build | Payload | CRC32 |
|---|---|---|---|---|
| Control: today's driver | `...-sci4-test KUI_SCI3=0 KUI_SCI4=0` | `0f22e1181db5` | 264,356 | `a1be9484` |
| SCI3 | `...-sci4-test KUI_SCI3=1 KUI_SCI4=0` | `0f22e1181db5` | 261,412 | `2e90a41a` |
| **SCI4** | `...-sci4-test KUI_SCI3=1 KUI_SCI4=1` | `0f22e1181db5` | 262,004 | `243c1f91` |
| SCI4 at commit 1 | the same, at `8a63c0d` | `8a63c0de9c45` | 262,004 | `0dd0b200` |

- The control is byte-identical to `make -f Makefile.vmu-native-vmu-lite-paced` from the same commit
  (`cmp`).
- With `BUILD_ID=7bb47ec8a800`, the label of the sketch's measurements, the SCI4 module is the spec's
  sketch module byte for byte (sha256 `cea97e8f...70d7`), and `KUI_SCI4=0` gives commit 0's SCI3 module
  (`d27e5d5d...1980`).
- The stage-1 stand-alone module rebuilds to its delivered bytes after commit 0
  (`553b2b0b...07cc`, `BUILD_ID=2b6b9115bd54`): the stream profile has no capture.

## Budgets against spec 15.3 [count; host]

| Standard reader | Today (control) | SCI3 | SCI4 | Stop rule | |
|---|---:|---:|---:|---|---|
| Code, bytes | 12,104 | 11,368 | 11,516 | at most 11,548, below 12,104 | met |
| BSS, bytes | 2,112 | 2,112 | 2,112 | 2,112 | met |
| Free under the hook stack, bytes | 96 | 832 | 704 | at least 672 | met |
| Resident stack walk (of 1,232) | 768 | 672 | 684 | at most 768 | met |
| Frame sum (of 1,232) | 1,160 | 1,060 | 1,072 | at most 1,160 | met |
| Save worker's private stack (of 4,096) | 1,492 | 1,384 | 1,396 | at most 1,492 | met |
| Worker stack walk (of 4,096) | 1,936 | 1,936 | 1,936 | at most 1,936 | met |

Commit 0 costs SCI3 4 bytes of code and no free room. Commit 1's module has the same code size as the
final one; its feed is 172 bytes against 168.

## Gates [host]

`make -f Makefile.vmu-native-vmu-lite-paced-sci4-test KUI_SCI3=… KUI_SCI4=… sci3-gates`, exit 0 for
the control, SCI4 and commit 1's SCI4: [gates-control.json](gates-control.json),
[gates-sci4.json](gates-sci4.json), [gates-sci4-commit1.json](gates-sci4-commit1.json).

- `check_native_vmu_only.sci_rx_policy`: paced; SCI3 and SCI4 markers; the credit marker 200000; the
  feed (168 bytes) holds both base addresses, the uncached alias and the 200000; the flag wait (36
  bytes) its 10000; 6 of 6 mutations refused. `tests/run_sci3_standard_gates.py` now also requires the
  audit's SCI4 answer to match the marker.
- `tests/test_native_vmu_sci_rx_policy.py`: 5 tests pass with the edited audit.
- The stack walks and frame sums of the table above.

## Host model [host]

- `make test-sci3` ([test-sci3.log](test-sci3.log)): exit 0. The SCI4 build's wire record equals today's
  driver's in all 39 scenarios (4,040 lines), as SCI3's does; 12 builds pass their own checks, among them
  SCI4's (eight checks, the bit-order question included) and SCI4 with retry (nine).
- The model's careful flag rule (`strict_witness`) is on for every block build since commit 0, the
  delivered drivers included. All pass.
- `make test-sci3-faults` ([faults.txt](faults.txt)): 67 of 67 deliberate faults caught: SCI3's 48,
  commit 0's `no-read-after-capture`, and SCI4's 18.
- In commit 1's wait order, dropping the flag wait was harmless: the credit wait read SSR as well. That
  commit planted the same mistake as both reads gone (`sci4-flags-unread`), which was caught; commit 2
  plants it as the flag wait dropped (`sci4-flag-wait-dropped`).
- The two audit faults of the spec (the feed through the cached address; the credit bound 10,000) were
  tried on the sketch, whose module these commits reproduce byte for byte. They were not rerun.

## VGA and K-UI [host]

- `make test-game-vga`: PASS (64 profiles).
- The control's and SCI4's stages link the same 155 VGA symbols at the same addresses. All have the same
  bytes except `_kui_native_vga_handoff` and `_kui_game_vga_source_sha_matches.constprop.0`, whose literal
  pools point at BSS words that moved 0x940 lower with the smaller resident. The 2,816-byte profile
  table is identical.
- K-UI's binding generator, `tools/native_standard_manifest.py --build <SCI4 build>` from the clean
  commit: PASS, source not dirty, payload 262,004, profile offset 123,296, normalized payload sha256
  `8f5974c7...2b82` ([standard-manifest-sci4.json](standard-manifest-sci4.json),
  [vga-standard-sci4.h](vga-standard-sci4.h)). That header names the SCI4 module in MANIFEST's place;
  the test K-UI takes its block under the name of a fifth entry (spec section 14).

## Not run

- Nothing on a console.
- The whole `tools/check_native_vmu_only.py` audit: it refuses the control too at the stage's resume
  publication, before the driver (as in SCI3's Standard record).
- `check_gui_lines.py`: no K-UI is built in this record.
