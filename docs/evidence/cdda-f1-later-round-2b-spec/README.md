<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1's later kinds, round 2b spec (DIRECT32 heap restarts)

The evidence for [cdda-f1-later-round-2b-spec.md](../../cdda-f1-later-round-2b-spec.md).
Host only, 14 December 2026, between about 16:30 and 18:00 CST. Nothing
here was built for delivery or run on a console. No reader was built or
packaged; the reader's side of the design was not prototyped.

**No game bytes.** The owner's programs were read in place, in the corpus
folder outside the repository, only by the compiled start-up model and
K-UI's own proofs (fed through pipes from round 2's `catfile.py`), and by
`python3 -I` scripts kept outside that folder. Nothing here holds a
program's bytes beyond addresses, register values, counts, results,
32-bit marks, the opcodes of a few named instructions and SHA-256
digests. `outputs/stores.txt` names each store's address and mnemonic;
`outputs/loop.txt` gives addresses and short facts only. The model's
memory dumps, the K-UI records written for the lock check and the
temporary copies were made under `/dev/shm` and deleted at the end.

Names used below: `R` is the repository; `E` this folder;
`<corpus>` the corpus folder (`B2_CORPUS`); `G` its `games` folder;
`PROTO` the prototype tree, a copy of `R` at `c656f666` with
`make_proto_kui.py` applied (under `/dev/shm`, deleted at the end).
The source at `c656f666` is round 3's (nothing under `src/`, `include/`
or the Makefiles changed since `6ac400fb`).

## 1. Files

