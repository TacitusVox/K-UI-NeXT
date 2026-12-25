<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: step 0 of the F-1 later kinds round 1b build (14 December 2026)

The spec's step 0 ([the round 1b spec](../../cdda-f1-later-round-1b-spec.md),
section 5) again, on the build's own tree, before commit 1: the study's
`run.sh` sections 3 to 9 with the build's sources at the real stage end,
and the standing check (the first submission on the model) for
Vigilante 8: Second Offense (PAL 1399, US 1400) and the controls MDK2
(PAL, 681) and Star Wars Demolition (PAL, 1232). The base is round 2's
pair (K-UI `31305dc93085`, reader `76ed0379abc9`, source `31305dc9`),
so every K-UI run carries round 2's switches and the new word is
`0xFD8003FF`. Host work only: no console run. This folder holds
scripts, addresses, flags, sizes and hashes. It holds no program bytes,
disc data, trace lines, memory dumps or saves.

## The answer

**Every check passes; no program is refused, and the lock check answers
STATE (-4) for all four, never POINTER (-3) or CONFLICT (-5).** [program]
[count]

| Check | Result | Output |
|---|---|---|
| The census (`drivers426.c`, the build's tree, the switch on) | Exactly three programs differ: 1398 (Second Battle, J) 1 → −3 (refused); 1399 and 1400 family 2 → 3, `lock_expected` `8C0305FC` → `AC0305FC`. The base census equals the diagnosis's; the build's equals the spec's `drivers426-proto.jsonl`. Base: family 1 218, 2 130, 3 2, none 73, −3 3; build: 218, 127, 4, 73, 4 | `census.txt`, `drivers426-build.jsonl` |
| Head entries (3.2) | 1398: one, the halfword at `8C05B564` (half of the RAM word `8C05B11C`) decodes as a BSR into the head (+0x80): refused, as the spec says. 1399, 1400: none | `head-entries.txt` |
| The closed-form pool (3.3) | 1399 `8C34E1C0`, `0x00CADE40` bytes; 1400 `8C34DEA0`, `0x00CAE160`; both end at `8CFFC000`; as the spec | `form2-pool.txt` |
| K-UI over the 426, with the SDK proof record (`SDP=1`) | The build's K-UI with `0xFD8003FF`: exactly 1399 and 1400 change, family 2 → 3, records `c8e5c30a…` and `2010d005…`, with "Native reader: controller start-up, second form"; READY 191 = 191 | `compare-proto-bit23.txt` |
| Round 2's word, or the withdraw value 0 | 1399 and 1400 READER_TOO_OLD with the standalone candidate; READY 189 | `compare-proto-round2-word.txt`, `compare-proto-withdrawn-bit23.txt` |
| Round 2's K-UI with `0xFD8003FF`; the build's tree with the switch off | No row differs | `compare-base-kui-bit23.txt`, `compare-proto-switch-off.txt` |
| The harness without the SDK proof record | READY 189, READER_TOO_OLD 3: MDK2 PAL and US (681, 682) need the harness's proof record; with `SDP=1` both are READY (191). The harness's artifact, not a change | `compare-harness-sdp.txt` |
| The stage over the 191 records at `8CED6F08` (the new reader's end) | 189 give the base stage's answers; 1399 and 1400 now replay (calls `8C05BAC8`/`8C05BACA`/`8C05BACE`), release head, coherence and placement true, the stack's reserve true (today's rule false); 191 of 191 release head, coherence and placed | `stage426-build-records.txt`, `stage426-base-records.txt` |
| The standing check, lock word and manager cell after the Maple initializer call | 1399 `AC0305FC`, `8C333660`; 1400 `AC0305FC`, `8C333340`; 681 `AC0A8448`, `8C4EFD24`; 1232 `AC02AFAC`, `8C3854AC`: each matches its family and the record | `lock-*-maple.json` |
| The worker's proof on that dump | STATE (−4) after 66 reads for all four (the source cell, manager+0x10B0, not yet written) | `lock-*-maple.json` |
| Every term (`terms.c`) | 26 for each; 24 hold; 2 refuse, both set by the submission (manager+0x10B0 the source, and the lock byte 0x80) | `terms-*.txt` |
| The gate's words at the driver initializer's entry | IMASK 15 (`SR 600000F1`) for all four; the lock cell holds the alias through both views; the lock byte 0 through both | `gate-entry.txt` |
| The census guard | Base: 1399, 1400 and 780; the build: 780 only. The round adds none | `census-guard.txt`, `p2join.txt` |

## How it was run

`run.sh`, with `stage_f2b.sh` (the spec's `stage_f2.sh` with round 2's
stage switch), from the build worktree at `40599f74` with the build's
sources in the working tree (`trees.txt`: the diff and its SHA-256):
- the trees: `git archive 31305dc9` (the base) and the working tree
  (the build);
- the module copies: host-only copies of the accepted reader
  `36dda6dc085a` with round 2's word and with `0xFD8003FF`
  (`module_bits.py`); the production admission of the delivered reader
  bytes is the build's check 4;
- the tools: the spec's `route_run.sh`, `terms.c` and `p2join.py` (on
  the diagnosis's `normscan.py` and `startform.py` outputs), the
  diagnosis's `drivers426.c` and `lockcheck.c`, and round 1's
  `stage_check.c` (`inputs.txt` lists them with their SHA-256, and the
  programs' hashes);
- the model (pd 1.07 round 3's `emu_r3s` generator, as round 2's step
  0) to the Maple initializer's return and to the driver initializer's
  entry (`model-*.json`: registers and watch counts only).

The owner's programs were read only through a `python3 -I` mirror
script kept outside their folder, into scratch copies; the copies, the
dumps and the record files were deleted.
