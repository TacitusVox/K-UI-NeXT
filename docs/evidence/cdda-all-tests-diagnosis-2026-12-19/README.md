<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the all-tests round's two stops, read on the host

For [cdda-all-tests-diagnosis.md](../../cdda-all-tests-diagnosis.md),
20 December 2026. Host reads only. Nothing was built, and nothing here ran
on a console. The console files are the round's own
([console-2026-12-19/](../cdda-all-tests-19dec/console-2026-12-19/)).

No game data is stored here. The scripts read the owner's files in place
and print addresses, values, counts, hashes and short disassembly that
this step's own decoder writes. The longer disassemblies used while
reading stayed in the session's scratch folder and are not kept.

## Inputs

| Input | Identity | Read by |
|---|---|---|
| Looney Tunes Space Race (EU) `SPACERACE.BIN` | 2,217,196 bytes, CRC-32 `BDDED551`, SHA-256 `9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10` | `lt_first_request.py` |
| Its `IP.BIN` (not read here; named for the route) | 32,768 bytes, CRC-32 `E52F29A4`, SHA-256 `e26862388defffd37e75ea5a992c843720392f1570fb55062f043c9dc9b62f14` | – |
| Star Gladiator 2 trial (J, `6107181` V1.000) `1ST_READ.BIN`, row 1230 | 9,513,816 bytes, CRC-32 `780DCABA`, SHA-256 `21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f` | `sg2_boot_compare.py` |
| Star Gladiator 2 (J, `T1204M` V1.002) `1ST_READ.BIN`, row 1231 | 9,514,072 bytes, CRC-32 `3235BBF6`, SHA-256 `7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037` | `sg2_boot_compare.py` |
| The two rows' `startup-info.json` (the bundler's file lists and IP fields) | in the corpus bundle, `library.json` SHA-256 `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb` | `sg2_boot_compare.py` |
| `launch-timing.txt` (19 December) | SHA-256 `5c8cb06f98acef918959adea932b08ee813747891a6921830f97044df629b2bb` | `console_records.py` |
| `STREAM.TXT` (19 December) | SHA-256 `b66a5609792639695df961951e67445cd61e9f6685f0140656c2784015d7b4c1` | `tools/toy_cdda_report.py` |
| `diagnostics.txt` (19 December) | SHA-256 `76d91228dc1a09ec876c28a678fe7e5b2fa7fa01f515025107f3e0adfed86e66` | read by eye: line 1 (K-UI `cc6766ddcea1`), line 8 (640×480 NTSC interlaced) |

## Files

| File | SHA-256 (first 16) | What it does |
|---|---|---|
| `sh4lite.py` | `6c463ed50e18c173` | A small SH-4 decoder for these reads: literal loads with their values, calls with their targets, short listings |
| `lt_first_request.py` | `94fe0bb68a540aa1` | Looney Tunes: main's and the start-up's calls; the pool set-up and the SDK initializer's call; the first request (pool size − 0x7800) and where its result goes; the allocate's zero return; the failure paths; the arithmetic against the 0x47000 + 64 lease; two forms of the request cut |
| `sg2_boot_compare.py` | `ad76a0969cfe8fcf` | Star Gladiator 2: the IP peripheral fields; the disc file lists; the boot state machines' calls (trial and J); the J-only boot work; the health screen's frame counts; the end of frame's render wait; the timer and interrupt-priority registers named in each |
| `console_records.py` | `bb94939a0c5ebb27` | The 19 December launch-timing records for the trial, the J and Looney Tunes: K-UI, reader file, build, payload CRC, times. Image paths are not printed |
| `rerun.sh` | `366a719dfb4bca91` | Reruns all four into a new folder and compares with `outputs/` |

| Output | SHA-256 (first 16) | Content |
|---|---|---|
| `outputs/lt-first-request.txt` | `770e1f1f97f731fa` | The Looney Tunes read and its arithmetic |
| `outputs/sg2-boot-compare.txt` | `2c6c76b4c306df72` | The Star Gladiator 2 comparison |
| `outputs/console-records.txt` | `ff776f9e0cd3e78c` | The four launch-timing records |
| `outputs/stream-slots-000-003.txt` | `24fa48f0d7ca98be` | `toy_cdda_report.py`'s reading of `STREAM.TXT` slots 000 to 003 |

## Results [count]

- **Looney Tunes.** The pool is `8C23F180` + 0xDC0E80. The start-up's
  first request after the pool set-up (`8C0788E0`, called at `8C078D0E`)
  asks for the pool's size minus 0x7800: 0xDB9680 bytes, 449,717 units.
  The pool has 450,676 units. Without a lease 959 units (30,688 bytes)
  are spare. The lease takes 9,090 units, so the request is 8,131 units
  (260,192 bytes) short and the allocator returns 0. The result becomes
  the game's own heap base with no zero check. The largest lease this
  request leaves room for is 30,688 bytes with its headers.
- **The cut.** Literal `FFFF8800` at `8C078954` (file offset 0x68954),
  named once. To `FFFB17C0` (halfwords 0x68954: 8800 → 17C0 and
  0x68956: FFFF → FFFB): the request is 290,880 bytes (2.0%) smaller,
  and 959 units stay spare beside the lease. One halfword (FFFF → FFFA):
  327,680 bytes (2.3%) smaller, 2,109 units spare. The pool size word
  is named twice (the set-up and the request), the heap size word once
  (the heap's set-up).
- **Star Gladiator 2.** The J's IP adds the vibration pack and the memory
  card to the trial's peripheral field. The J's boot sends Maple function
  0x100 to slots 2 and 8, loops on a memory-card check, then loops on the
  health screen; the trial's boot does none of these. The J's disc has one
  more file, `BT_WARN.PVR`. The health screen lasts 602 to 3,602 frames
  (10 s to 60 s at 60 frames a second); 300 s means about 83 ms a frame
  without Start. The end of frame waits up to 166,000 µs for the last
  render. The per-frame routine and the end of frame are named 5 and 16
  times in both programs; the timer and interrupt-priority registers the
  same number of times in both.
- **Console records.** Looney Tunes: standard reader `78b9fec622e6`,
  payload CRC `CBA66E0A`, 11,116 and 10,835 ms. Trial and J: reader M
  `914a28b493c2`, payload CRC `53B8770E`, 21,725 and 21,404 ms. All with
  K-UI `cc6766ddcea1`, Virtual VMU Off.

## Rerun

From the repository root, with the owner's corpus bundle and the folder
that holds `SPACERACE.BIN`:

    B2_CORPUS=<corpus bundle> LT=<folder with SPACERACE.BIN> \
      bash docs/evidence/cdda-all-tests-diagnosis-2026-12-19/rerun.sh <new folder>

It prints "same as outputs/" when every result matches. Each script also
runs alone, for example
`python3 -I -B lt_first_request.py <folder with SPACERACE.BIN>`.

## Limits

- Host reads of the programs and the stage's source. No console run, no
  pool watch, no build.
- The bit meanings of the IP peripheral field (bit 9 vibration pack,
  bit 11 memory card) are the IP.BIN format's. K-UI decodes only bit 0.
- What the game does at address 0 after the failed request depends on the
  boot ROM's bytes and the cache. It was not modelled.