| File | SHA-256 | What it is |
|---|---|---|
| `facts.py` | `c36e49abddebdf96fa5f3db98cb3315198f44c18efa14e0fcd27118ff12384f0` | Per program: the initializer's six instructions and cells, the slots, each load of a slot and the call or jump after it, Roadsters' routine against the 21-instruction template, its literals and callers |
| `flow.py` | `b3e093eafd99ac24c8ca1f8ed93c266c7c7322f1169b45a5c928b26c7b01ee13` | A function's first `RTS` with the branches and `MOV #imm,R0` before it; every `JSR @Rn` in a range |
| `refs.py` | `4dd0b794eadc1eee8fee357b04a270e46c513c27db0eac46149a859e54a27e22` | What names an address: aligned words, PC-relative loads, branches |
| `heapcheck.c` | `8889e0637147662c7654265b80eb3f078eb2e4ab6203e0c92b0ea9c237c34702` | K-UI's own heap proofs (`vmu_native_heap.c`) on one program: the discovery, the slots, the call proof with nothing excused and with a named load excused |
| `exitcheck.c` | `7b6378271185c99a3d17bdce7d971f3f506777653d386a21e561b71f2acbbc6f` | K-UI's exit discovery on one program: plain, with every rule bit, and through the proof pass |
| `models_r2b.txt` | `665b07a571edee2cd5cf486cbc3e3e6d11e42e3c179d6e7df11062bbc550940f` | The model rows for 169 and 170 |
| `run_models_r2b.sh` | `938e6ff3d13d5d1c2c9da9a98e191feacb1b89ca5575e6e1fc5153f5700c93f7` | Round 2's lease runs (no lease; the lease with `EMU_LEASE2`) for those rows, 1.5 billion steps |
| `make_proto_kui.py` | `b136daeb3263f6262ae84efe667eda943a53cb4e4c853024c96c399dddcb84ea` | K-UI's prototype, as text edits to a tree copy (the spec's 3.2, 3.3 and 3.6). It has 170's rows; the build leaves them out |
| `lock_r2b.sh` | `ac9736469e29a07fcc727f06c001c6d4a82ee2eceafe8f06ab33cf592baa5e45` | The standing lock check (round 1b's spec, section 5) for the programs the prototype admits |
| `outputs/inputs.txt` | `aff2c4050e2f1a3b929043e7c6515e537131f91eaba87c22a1772edf653fa98d` | The eight input files: bytes, CRC-32, SHA-256 |
| `outputs/facts.txt` | `81dfb0624b8010124e12bc3d091cdf6db53abc877392182f521214f7bed8a049` | 3.1: `facts.py` on the four |
| `outputs/flow.txt` | `5fcd71de25ea5ed85877fe169e5b7dd9dfda95f6c82d83ba3095f5f0ff56376e` | 3.1: what names Roadsters' start function, routine, mode function, loop top and flag; the mode functions' calls; `8C020BC0` and `8C020E80`; 169's routine |
| `outputs/loop.txt` | `aece152215f686ea3ac0f754fe20b04902fbf7ec7b4ec1ed53c4d02f7d51cd3e` | 3.1: Roadsters PAL's main loop and its flag, and each load of the routines' cells, read by hand |
| `outputs/stores.txt` | `dafb8be2c833a011c079c5296e8806830e98ae3a5d45cb0771eea662461ba27b` | 3.1 and 3.5: every store and `RTS` in DIRECT32's allocate and release, for 1018, 1019 and 169 |
| `outputs/heapcheck.txt` | `011be5263679f9eb21572dc7436ce8e74aad57102e6cd44dcf2e7707578e1473` | 3.1 and 3.3: `heapcheck` on the four |
| `outputs/exitcheck.txt` | `0929809d8e911b7fc6eb1a03a3d3084f7211de1c512997a610c246894b607554` | 3.1: `exitcheck` on the four; 170 finds no exits |
| `outputs/model/169-nl.json`, `169-l2.json`, `170-nl.json`, `170-l2.json` | `938f188b84c7af7ab3d27e525a1d00c482757dab2d04abad11b4e8baf01a92c2`, `ada72db519a6259c32307f940069bf12603085faa805ee293ce8e21ffe1bc8fd`, `cb6af04eba9dd1bfa3a5a8be5b9376e817c6b0a9cbf84ce7b7975bee64dce2b8`, `88042f95fc5f0d4f41a0011fb2deea96ce4f5f2bf840bd7cd10e79d1172e033b` | The lease runs (addresses and counts only) |
| `outputs/model/model-run.log` | `5eedbc8bcb0ba9eacf6543b47acb20af2a8af78c19384018e0e8fbed3b796bbb` | The model's generated sources' SHA-256 |
| `outputs/lease2b.jsonl` | `703b153127152bf28a341abfce02b61a68998e9fba3865c27c108b42c048538c` | 3.9: round 2's `lease2cmp.py` on those runs |
| `outputs/proto-kui.patch` | `b060552363912072484987dc904909fc8380f4f741ca381c8bea6126f7c0ff3b` | K-UI's prototype as a diff (6 files) |
| `outputs/kui-objects.txt` | `7b8ae2d8d6ac4394c0821b0435a383e1e36391b70e728ebb28e7a2a661293bb4` | 3.12: the three K-UI objects' sizes, base and prototype |
| `outputs/route426-base-ff8.jsonl` | `3d5c65a6d0dbaddfd35ff4b8f71bc18cc2798fd49f2f8867625fc8412309b9c6` | K-UI's launch check over the 426: round 3's K-UI, the word `0xFF8003FF` |
| `outputs/route426-proto-ffc.jsonl` | `c178aaac544b78bac276bc1c5826fd139e09ac2a0b6f6be5fbae5f4968b1b3ca` | The same: the prototype K-UI, the word `0xFFC003FF` |
| `outputs/route426-runs.log` | `bdb17996eae750f97b02bc23e6fae41c47a6993c5875cd70667f6a1d6ccf098b` | The five runs: tree, module and switches |
| `outputs/compare-proto-ffc.txt` | `e1c0c6b099ae244e623a5abf1c6c5e460ea781dd109d60fa47fe0d4907835b70` | 195 → 198: exactly 1018, 1019, 169 |
| `outputs/compare-proto-ff8.txt` | `d33bc86d97e31c9d96fc768f157e71cc55cdb7a9cbcafbf98b9788e3c7c1c65c` | The prototype with round 3's word: 195, the three refused with the new line |
| `outputs/compare-proto-withdrawn.txt` | `c9de259302ec81d8355d6e0fae87398efd38041b68f61317dded39ccc2668bb1` | The prototype with the withdraw value 0: the same |
| `outputs/compare-base-ffc.txt` | `3f69b4c91010fe98bb548c8c8adfb583be3e2f04ff28f0d01a809640e0e1a00c` | Round 3's K-UI with the new word: 0 rows changed |
| `outputs/stage-r2b.txt`, `outputs/stage-r2b.err` | `9528eca58639d5c2132086dc8aef9deb4ad6cf47b8e9f0047184723e0d323e23`, `de81eac3f0d344f4ff534c70056fdb2ab5ed43b83473c6a3fe7fc5703158d10a` | 3.9: the stage's answers for the three at `8CED8148`, and the trees and switches |
| `outputs/lock/lock-summary.txt` | `b42768e01bf86f88da002c6b137453cffb05af5fef642d0a9dd22ff179c6920e` | Section 5: the lock check, PASS ×3 |
| `outputs/lock/gate-entry.txt` | `1bb1267c3320b07c74637298c0d4ae999ccf6f0fc2a0a9e0ddceddd6ade4ed84` | The gate's words at each driver initializer's entry |
| `outputs/lock/lock-1018-maple.json`, `lock-1019-maple.json`, `lock-169-maple.json`, `lock-170-maple.json` | `ce150bf916176c225aa88f88e8d46112bb8c5c155f8687b993ea081024b575e3`, `12c44b4a9d93cedb5239b327b4bb457a91502ae33925dac2e615100d8745389f`, `765f0420264c3a7fcb08e7b3608ecf7ec3b22d2a2ac02ffff02c15b234af5f5d`, `3924d69e6fb53b452573c1a810b782540160be275917061429b795e44986ee4a` | The first-submission proof's answers at the Maple initializer's return; 170 has no READY record |
| `outputs/lock/terms-1018.txt`, `terms-1019.txt`, `terms-169.txt` | `f500edb68f7465b7056b5d6f0a061cd831ef9055c5e8cd9e79948996af46382e`, `d021bf7fa0c61e1e40c7567e79f8b46333af5af1bcee364c979eda1f643da50f`, `5305fd58c09b02fb2989a0d5363d8cc042dbbe4e1b0e0c8f69c5d1633e43d164` | Every term, held or refused |
| `outputs/lock/records.jsonl` | `95dd742d26e56703d1c18379b9aabdd2f58b5a59252b3a32b51b503a9270daab` | The three records' summaries (no record bytes) |
| `outputs/lock/model-*-{init,maple}.{json,err}` (12 files) | see section 4 | The model's stops at the driver initializer and at the Maple initializer's return: register values and counts |
| `outputs/lock/lock-run.log` | `28d3b9e880a77975493dc7e359144c0295a4f694cfe0af4f928c22307bc5c320` | The run's exit |
| `outputs/fn2-r2b.jsonl` | `cf9cad3fc3172dd01e7e4de3b7bb6b7eabcbe6ab6c57a43b4086dd15735f239c` | 1.1: the diagnosis's `fn2_reach.py` on the three: function 2 named nowhere |

## 2. Inputs

### 2.1 The owner's programs (read in place, never copied here)

Each is `$G/<folder>/1ST_READ.BIN`, with its `IP.BIN` (`outputs/inputs.txt`).

| Number | Folder | Bytes | CRC-32 | SHA-256 |
|---|---|---|---|---|
| 1018 | `1018-T22901D-50-ROADSTERS` | 840,576 | `702D56A6` | `3ef48a632796a951b68ae3d5b3499b12caa3eae0c1a3a6c114bcfd465222595d` |
| 1019 | `1019-T22901N-ROADSTERS-RC7` | 815,104 | `F918AAE8` | `6534c7c73abc65718017925d0c0af86c3b6d1c9e09407ee648f51a5fdc46da56` |
| 169 | `169-6107174-COOL-BOARDERS-BURRRN` | 1,232,256 | `85E4B587` | `092239f949fd0a3133e90b0ac4436d2eab6433a236590a680e3cfe5a4def1a85` |
| 170 | `170-T36901M-COOL-BOARDERS-BURRRN` | 1,360,672 | `9807B549` | `d6c9862b8d8c65708f4dd69128a9d65673f0293f4ef67fa64cb7bc81642f7d06` |

The 426 for the launch check are the corpus's, as in rounds 1 to 3.

### 2.2 Modules (host only)

| Module | SHA-256 | Note |
|---|---|---|
| The accepted CD music reader `36dda6dc085a`, `docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui` | `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1` | Word `0xF80003FF`; the source of the two copies, as in round 3's spec |
| Its copy with `0x07800000` (round 3's word `0xFF8003FF`) | `cbb089d576737dc618597462c3fd60905674f75b3bee0e2ef6e823bb43f3578b` | Scratch, host only; K-UI's harness reads only its word and lease |
| Its copy with `0x07C00000` (this round's word `0xFFC003FF`) | `630b9303bb323582478d4bd70caa67f5a98497d60973cf2420f041033f5f06c7` | Scratch, host only |
| Round 3's reader `40a75f064390`, `docs/evidence/cdda-f1-later-round-3/retail-native-cdda-40a75f064390.kui` | `9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a` | Word `0xFF8003FF`; the base pair's reader (section 0); not run here |

### 2.3 Tools reused from earlier evidence

- Round 2's `catfile.py`, `dis.py`, `stage_r2.sh`, `lease2cmp.py` and
  `make_emu_r2.py` (`cdda-f1-later-round-2-spec/`), with the stream-ports
  study's `sh4dis.py` (`cdda-stream-ports-2026-12-12/`).
- Round 1b's `route_run.sh` and `terms.c` (`cdda-f1-later-round-1b-spec/`);
  round 1's `compare426.py` (`cdda-f1-later-round-1-spec/`).
- Round 3's `module_bits.py` (`cdda-f1-later-round-3-spec/`).
- The Vigilante 8 diagnosis's `lockcheck.c` and `normalizers.jsonl`
  (`cdda-f1-later-round-1/console-2026-12-14/diagnosis/`).
- The Dave Mirra diagnosis's `fn2_reach.py`
  (`cdda-f1-later-round-3/console-2026-12-14/diagnosis/`), only run.
- The start-up model: round 1's `emu_r3s` (generated source
  `8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63`),
  with round 2's `EMU_LEASE2` (`3dbfa5b39d3b83b58d4d20de8964b1e13b29336d8f95195cd4396c3ea1d892c9`).

## 3. Commands, as run

Each was run from outside the corpus folder. `D2=$R/docs/evidence/cdda-f1-later-round-2-spec`.

1. Inputs: `sha256sum`, `stat` and a CRC-32 on each file, read in place
   → `outputs/inputs.txt`.
2. Facts: `python3 -I $E/facts.py routine $G/1018-T22901D-50-ROADSTERS/1ST_READ.BIN 8c0156b8 8c015670`;
   the same for 1019 (`8c015538 8c0154f0`); `python3 -I $E/facts.py calls`
   for 169 (`8c063298 8c0633a4`) and 170 (`8c07bb58 8c07bc64`)
   → `outputs/facts.txt`.
3. Flow: `python3 -I $E/refs.py PROGRAM ADDRESS...` on the start
   function, the routine, the mode function, the loop top and the flag;
   `python3 -I $E/flow.py jsr PROGRAM START END N` on each mode function
   (R10 and R13; R10 and R14); `python3 -I $E/flow.py ret PROGRAM FUNC`
   on `8C020BC0` (1018) and `8C020E80` (1019) → `outputs/flow.txt`.
4. The main loop and the cells, by hand: `python3 -I $D2/dis.py
   <sh4dis folder> PROGRAM START END` on 1018's `8C015760`–`8C0158A8` and
   `8C0158E4`–`8C015B52`, and on each load of the cells; `dis.py --refs`
   on each cell → `outputs/loop.txt`.
5. Stores: `dis.py` on the allocate and release ranges named in
   `outputs/stores.txt`'s header → `outputs/stores.txt`.
6. K-UI's proofs: `heapcheck.c` and `exitcheck.c` built as their headers
   say, from `$R` at `c656f666`; `python3 -I $D2/catfile.py PROGRAM |
   heapcheck [SKIP]` (Roadsters with the routine's load excused) and
   `| exitcheck` → `outputs/heapcheck.txt`, `outputs/exitcheck.txt`.
7. The model: `B2_CORPUS=<corpus> $E/run_models_r2b.sh $E/outputs/model`;
   `python3 -I $D2/lease2cmp.py $E/outputs/model $E/models_r2b.txt`
   → `outputs/lease2b.jsonl`. Roadsters' runs are round 1's
   (`cdda-f1-later-round-1-spec/outputs/leasecmp.jsonl`), not repeated.
8. The prototype: a copy of `$R` at `c656f666` under `/dev/shm`;
   `python3 -I $E/make_proto_kui.py PROTO`; `git diff` →
   `outputs/proto-kui.patch`. The three objects built by `Makefile.dc` in
   both trees; sizes are the sums of their `.text*`, `.rodata*` and
   `.data*` sections → `outputs/kui-objects.txt`.
9. Module copies: `python3 -I $R/docs/evidence/cdda-f1-later-round-3-spec/module_bits.py
   <36dda6dc085a> 07800000 FF8.kui` and `… 07c00000 FFC.kui`, under
   `/dev/shm`.
10. The 426: `B2_CORPUS=<corpus> SDP=1 EXTRA_DEF="<switches>"
    route_run.sh TREE MODULE OUT.jsonl` five times, as
    `outputs/route426-runs.log` lists (round 3's K-UI with FF8 and with
    FFC; the prototype with FFC, with FF8, and with the withdraw value 0
    and FFC); `python3 -I compare426.py BASE NEW` → the four
    `outputs/compare-*.txt`.
11. The stage: `B2_CORPUS=<corpus> EXTRA_DEF="<switches>" $D2/stage_r2.sh
    PROTO PROTO FFC.kui 8CED8148 1018-T22901D-50-ROADSTERS:8C00F2E0
    1019-T22901N-ROADSTERS-RC7:8C00F2E8 169-6107174-COOL-BOARDERS-BURRRN:8C00F3CC`
    → `outputs/stage-r2b.txt` (the trees and switches in
    `outputs/stage-r2b.err`). It runs today's stage source: the stage's
    new proofs and the handler were not prototyped.
12. The lock check: `route_run.sh` with `DUMP` on the prototype and FFC
    for the four; `B2_CORPUS=<corpus> $E/lock_r2b.sh PROTO REC $E/outputs/lock`
    → `outputs/lock/`. The census guard: the three's lock cells against
    the diagnosis's `normalizers.jsonl` (each `normalizer_stores: []`).
13. Function 2: `python3 -I <diagnosis>/fn2_reach.py <corpus>
    outputs/route426-proto-ffc.jsonl 1018-T22901D-50-ROADSTERS
    1019-T22901N-ROADSTERS-RC7 169-6107174-COOL-BOARDERS-BURRRN`
    → `outputs/fn2-r2b.jsonl`.

## 4. The lock check's model files

| File | SHA-256 |
|---|---|
| `outputs/lock/model-1018-init.json` | `a5c7275d0e48be7f2551703d8f04baba8a74edb2a445193176119a6076bc2c74` |
| `outputs/lock/model-1018-init.err` | `35dde06a5ff28ffee6337fb9f24a2f3c3462737094d42110d1bea4c2e1d897b0` |
| `outputs/lock/model-1018-maple.json` | `6f803c2d8f391ad9701c121d632fa6797706ff0416c841cf77a5b0953413fe77` |
| `outputs/lock/model-1018-maple.err` | `8e5be01ef4deae09b2f1ef43aeee5d90aa55be8d13f052a325b9577efb18f3cb` |
| `outputs/lock/model-1019-init.json` | `1aa11353ff9fcf5ffcea872cc5cac1c76e2ad628df5848d4d39ce0e512b9f051` |
| `outputs/lock/model-1019-init.err` | `c50ef619ec961e38cb6d8bf17ff07b43a8d55520468d5707c36183d78245f6c9` |
| `outputs/lock/model-1019-maple.json` | `e8142749150d57695c617a139db047839009a901c382eb7e6f4e04b2046b968e` |
| `outputs/lock/model-1019-maple.err` | `fef2cd4bda099507a299eee03da8dab1fb3afdc72c53ffc892a569ca4bb5202c` |
| `outputs/lock/model-169-init.json` | `c0273341073ca73659202966302bc6d1304f1101417f107d0c43ad9259001ce3` |
| `outputs/lock/model-169-init.err` | `351aecd911aa6c96e0ac560eb52049a40f68ee79383559f45d92525e05a2a567` |
| `outputs/lock/model-169-maple.json` | `fa6acbe9f50835a0efdb50a297fabb259167dc7b6dce1737e95b609eb37e1ff1` |
| `outputs/lock/model-169-maple.err` | `c124124b1ebab3fded6daf001f4ddb2cf996dabeec9af40fc00c8a23f02dd8ba` |

## 5. Notes and limits

- The model reaches each first heap call, each driver initializer's
  entry and each Maple initializer's return. It does not reach either
  game's second start: Roadsters makes no heap request in 1.5 billion
  steps, and 169's second call is not reached. When the restarts come is
  read from the code, not run.
- Roadsters' main loop (`outputs/loop.txt`) was read by hand; the jump
  tables in `8C020BC0` were decoded only in part.
- K-UI's side was prototyped and run over the 426. The reader's side
  (rows, proofs, the handler's path, the worker's checks, the report row,
  the entry) was not prototyped; the stage check used today's stage.
- The study's base was round 3's source. Round 3 was accepted, and the
  A1 spec committed, while it ran (`a1fb97db`, `c656f666`, both docs
  only). Section 0 of the spec names the amendment that rebases it on A1.
- Not measured, by the owner's standing request: anything beyond the
  spec's step; the reader's sizes; Roadsters' needs in play; 170's
  exits.
