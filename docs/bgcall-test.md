<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Call rule and intro recorder on Dead or Alive 2: build, rules and delivery (21 December 2026, CST)

Package `KUI-CallRule-DOA2-21DEC2026-2047CST-8ba142e721b5.zip`, 183,912 bytes, sha256
`f94f0026b3ab042d3d5686e29f03be631fd6fb9655fa6e9335ea5f440d0fa8e4`. Three console launches of Dead or Alive 2,
each with a 60 fps phone clip. Console: not yet run.

Built on Opus at high effort from [background-call-spec.md](background-call-spec.md), section 11 steps 1 to 3,
on the owner's go-ahead ("Build both, three launches", 21 December). Tags: [host] checked on the host, [console]
measured on the owner's Dreamcast, [code] read in this tree.

## Source commits

One behaviour change per commit; this record and the package evidence are separate.

| Commit | What | Spec |
|---|---|---|
| `8ba142e7` | Run reader: a GD call never waits on a run; a still guard (256 looks at the same stored count end the run) replaces `RUN_POLLS`. With its host checks. The only behaviour change | 5.1, 5.3, 7 (B and D) |
| `ea58bb43` | Read timer: the longest GD call (`MAXC`) as a fifth word on the run reader's timer row. Measuring only; on only with `KUI_BG_RUN=1` | 5.4 (A) |
| `850609be` | Intro recorder `KUI_BG_INTRO` on the timer control and the wide build. Measuring only; its own recipe | 4 (E) |

B went in before A: `MAXC` alone overflowed the run module (end `0x8c007eac`); with the rule it fits.

**Left out: the `IRQ` word (C).** With it the run module ends at `0x8c007eb4`, 20 bytes over `0x8c007ea0`. The
spec allows this without asking (5.5). So the run page cannot tell "runs' ends wait for calls" from "small reads"
on a slow result (9.5).

## Modules

All three from a clean checkout of `850609be`, each recipe's gates passing [host]:

| Folder | Build | Recipe | Bytes | Payload | CRC32 | Resident end | Stack |
|---|---|---|---|---|---|---|---|
| `1-BASELINE` | `850609be5ffd` | `Makefile.native-standalone-bgintro-test KUI_BG_TAIL_WIDE=0 … bgintro-gates` | 74,128 | 74,064 | `d3e8f49b` | `0x8c007e74` | 204 |
| `2-CALLRULE` | `8ba142e721b5` | `Makefile.native-standalone-bgtime-test KUI_BG_RUN=1 … bgtime-gates` | 76,232 | 76,168 | `bd31b1e7` | `0x8c007e90` | 228 |
| `3-WIDE` | `ea58bb43cff8` | `Makefile.native-standalone-bgintro-test KUI_BG_TAIL_WIDE=1 … bgintro-gates` | 74,156 | 74,092 | `8adce56a` | `0x8c007e94` | 204 |
| `RELEASE-COPY` | `5032d31d211d` | the release's file, for putting back | | 72,784 | `c3e5a00e` | | |

Limit `0x8c007ea0`; stack limit 240. The recorder's ring is 75 bins (12.6 s) with `LV`, the spec's largest choice,
on both recorder modules. The build IDs only tell the pages apart. Package evidence:
[evidence/bgcall-test/](evidence/bgcall-test/).

**Off builds [host].** From the same clean checkout every earlier module rebuilds byte for byte except the two
that carry the run reader with `KUI_BG_RUN=1`, which change by design: the run reader pair's control `553b2b0b…`,
the timer control `0698b83e…`, the read-pattern diagnostic `c76fff80…`, the phase breakdown `7db2078c…`, the
read-boundary timeline `51773d82…`, the tail trial `96757f0e…`, the END split `a64ece55…`, the wide trial
`47815fd6…`, the frame-row pair `50417ac5…` and `dc102496…`. Changed: the run reader `943d3b5d…` → `a3b7d0c5…`
(the rule), the timer with runs `ecfc49a2…` → module 2 (the rule and `MAXC`). The 24 "symbol in unexpected
section" linker warnings on the run module are there at `3cf35395` too, same count.

## Checks [host]

The call rule (B, D):
- `tests/bgrun_demand.c`, ASan and UBSan, spec 7.1 to 7.4: a call during a run delivers no wait and the run
  stays live; stepping the wire in 32-byte steps, the third block is whole at byte 1,632, one call then
  delivers exactly 3 and the next 0; with the wire's delay at 0 one call sorts exactly 64 across a run's end;
  calls with no run before or after deliver 20 or finish the read; byte-exact compare. 1,083 calls, 6 without a
  run. Every call looked at the run's count at most once. **The same checks fail on the old `retail_async.c`.**
- `tests/test_bgrun.c` (`run_bgrun.sh`): 16 scenarios, 9,314 reads, 0 failures, both sanitizers. New: a run that
  stands still while it reads as running lives through 255 looks and ends at the 256th, and the read completes
  byte-exact (resume 0 and 1); a healthy run looked at 10,000 times in a row never trips the guard.
- `tests/bgrun_faults.py`: 35 of 35 deliberate faults caught, including two new ones (guard removed; guard trips
  at the first still look).
- Shared suites: `test-retail-async` 221,287 checks, the native hybrid's 23,130, `test-sci-stream`, SCI3 demand
  models (ubsan 15,838 checks, asan-ubsan 10,468). PASS.

**One check changed by design:** `tests/test_retail_async_standalone.c`'s run case required a call to deliver at
least 20 blocks. Under the rule a call that meets a run returns with what is stored, so the check is now "at
most 64" (one call never sorts more than the run's ring).

