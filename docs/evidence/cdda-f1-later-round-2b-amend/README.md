<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1's later kinds, round 2b, section 0's amendment (A1's base)

The evidence for section 0 of [cdda-f1-later-round-2b-spec.md](../../cdda-f1-later-round-2b-spec.md).
Host only, 14 December 2026, about 18:40 to 19:10 CST (15 December UTC).
Nothing here was built for delivery, packaged or run on a console. No
source was committed. K-UI's prototype and the scratch merge of remote
Main were made in scratch trees and are not kept.

**No game bytes.** The owner's programs were read in place from the
unpacked CD-audio bundle of 20 November (a scratch folder on disk, not
`/dev/shm`, outside the repository), only by the compiled harnesses and
proofs (fed through pipes from round 2's `catfile.py`, or by path to the
route harness) and by `python3 -I` scripts kept outside that folder. The
outputs hold ids, results, addresses, register values, counts, record
digests and module hashes only. The lock check's dumps, copies and K-UI's
record files lived in a scratch folder on disk and were deleted.

Names below: `R` is the repository at `3b6a3017` (branch `r2b-amend`); `E`
this folder; `M` the scratch merge (`3b6a3017` with remote Main
`12bda8fa` merged, detached, digest conflict resolved as item 9 says);
`P` the prototype tree (`M` with the study's `make_proto_kui.py` applied
unchanged, and its reader-inputs digest updated in the scratch tree only,
so that the K-UI build runs); `<corpus>` the bundle (`B2_CORPUS`).

## 1. Results, by item

| Item | Result | Output |
|---|---|---|
| 1 The identities | A1's reader `75805fbde542`: 376,232 bytes, `b284a4a3…361443dd`, payload 376,168, CRC32 `F3DC12C1`, word `0xFF8003FF`, lease 0x47000, stage end `8CED8188` | `outputs/items-1-2-3.txt`, `outputs/room.txt` |
| 2 The word | Bit 22 free; the new word `0xFFC003FF` | `outputs/items-1-2-3.txt` |
| 3 Check 2's bytes | PASS: A1's recipe in `M` gives A1's bytes | `outputs/items-1-2-3.txt` |
| 4 Check 4's counts | PASS: 195 → 198, exactly 1018, 1019, 169, each stored, the study's record digests; FF8 and withdraw 0: 195 with the new line; base K-UI with FFC: 0 rows change; `M`'s base rows equal A1's check 4 rows byte for byte | `outputs/compare-*.txt`, `outputs/route426-A.jsonl`, `outputs/route426-B.jsonl`, `outputs/route426-runs.log` |
| 5 Step 0 and the lock check | PASS: K-UI's proofs equal the study's; the stage passes for the three at `8CED8188` and `8CED8988`, the same answers as the study's; lock check PASS ×3, every output equal to the study's; census guard: nothing new | `outputs/step0/` |
| 6 Room | PASS: reader stop rules over A1's reader; K-UI code +1,472 over `M` (+2,016 over `24e67e824a4c`) | `outputs/room.txt` |
| 7 The crossing | `M` already crosses `8C21E000` (Main's +544 code bytes; `.init` at `8C220000`; the rule's layout); the prototype ends `8C21E7A0`, 6,240 below `8C220000`: no second step | `outputs/room.txt` |
| 8 The report | Confirmed: the family 7 reports (Suzuki US, Dave Mirra ×2) were saved by the held-button gesture; F1 Racing Championship is family 4 | `outputs/item8-report.txt` |
| 9 Main and the GUI lines | Main moved `2a1679b4` → `12bda8fa` (8 commits); `check_gui_lines.py` fails at `3b6a3017` on Main only and passes on `M` | `outputs/item9-main-gui-lines.txt` |

Route runs C, D and E (`check4.sh`) are summarised in their comparisons;
their row files were not kept. `route426-A.jsonl` and `route426-B.jsonl`
have the same bytes as the study's `route426-base-ff8.jsonl` and
`route426-proto-ffc.jsonl`; `step0/lock/records.jsonl` the same as the
study's. `step0/lock/census.txt` is new here.

## 2. Files

| File | SHA-256 |
|---|---|
| `check4.sh` | `fe5d3c9f4ecbc1e8015952273a10be689282ddeadc110f480264c02946e4b64a` |
| `lock_r2b_amend.sh` | `af4610064176c41335a98cfaba34c9640b34346879917cd521defe2a97078541` |
| `module_bits_a1.py` | `4a794a59627ded5022755a2a80e2180453e7d9fa26d57f43175d8c7f150b0580` |
| `outputs/compare-a1.txt` | `e2bd0fd53d7657e672c73f73f760c6036dae9735ff8de8b95b4dc66c47b4000f` |
| `outputs/compare-base-ffc.txt` | `db758258a93f432eba58bafcab063a15ef68a45090fbe46cf04a478e859b93a0` |
| `outputs/compare-proto-ff8.txt` | `e04c6a374848fc4f78b0c3a4c4a69a692f825a8172a579398cfb86de1154af07` |
| `outputs/compare-proto-ffc.txt` | `b9d28138cb3f08f44a7125e2bcc2e29ce6a8bf7443d0d5d17b3c8097bb67f788` |
| `outputs/compare-proto-withdrawn.txt` | `ddd444989c3a77eac663caf7e9923b4a74e6b352b764c33f725cf7450b5656e0` |
| `outputs/item8-report.txt` | `5e9d010c4b2a6ee6a05d1a0748ebb0ab61275d2d52e89d881416b21543ce67eb` |
| `outputs/item9-main-gui-lines.txt` | `eee8704aa5daf0cd2e4b8405e07d5ee29f1904cbfafefeeb9cc27b4108cfe544` |
| `outputs/items-1-2-3.txt` | `7d3ad85892c30daa6617d0dc109a14f9a45d6e86c113422db9d2e3d7509fe471` |
| `outputs/room.txt` | `8af39b6daf65479a7cf9c2248be8fff8cfde6c2c1386acef5372de097f8e6e07` |
| `outputs/route426-A.jsonl` | `3d5c65a6d0dbaddfd35ff4b8f71bc18cc2798fd49f2f8867625fc8412309b9c6` |
| `outputs/route426-B.jsonl` | `c178aaac544b78bac276bc1c5826fd139e09ac2a0b6f6be5fbae5f4968b1b3ca` |
| `outputs/route426-runs.log` | `c4400185f3c6351e8239ae01ddeba94135d963a59afe8e919157b3c3d6a29a28` |
| `outputs/step0/heapcheck-exitcheck.txt` | `24074f020cc2dbd4f6f35117c689611f989c62ce0565b7ec42a468afd41d9159` |
| `outputs/step0/lock/census.txt` | `9d2e454c7bb1c127bc37ba49e609cc09df09c558581759d7de7245ea93fbbc38` |
| `outputs/step0/lock/gate-entry.txt` | `1bb1267c3320b07c74637298c0d4ae999ccf6f0fc2a0a9e0ddceddd6ade4ed84` |
| `outputs/step0/lock/lock-1018-maple.json` | `ce150bf916176c225aa88f88e8d46112bb8c5c155f8687b993ea081024b575e3` |
| `outputs/step0/lock/lock-1019-maple.json` | `12c44b4a9d93cedb5239b327b4bb457a91502ae33925dac2e615100d8745389f` |
| `outputs/step0/lock/lock-169-maple.json` | `765f0420264c3a7fcb08e7b3608ecf7ec3b22d2a2ac02ffff02c15b234af5f5d` |
| `outputs/step0/lock/lock-170-maple.json` | `3924d69e6fb53b452573c1a810b782540160be275917061429b795e44986ee4a` |
| `outputs/step0/lock/lock-run.log` | `28d3b9e880a77975493dc7e359144c0295a4f694cfe0af4f928c22307bc5c320` |
| `outputs/step0/lock/lock-summary.txt` | `b42768e01bf86f88da002c6b137453cffb05af5fef642d0a9dd22ff179c6920e` |
| `outputs/step0/lock/model-1018-init.err` | `35dde06a5ff28ffee6337fb9f24a2f3c3462737094d42110d1bea4c2e1d897b0` |
| `outputs/step0/lock/model-1018-init.json` | `a5c7275d0e48be7f2551703d8f04baba8a74edb2a445193176119a6076bc2c74` |
| `outputs/step0/lock/model-1018-maple.err` | `8e5be01ef4deae09b2f1ef43aeee5d90aa55be8d13f052a325b9577efb18f3cb` |
| `outputs/step0/lock/model-1018-maple.json` | `6f803c2d8f391ad9701c121d632fa6797706ff0416c841cf77a5b0953413fe77` |
| `outputs/step0/lock/model-1019-init.err` | `c50ef619ec961e38cb6d8bf17ff07b43a8d55520468d5707c36183d78245f6c9` |
| `outputs/step0/lock/model-1019-init.json` | `1aa11353ff9fcf5ffcea872cc5cac1c76e2ad628df5848d4d39ce0e512b9f051` |
| `outputs/step0/lock/model-1019-maple.err` | `fef2cd4bda099507a299eee03da8dab1fb3afdc72c53ffc892a569ca4bb5202c` |
| `outputs/step0/lock/model-1019-maple.json` | `e8142749150d57695c617a139db047839009a901c382eb7e6f4e04b2046b968e` |
| `outputs/step0/lock/model-169-init.err` | `351aecd911aa6c96e0ac560eb52049a40f68ee79383559f45d92525e05a2a567` |
| `outputs/step0/lock/model-169-init.json` | `c0273341073ca73659202966302bc6d1304f1101417f107d0c43ad9259001ce3` |
| `outputs/step0/lock/model-169-maple.err` | `c124124b1ebab3fded6daf001f4ddb2cf996dabeec9af40fc00c8a23f02dd8ba` |
| `outputs/step0/lock/model-169-maple.json` | `fa6acbe9f50835a0efdb50a297fabb259167dc7b6dce1737e95b609eb37e1ff1` |
| `outputs/step0/lock/records.jsonl` | `95dd742d26e56703d1c18379b9aabdd2f58b5a59252b3a32b51b503a9270daab` |
| `outputs/step0/lock/terms-1018.txt` | `f500edb68f7465b7056b5d6f0a061cd831ef9055c5e8cd9e79948996af46382e` |
| `outputs/step0/lock/terms-1019.txt` | `d021bf7fa0c61e1e40c7567e79f8b46333af5af1bcee364c979eda1f643da50f` |
| `outputs/step0/lock/terms-169.txt` | `5305fd58c09b02fb2989a0d5363d8cc042dbbe4e1b0e0c8f69c5d1633e43d164` |
| `outputs/step0/stage-8CED8188.err` | `3fe5333c2ab517ae8118c36011d995401db02afb05c6885bc3da9b592f8fcb07` |
| `outputs/step0/stage-8CED8188.txt` | `9528eca58639d5c2132086dc8aef9deb4ad6cf47b8e9f0047184723e0d323e23` |
| `outputs/step0/stage-8CED8988.err` | `d72177376a758f863103a3706567d5e95ca5861b762d6c3f0ff60d25883ea314` |
| `outputs/step0/stage-8CED8988.txt` | `9528eca58639d5c2132086dc8aef9deb4ad6cf47b8e9f0047184723e0d323e23` |
| `room.sh` | `9ec6cf7ae980f9f97d543cd97054bdd259e2676cf6fbc40bcdaadc8e278809ff` |
| `step0.sh` | `894695f7d30cbe40df6f3c22b3323375cd2e81c71108d9e2ca38311018a7420b` |

- `module_bits_a1.py`: round 3's `module_bits.py` for A1's reader (asserts
  `0xFF8003FF`); makes the host-only copy with bit 22 (`FFC.kui`, SHA-256
  `13cd3f6775bb557d9d5f075a67c34a876a3e8c1f04b086abdb13622434d78e75`, scratch).
- `check4.sh`: item 4's five route runs and their comparisons.
- `step0.sh`: item 5 (K-UI's proofs, the stage, the lock check, the census).
- `lock_r2b_amend.sh`: the study's `lock_r2b.sh` with its work folder under
  `LOCK_TMP` (on disk, not `/dev/shm`) and `-DKUI_NATIVE_DISC_CHECK_PASS=1`
  added to the tools' switches; nothing else changed.
- `room.sh`: items 6 and 7.

## 3. Inputs

- The four programs, read in place: the study's `outputs/inputs.txt`
  digests, checked again here (1ST_READ.BIN and IP.BIN of 1018, 1019, 169,
  170: all equal). The 426 for item 4 are the bundle's, as in rounds 1 to 3.
- A1's reader: `docs/evidence/cdda-disc-check-a1/retail-native-cdda-75805fbde542.kui`.
- K-UI `24e67e824a4c`'s figures: round 3's `outputs/check9-room.txt`.
- A1's console record: `docs/evidence/cdda-disc-check-a1/console-2026-12-15/`.
- Tools reused unchanged: round 1b's `route_run.sh`, round 1's
  `compare426.py`, round 2's `stage_r2.sh` and `catfile.py`, the study's
  `heapcheck.c`, `exitcheck.c` and `make_proto_kui.py`, A1's `build.sh`.

## 4. Commands, as run

From outside the corpus folder; `S` is a scratch folder on disk.

1. The bundle: the ten `CD-audio-NN.zip` parts unpacked by a scratch
   script into `<corpus>` (`library.json`, and for each bundled game only
   its boot file, plus `IP.BIN` for 1018, 1019, 169 and 170); then
   `sha256sum` on the four programs' files against the study's
   `outputs/inputs.txt`.
2. Item 9: `git fetch origin main`; `python3 tools/check_gui_lines.py` in
   `R`; `git worktree add --detach M 3b6a3017`, `git merge origin/main`,
   the conflict in `config/distribution.json` resolved to
   `python3 tools/stage_distribution.py --print-reader-inputs`
   (`dd7f3196…4cdd`), committed in the detached scratch tree only;
   `python3 tools/check_gui_lines.py` in `M`;
   `python3 tools/check_gui_lines.py --installed-has 24e67e82`
   → `outputs/item9-main-gui-lines.txt`.
3. Item 3: `REPO=M bash docs/evidence/cdda-disc-check-a1/build.sh new 75805fbde542`
   (with `.deps` linked into `M`); `cmp` with A1's file.
4. Items 1 and 2: `python3 tools/runtime_package.py verify` on A1's file;
   its word read at payload 0x150; `grep` of the bit defines
   → `outputs/items-1-2-3.txt`.
5. `python3 -I E/module_bits_a1.py A1.kui 00400000 FFC.kui` (scratch).
6. K-UI builds: `bash tools/build_distribution_gui.sh --candidate` in `M` and
   in `P`; `python3 tools/runtime_package.py build build/kui-runtime.elf
   runtime.kui --build-id <M's head | 0000000002b0>` (scratch only).
7. Item 4: `B2_CORPUS=<corpus> bash E/check4.sh M P A1.kui FFC.kui E/outputs`.
8. Item 5: `B2_CORPUS=<corpus> LOCK_TMP=S/tmp bash E/step0.sh M P FFC.kui
   E/outputs/step0 "<K-UI's defines for vmu_native_heap.o in M's build>"
   8CED8188 8CED8988`. The defines: `-DKUI_NATIVE_EARLY_SDK=1
   -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_EXIT_RULE_FORMS=1
   -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_V201=1
   -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1
   -DKUI_NATIVE_STAGE_FAST_SCAN=1 -DKUI_NATIVE_ZERO_TAIL=1`.
9. Items 6 and 7: `bash E/room.sh M P > E/outputs/room.txt`.
10. Item 8: A1's `decoded.txt` and `route426-A.jsonl` read
    → `outputs/item8-report.txt`.

## 5. Limits

- The reader's side of the round was not prototyped (as in the study);
  its sizes are measured at the build. The build's real stage end is not
  known yet; the stage check ran at A1's end and at the end the 2 KiB stop
  rule allows.
- K-UI's prototype carries 170's rows (the study's); the build leaves them
  out, so its read-only growth is about 88 bytes smaller.
- No console run. A crossed K-UI has not run on a console.
- Not measured, by the owner's standing request: anything beyond the
  amendment's items.