`MAXC` (A): `tests/test_bg_time.c` case 9 (longest 50, then 6,251 across the timer's zero; never shrinks);
`check_bgtime_report.py` runs the linked report in the SH model with the five-word row (24 cases). PASS.

The recorder (E):
- `tests/test_bg_intro.c`, ASan and UBSan, 11 cases (spec 4.4): each field's count and its stop at the full
  value, a call that crosses a bin edge, skipped bins, more than 75 skipped, TMU0 passing zero, the ring's wrap,
  `AT`, `MARK`, `NOW` and each bit of `LV`. In the recipe's gates. PASS.
- The linked report in the SH model (`--intro`): page 1 with the `IN AT MARK NOW LV` row, only the display and
  one TMU0 read, the ring and the timer's words unchanged. 24 cases, PASS on both recorder modules.
- **Not covered:** page 2 (the ring) is not run in the SH model; only page 1 is. Page 2 is 15 calls of the same
  `retail_display_values` with an empty legend; the empty legend is the OCRAM profile's existing path.
- Wide build only: the wide rule's host test (280 cases, 184,546 checks). PASS.

Package: ZIP unpacked fresh, `sha256sum -c` OK, `runtime_package.py verify` OK on all four modules.
K-UI: `check_gui_lines.py --installed-has 63b5e1f4` PASS on the installed `90dc5a7618f5`.

## What the tester does

Package README, from spec 9.2. Same mode, character and first opponent on the same stage in all three launches
(Leon, if easy). Film at 60 fps from the loading screen before the first fight.

- Launches 1 and 3: press return when the first fight's GET READY appears; keep filming until the second page
  has gone; photograph both pages.
- Launch 2: film at least to the first GET READY; play the three fights; return; photograph the page.

## The rule for launch 2, written before the run

Numbers as the page shows them (hex) and in decimal.

Validity (all four, or the launch does not count):
- `SD CRC` = 0 and `SD TOK` = 0;
- `TCR` = `00000002`;
- `SECT` ≥ 5,000 (`00001388`);
- `RUN BLK` × 10 ≥ `SD DMA` × 6.

| Part | Rule |
|---|---|
| Calls | `MAXC` ≤ 6,250 ticks (`0000186A`, 8.0 ms) |
| Intro | launch 2's longest held run in the first intro ≤ launch 1's, same opponent |

Both hold: **PASS**. Either fails: **FAIL**.

The clips, as in [bgframe-result.md](bgframe-result.md): every frame against the one before it, grey at 320×180,
mean absolute difference; a frame below the threshold is held. The threshold is set once from launch 1's clip
(the valley between camera noise and motion; 0.7 on 21 December) and used unchanged on launches 2 and 3. A held
run is consecutive held frames with motion on both sides; a phone-skipped gap (33.4 ms between frames) is not a
held frame. The intro runs from its first frame after the loading screen to GET READY. Held runs are given in
frames and in ms.

Beside the gate, not pass or fail: `WAIT` / `SECT` ≤ 1,540 ticks. Over it, a pass reads **PASS, READS SLOWER** and
goes to the owner as a trade.

Reported, not part of the rule: `CALL` / `SECT` against 841; `RUN SHORT`, `SD CMD`, `SD OVR`; held frames in the
first intro as a share, against launch 1's; from clips 1 and 2, loading screen's first frame to the intro's first
frame, and from there to GET READY.

If the opponents differ, the intro part is not scored and the launch is repeated only if the owner wants.

## Reading launches 1 and 3 (spec 9.4)

Not pass or fail. Validity for a ring: `TCR` = `00000002`, and at least one bin in the intro with blocks
(`BB` or `II` not 0).

Each ring word, high digits first: `CC` (ticks in GD calls ÷ 512; `FF` = the whole bin), `BB` (blocks by calls ÷ 2),
`II` (blocks by the reader's interrupt ÷ 2), `M` (calls over 4 ms entered with interrupts open), `R` (reads
started). The newest bin is word `AT`; the one before is `AT` − 1 (wrapping at 75); each bin is 167.77 ms; the
newest began (`~MARK` & `0x1FFFF`) ticks before the last call's end.

1. In each clip find the frame where the picture gives way to the return page; place the ring on the clip; mark
   the held runs of 5 frames or more on it.
2. For each hold covering a whole bin, read those bins against the spec's table 3.5, and the same stretch of the
   other launch; for a shorter hold read the bins it touches, with less weight.
3. Say which row of 3.5 the pages show, with the words quoted, or that none fits.
4. Launch 1 alone, over the intro's bins: blocks by calls and by the interrupt, reads started, blocks a read.
5. `LV`: the levels the long calls came at.

The spec's expectation [inference, to be tested]: if the latch explains the freeze, wide's frozen bins read near
`FDEB000x` (calls take the bin, the interrupt brings nothing) and launch 1's same stretch does not.

## What follows (spec 9.5)

| Result | Next |
|---|---|
| PASS, reads inside the line | the rule stays in the run reader; the owner picks the next step of section 10 (other Background games, asked first) |
| PASS, READS SLOWER | the owner's choice; without the `IRQ` word the cause (runs' ends wait for calls, or small reads) is not told apart |
| `MAXC` over 6,250 | fail by the gate; `RUN SHORT` and `SD CMD` say whether a single-block stretch is behind it |
| intro holds longer than launch 1's | fail; the rings of 1 and 3 say what the intro's reads look like |

## Not checked

- One launch each.
- The rule runs only where runs are built in: today the stand-alone New reader on SCI3. Other Background games are
  not tested here; that is asked first.
- Interrupt time inside runs (the `IRQ` word did not fit).
- Page 2 of the recorder in the SH model.
- The clip threshold is set from launch 1's clip, not fixed in advance.
