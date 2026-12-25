<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1's later kinds, round 2 spec (the second heap calls)

The evidence for [cdda-f1-later-round-2-spec.md](../../cdda-f1-later-round-2-spec.md).
Host only, 14 December 2026 (CST). Nothing here was run on a console,
and no reader or K-UI was packaged.

**No game bytes.** The owner's programs were read in place, in the
corpus folder outside the repository, only by `python3 -I` scripts kept
outside that folder. The compiled harnesses and the start-up model got
the programs on pipes from those scripts (`feed426.py`, `catfile.py`),
never by path. Nothing here holds a program's bytes: only addresses,
register values, counts, results, the few instruction words that the
spec's rows name, and sizes, CRC-32s and SHA-256 digests. The model's
logs, the K-UI records written for the runs, the module copies and the
builds stayed in scratch and were deleted at the end of the study.

Names used below:
- `R`: the repository (this worktree); `E`: this folder;
  `R1`: `$R/docs/evidence/cdda-f1-later-round-1-spec`.
- `S`: the scratch folder outside the repository; `W`: its work folder
  (`$S/work`).
- `G`: the corpus's `games` folder; `B2_CORPUS` is its parent.
- `TREE_BASE` (`$S/base`) and `TREE_PROTO` (`$S/proto`): the two scratch
  source trees (2.2).
- `ZT="-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"`;
  `HC="-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1"`.

## 1. Files

This README aside. The scripts were run as they stand here, except as
section 4 says.

| File | Bytes | SHA-256 | What |
|---|---|---|---|
| `calls.py` | 3,557 | `07a68a61ff797c3b80cfbfc9112617ce163f6263c3a7dcb642bfeab8d4f15cdb` | The call rows' facts in each program's file (3.1) |
| `catfile.py` | 370 | `6f6a2e7358b77174d1feb353438eb46a66049d7a2c9ddc560e2fec453405035c` | One of the owner's files onto standard output, for the model and the stage check |
| `dis.py` | 1,406 | `f0617a587183b184273b4d808707f9b224c822a153cd00ebdaf6dbd797b7b5ce` | SH-4 listings, read by hand (3.11) |
| `feed426.py` | 630 | `0f0c2bc94267dbf7d2c21aaa15ac7b4d54e24c7945686cb9be61d087898e9ff9` | The programs onto the 426 harness's standard input |
| `inputs.py` | 486 | `185307246b7466bc76bf6f0ac7ddc2e0e833acc5468561a56b2d6f8b9598d789` | The inventory of the owner's files read by name (3.10) |
| `lease2cmp.py` | 3,175 | `c3a747b359d7c7da1f02087a5bd68ac1d642d994fac777dbc2ad358ba3a62702` | The model runs compared, without and with the lease (3.4) |
| `make_emu_r2.py` | 2,841 | `4e198a839b7faf3900bf628c97730a32e89b78f680872300157bf9681b0758c5` | Round 1's start-up model with `EMU_LEASE2` (2.5) |
| `make_route426r2.py` | 1,405 | `484ed9803ab406eea38605d4fa18bc50a68f57fb9ee990410b574a9a7b6d7e39` | Round 1's 426 harness, taking the programs on its standard input (3.6) |
| `make_stage_check_r2.py` | 1,087 | `ec18545c5f49ddb5ca744f6432a3cadf09cedff4c107d45eba82dcd5ec065320` | Round 1's stage check, taking the program on its standard input (3.5) |
| `models_r2.txt` | 659 | `6a7d9152f14253407be241fc2cf7be596693cb024ed1a46241e461532717fbe3` | The model runs' table: initializers, allocators, returns, pools, waits (3.4) |
| `module_bit24.py` | 913 | `65ccee0431e4fd2f60c0b3a9893aaa3a78b58157d6a9e309c6f4272f7ddc9586` | The module copy with bit 24 (2.3) |
| `pool2.py` | 1,355 | `8863058fd27f61e8614a476bb9bf1d8fd0d8f5498769e2b768a6fa0d16b74362` | The second call's pool against K-UI's record (3.3) |
| `pool_window.py` | 667 | `ab853afc7f863eeed7e8c393126c0f98e4f8bfcdda1c8e227d02c2f5df726d7e` | The READY rows' highest pool begin (3.7) |
| `proto.patch` | 25,083 | `20f9bccb136f855ff6f54e8ac74f4fe64a2a4c2720541c263a7defbd71cd4c90` | The prototype: nine files on `c46c020d` (2.2) |
| `route426r2.sh` | 3,177 | `0563113ee4fca66020fc7c6d9e913d096365362669715cecf4ad505b70a61c78` | K-UI's launch check over the 426 (3.6) |
| `rowbytes.py` | 498 | `348d772a79c841356cee0ea0b282f11f0b02747ac29d711a36b952a278e12fd3` | The call rows' sizes and digests as C initializers (3.11) |
| `run_models_r2.sh` | 2,426 | `341fda7e2c30db514d0cfdb3c8d3ddea496438885218fa202afc21d936df008d` | The six model runs (3.4) |
| `shape.py` | 1,550 | `5333e95b09e29cf367455884474a8e5f2eff9a6fff3e5934291b55b2bd47adba` | Code windows compared by instruction form, read by hand (3.11) |
| `stage_r2.sh` | 5,308 | `bc6675c10c1c7ffd1ad086748c48b17b7326ce6a577fbee9b9bdaf1789850aaf` | The stage check over K-UI's records (3.5) |
| `tail32.py` | 2,557 | `ecdc6d970a1ae398ec4cf57d028793fcf433a80ac7aa55b60b6002bcae13e9b3` | The TAIL32 bodies against Spec Ops US's (3.2) |
| `outputs/calls.txt` | 2,212 | `c80ffdbec897e67fbf5d75ad2aff9acf489aaff491ef032e663cac8f909b1544` | 3.1 |
| `outputs/compare-base-kui-bit24.txt` | 94 | `7f5960d60d669e83205a72aeb8813f523791df608794fb6383974456df1ac36d` | Base K-UI, the new word: no row changes (3.6) |
| `outputs/compare-proto-bit24.txt` | 2,124 | `f50a3f8d58535913243ab313b992c7f4a32d72bdfccfef03eff94e2253a6d81b` | Prototype, the new word: the three READY (3.6) |
| `outputs/compare-proto-round1-word.txt` | 936 | `a8f21f95c4b720793511d81d2f24d904d7d9ff290be66d05c61562215852cd36` | Prototype, round 1's word: the three stay UNSUPPORTED (3.6) |
| `outputs/compare-proto-withdrawn-bit24.txt` | 936 | `90e7ace047d96e672bb9531eb8577ff743a1b5ef4e53feaaeced0de97ccae8ad` | Prototype withdrawn, the new word: the same (3.6) |
| `outputs/compare-round1-record-base.txt` | 94 | `014892648874f1a02aded2024f7b3f40a9d502538035d48768e6df3d80029cb8` | Round 1's record against this base run: no row changes (3.6) |
| `outputs/inputs.txt` | 1,644 | `be1eb2e9d31334a7c929c3897aeb578e25e98a65a9766747e7e5fa60c659a636` | 3.10 |
| `outputs/lease2.jsonl` | 2,573 | `bee94eae25d83925f8a0c9468ea96054c5a651c4268f2b9eddb23011e244e189` | 3.4 |
| `outputs/pool-window.txt` | 80 | `3a62dd2765c56417460027375a3d9c36fb068298e7f0397c067018e76ca0d9d3` | 3.7 |
| `outputs/pool2.txt` | 339 | `43fefb654505d17983485e61d1e18381a79d519a2a6cc8625437b98195d9ef80` | 3.3 |
| `outputs/room.txt` | 3,961 | `52e02507490f7017dca6f5e1d2c80862272b4a338d9711a67e715cb78c28ef00` | 3.8 and 3.9 |
| `outputs/route426-base-fc.jsonl` | 147,610 | `690b3c3d89d6062ceb8bc5e7071663abe4feab838385356f9bee2c1b73c47de5` | Base K-UI, round 1's word (3.6) |
| `outputs/route426-base-fd.jsonl` | 147,610 | `a1d8c2795a446a3877f18a6a7c2e53f28366954279ac63da9a9dedb2381c2e68` | Base K-UI, the new word (3.6) |
| `outputs/route426-proto-fc.jsonl` | 147,877 | `773b6c779152517eb2b44cfcce4be606c6098e0369ec7ea9a7663f8f64619c05` | Prototype, round 1's word (3.6) |
| `outputs/route426-proto-fd.jsonl` | 148,069 | `652d855b608f9a7dc3765fe45b0a8b555ef55ac45ade6780d280e5ea8e3a6a2a` | Prototype, the new word (3.6) |
| `outputs/route426-proto-withdrawn-fd.jsonl` | 147,877 | `47fc525406c3b7feb6a3641f556d5fa207c89fad4b8a0e378fcd513a8a74f251` | Prototype withdrawn (`ALLOWED=0`), the new word (3.6) |
| `outputs/stage-r2.txt` | 1,675 | `2cc7a2358c53113034a31dd075fdc2c18a19286c60f3dbe4671678987ade683e` | 3.5 |
| `outputs/tail32.txt` | 1,483 | `238581c17ed68208128b6fc90d39c0fab58b8c921c921a8ce1c47e0e4221f235` | 3.2 |

## 2. Inputs

### 2.1 The owner's programs (read in place, never copied here)

`outputs/inputs.txt` gives each file this study read by name, with its
size, CRC-32 and SHA-256 (3.10).

| Programs | Files | Read by |
|---|---|---|
| 1017 `1017-MK-51010-RIPPIN-RIDERS`, 1173 `1173-MK-5101050-SNOW-SURFERS`, 1216 `1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD` | `1ST_READ.BIN`, `IP.BIN` | `calls.py`, `pool2.py`, `tail32.py`, `dis.py` and `rowbytes.py`; `shape.py` (1017 and 1173); the start-up model (both files, through `catfile.py`); K-UI's launch check and the stage check (`1ST_READ.BIN`, through `feed426.py` and `catfile.py`) |
| 1018 `1018-T22901D-50-ROADSTERS`, 1019 `1019-T22901N-ROADSTERS-RC7` | `1ST_READ.BIN` | `dis.py` (the spec's 3.14); K-UI's launch check |
| 1217 `1217-T41704N-SPECOPS-OMEGA-SQUAD` | `1ST_READ.BIN` | `tail32.py` (the reference) and `dis.py`; K-UI's launch check |
| 550 `550-T2202M-HEISEI-MAJANSOU`, 1388 `1388-T15113D-50-UNREAL-TOURNAMENT` | `1ST_READ.BIN` | `tail32.py`; K-UI's launch check |
| 1389 `1389-T15125N-UNREAL-TOURNAMENT` | `1ST_READ.BIN` | An early scratch run of `tail32.py`, tried as the reference; nothing from that run is used. K-UI's launch check |

- The other programs of the 426 were read only by K-UI's launch check
  (3.6), in the corpus list of
  `docs/evidence/cdda-b2-study-2026-12-05/corpus.py`.
- The corpus's `library.json` (the discs' track counts and product
  numbers):
  `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb`.

### 2.2 Source trees

| Tree | Identity | Use |
|---|---|---|
| This branch's base | `c46c020d75086133bd558df61664b73d0b1a5cb7`, tree `6819f85a6ec5cadefcec447908e48b4da4c58a0b` | Its `src`, `include`, `tests`, `tools`, `config` and Makefiles equal round 1's delivered K-UI `e3690f642191618e44dfda0291273c7411ae6801` (`git diff --stat` empty). The 426 base runs (3.6) ran in this worktree at `c46c020d`, with only this study's files added |
| `TREE_BASE` | `git archive c46c020d`, a `.deps` link to the main checkout's toolchain, and an empty scratch commit `02ce8331a1cc2ac8e687b5592693c3f098656461` (a git head for the build label) | K-UI's two objects, base side (3.9) |
| `TREE_PROTO` | The same with `proto.patch`, and an empty scratch commit `5e6543f49f44e6d0b1591da01fedc7665a95d47d` | The prototype: the 426 prototype runs, the stage check, the room builds, K-UI's two objects |

Checked by blob digests at the end: `TREE_BASE` equals `c46c020d` in
all 7,414 tracked files; `TREE_PROTO` differs from it in exactly the
nine files of `proto.patch`.

`proto.patch` was made by:

    for p in Makefile.dc Makefile.vmu-native-toy-suite include/kui/native_exit_rule_capability.h \
      include/kui/native_heap_restart.h include/kui/vmu_native_heap.h src/apps/games_native_cache.inc \
      src/core/vmu_native_heap.c src/loader/native_heap_restart_stage.inc src/loader/retail_entry.S; do
      diff -u --label a/$p --label b/$p TREE_BASE/$p TREE_PROTO/$p; done > $E/proto.patch

After the measurements, one comment line in it was renumbered to match
the spec (`include/kui/vmu_native_heap.h`: "3.2" to "3.3"; a comment
reaches no compiled byte). Checked at the end: `git apply --check` passes
on `c46c020d`, and `c46c020d`'s tree with `patch -p1 < proto.patch`
equals `TREE_PROTO` in all nine files but that one line.

### 2.3 Modules

| Module | SHA-256 | Note |
|---|---|---|
| Round 1's delivered CD music reader `005d600b1889`: `docs/evidence/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui`, and its copy `$W/module-fc.kui` (`cp`) | `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8` | Word `0xFC0003FF` |
| That reader with bit 24 (`0xFD0003FF`): `$W/module-fd.kui` | `af98f2337cc99f1a6283e6a0038edefe3958e62461606527f0b6fbadac9c8f04` | Scratch, host only, never packaged |
| Round 1's K-UI `e3690f642191`: `docs/evidence/cdda-f1-later-round-1/kui-boot-e3690f642191.kui` (and `kui-runtime-e3690f642191.kui`, the same bytes) | `7b9b13107d360a658dfd2877d20dc227ca9e1db703ec14d7a1d1c30579598edf` | The spec's 1 and check 1 (section 5): its recorded bytes |

    M=$R/docs/evidence/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui
    cp $M $W/module-fc.kui
    python3 -I $E/module_bit24.py $M 01000000 $W/module-fd.kui

K-UI's harness reads only the module's word and lease, so a copy with
another word stands for a reader that publishes it.

### 2.4 Evidence of other rounds, reused unchanged

| File (under `docs/evidence/`) | SHA-256 |
|---|---|
| `cdda-f1-later-round-1-spec/make_route426zt.py` | `82d832b611d6eb2be971418b2e13f2d778c2d64023fe6cfe9f84fab6baf86c11` |
| `cdda-f1-later-round-1-spec/compare426.py` | `5e5ca40b1adacc74fe60d8be80fc0551b5fded03ee6d6e750460e19239372969` |
| `cdda-f1-later-round-1-spec/stage_check.c` | `ab1668a32617f90d81c74a54b416c093388167c8fc7e5f46438421d345b199d5` |
| `cdda-f1-later-round-1-spec/dump_records.sh` (its `DUMP_WIRE` patch, applied inline by `stage_r2.sh`) | `ba8c761a7b2175867d8562f32816ab9aa9b65d2b8a4d7b66a184352d094aae4b` |
| `cdda-f1-later-round-1-spec/build_stage_check.sh` (its switch and source lists, in `stage_r2.sh`) | `622db5f58edde88904dcb5bc920c772b92ee6b7458c01a39828eb8baf8991ff7` |
| `cdda-f1-later-round-1-spec/route426zt.sh` (the form of `route426r2.sh`) | `7d5aa31a3633b23dad27e9841098513148b8b2d4f92194ce6e2af63d29fcf9f2` |
| `cdda-f1-later-round-1-spec/run_models.sh` (the model's hardware words, in `run_models_r2.sh`) | `6506b6dbcd5e7fe460ff0b8438aade621871592219348ea60279226953f98e0f` |
| `cdda-f1-later-round-1-spec/models.txt` (the initializers, allocators, returns and pools in `models_r2.txt`) | `a7e429a83b014d2ab59536cdb7bdbbf07a938f953e63f018a7e927e53f9c98dc` |
| `cdda-f1-later-round-1-spec/outputs/route426-proto-bit26.jsonl` (equals this round's base run, 3.6) | `690b3c3d89d6062ceb8bc5e7071663abe4feab838385356f9bee2c1b73c47de5` |
| `cdda-f1-later-round-1-spec/outputs/leasecmp.jsonl` (the spec's 3.9) | `522f42d6ebf1fd4983356315e1fedc336917f9880d65d0550e723342bbe41fb9` |
| `cdda-early-sdk-pd107-round-3/route426.c` | `548c672d15f50ae6a1a5927545a4ee89b86e41ffc3529c43887e920ee3120a1b` |
| `cdda-b2-study-2026-12-05/corpus.py` | `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d` |
| `cdda-stream-ports-2026-12-12/sh4dis.py` (the decoder `dis.py` loads) | `12dc70efd24ef354e701678d6d71f3d544e0ea2b40ef1de20409594df90cf0b1` |
| `cdda-f1-study-2026-12-11/emu.c` | `fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c` |
| `cdda-f1-study-2026-12-11/tables.txt` (the spec's 3.13 and 12) | `65eedf22ee4fc8b6e47d61b094c5f685e18d0721b4ac05983125f3f6ba87eb74` |
| `cdda-f1-study-2026-12-11/model-base.jsonl` (the spec's 12) | `5c75b56cdfecb029b3e12c64d575856e9508e0aa39d5c2209fe47dfdc387e0e4` |
| `cdda-ef-sizing-2026-12-09/tally.txt` (the spec's 12) | `145a8a348321cb9cf859b79424d668ae41026d2b72b19a0c747a218c22e29dd9` |
| `cdda-ef-sizing-2026-12-09/after-call.json` (the spec's 12) | `953a7af6671a97a772c24e12422501b7beec34b3b1b24a990dd7b01e4a13e529` |
| `cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py` | `a6df20c2f936f19a94ca8ffb14d671c6d69f81e9088cc73cba6b87f6143f1e2c` |
| `cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py` | `0c8d5f55685d38eb4aab58aabf79b2de5b65186023f47be8c921cff1f04892db` |
| `cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py` | `a398f8a922b98b00cc7dd4d3fb0f8eb01e3855cf2c758257d8b7cf4e2116eb9b` |
| `cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py` | `f1cf396e236999523ce343afe373cbc1526430217d4d0d677537d9fc53446df2` |
| `cdda-edc-study-2026-12-05/switches.txt` (the reader's recipe, 3.8) | `979ee036798ac349977d041c37b9afcb6b0a7253497ebd9ef1f75d5e490bb189` |
| `cdda-f1-later-round-1/console-2026-12-14/README.md` (the spec's 1 and 3.13) | `2a7ae928294b4c4b54231e0ba7c4835503661a47647a7512358805427a3abe50` |

### 2.5 The start-up model and the compilers

`run_models_r2.sh` (3.4) builds the model in its own temporary folder:

    D=$R/docs/evidence
    python3 -I $D/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py $D/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py \
      $D/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py \
      $D/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py $D/cdda-f1-study-2026-12-11/emu.c emu_r3s.c
    python3 -I $E/make_emu_r2.py emu_r3s.c emu_r2.c
    cc -O2 -w emu_r2.c -o emu_r2

| Item | SHA-256 |
|---|---|
| `emu_r3s.c` (round 1's model; the run's log names it) | `8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63` |
| `emu_r2.c` (with `EMU_LEASE2`; the run's log names it) | `3dbfa5b39d3b83b58d4d20de8964b1e13b29336d8f95195cd4396c3ea1d892c9` |

The runs' own binary was not kept. Binaries built from the same two
sources in `$W/model` by the same `cc` command: `emu_r3s`
`586e168650a6e701f9d3bfc270fdcc3f371901d81d672066a4f66daef0794809`,
`emu_r2` `eccb616f38e4f6c88b8b996e45f363abac0144f2509cfa3231f153b385991913`.

Compilers: host `cc` 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.1);
`sh-elf-gcc` 15.2.0 and the KOS environment, both from the main
checkout's `.deps`, used read-only; Python 3.13.18.

## 3. Outputs and their commands

### 3.1 `outputs/calls.txt` (the spec's 2, 3.1 and 5)

    { python3 -I $E/calls.py $G/1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN rr
      python3 -I $E/calls.py $G/1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN ss
      python3 -I $E/calls.py $G/1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/1ST_READ.BIN so; } > $E/outputs/calls.txt

### 3.2 `outputs/tail32.txt` (the spec's 3.1)

    python3 -I $E/tail32.py $G/1217-T41704N-SPECOPS-OMEGA-SQUAD/1ST_READ.BIN \
      $G/1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN $G/1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN \
      $G/1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/1ST_READ.BIN $G/550-T2202M-HEISEI-MAJANSOU/1ST_READ.BIN \
      $G/1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN > $E/outputs/tail32.txt

then five lines appended by hand, from `dis.py`'s listing of 1017 and
1217 at the initializer + 0x120 (the file says so).

### 3.3 `outputs/pool2.txt` (the spec's 3.1, 3.8 and 5)

    { python3 -I $E/pool2.py $G/1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN rr
      python3 -I $E/pool2.py $G/1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN ss
      python3 -I $E/pool2.py $G/1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/1ST_READ.BIN so; } > $E/outputs/pool2.txt

### 3.4 `outputs/lease2.jsonl` (the spec's 2, 3.1 and 3.9)

    B2_CORPUS=... JOBS=6 bash $E/run_models_r2.sh $W/model/out > $W/model/run.log 2>&1
    python3 -I $E/lease2cmp.py $W/model/out $E/models_r2.txt > $E/outputs/lease2.jsonl

Six runs (three programs, without and with the lease), 1.5 billion steps
each. Their outputs and logs (up to 5.7 MB each, mostly the allocator
log) stayed in scratch and were deleted.

### 3.5 `outputs/stage-r2.txt` (the spec's 1, 3.9 and 5)

    B2_CORPUS=... EXTRA_DEF="$ZT $HC" bash $E/stage_r2.sh TREE_PROTO TREE_PROTO $W/module-fd.kui 8CED68E8 \
      1017:8C00F3D0 1173:8C00F3CC 1216:8C00F37C > $W/stage-r2.txt 2> $W/stage-r2.err

The file holds the script's two header lines (its stderr) and its three
results, with the scratch paths shortened to the trees' names. The
stacks are the model's at each program's first initializer entry
(`lease2.jsonl`); `8CED68E8` is the prototype's stage end
(`outputs/room.txt`).

### 3.6 K-UI's launch check over the 426, and the comparisons (the spec's 2 and 5)

    export B2_CORPUS=...
    EXTRA_DEF="$ZT" bash $E/route426r2.sh $R $W/module-fc.kui $W/r426/base-fc.jsonl
    EXTRA_DEF="$ZT" bash $E/route426r2.sh $R $W/module-fd.kui $W/r426/base-fd.jsonl
    EXTRA_DEF="$ZT $HC" bash $E/route426r2.sh TREE_PROTO $W/module-fd.kui $W/r426/proto-fd.jsonl
    EXTRA_DEF="$ZT $HC" bash $E/route426r2.sh TREE_PROTO $W/module-fc.kui $W/r426/proto-fc.jsonl
    EXTRA_DEF="$ZT -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=0" \
      bash $E/route426r2.sh TREE_PROTO $W/module-fd.kui $W/r426/proto-withdrawn-fd.jsonl
    # each $W/r426/NAME.jsonl copied unchanged to $E/outputs/route426-NAME.jsonl
    B=$E/outputs/route426-base-fc.jsonl
    python3 -I $R1/compare426.py $B $E/outputs/route426-proto-fd.jsonl > $E/outputs/compare-proto-bit24.txt
    python3 -I $R1/compare426.py $B $E/outputs/route426-proto-fc.jsonl > $E/outputs/compare-proto-round1-word.txt
    python3 -I $R1/compare426.py $B $E/outputs/route426-proto-withdrawn-fd.jsonl \
      > $E/outputs/compare-proto-withdrawn-bit24.txt
    python3 -I $R1/compare426.py $B $E/outputs/route426-base-fd.jsonl > $E/outputs/compare-base-kui-bit24.txt
    python3 -I $R1/compare426.py $R1/outputs/route426-proto-bit26.jsonl $B > $E/outputs/compare-round1-record-base.txt

- The stderr of the last four runs was kept in scratch until the end:
  each names its tree, its module's digest, its switches and "rows 426".
- `route426-base-fc.jsonl` equals round 1's `route426-proto-bit26.jsonl`
  byte for byte (2.4; `compare-round1-record-base.txt`: 0 rows changed).

### 3.7 `outputs/pool-window.txt` (the spec's 3.12 and 5)

    python3 -I $E/pool_window.py $E/outputs/route426-proto-fd.jsonl > $E/outputs/pool-window.txt

### 3.8 `outputs/room.txt` (the spec's 3.7, 3.10, 3.12 and 5)

- The file holds its build command. Both readers were built clean in
  `TREE_PROTO`: `build/call-room` with `TOY_HEAP_CALL=1`,
  `build/call-off` without it.
- The recipe's own VGA check (`tools/check_native_test_vga.py`) printed
  "PASS native test reader VGA handoff, catalog and packaged boot stage"
  for both.
- Sizes by `sh-elf-size -A` and `sh-elf-nm -S` on the stage ELF and
  `stat` on the binaries; each part found by a byte search in round 1's
  module.
- Both builds stayed in scratch and were deleted.

### 3.9 K-UI's two objects (in `outputs/room.txt`)

In `TREE_BASE` and in `TREE_PROTO`, with the KOS environment sourced
(`.deps/kos/environ.sh`):

    make -f Makefile.dc build/dc/src/core/vmu_native_heap.o build/dc/src/apps/games_retail.o

then `sh-elf-size -A` on each object. Each tree's `Makefile.dc` gives
the switches (in `TREE_PROTO`, the new two among them).

### 3.10 `outputs/inputs.txt` (2.1)

    python3 -I $E/inputs.py $G 1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN 1017-MK-51010-RIPPIN-RIDERS/IP.BIN \
      1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN 1173-MK-5101050-SNOW-SURFERS/IP.BIN \
      1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/1ST_READ.BIN 1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/IP.BIN \
      1018-T22901D-50-ROADSTERS/1ST_READ.BIN 1019-T22901N-ROADSTERS-RC7/1ST_READ.BIN \
      1217-T41704N-SPECOPS-OMEGA-SQUAD/1ST_READ.BIN 550-T2202M-HEISEI-MAJANSOU/1ST_READ.BIN \
      1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN 1389-T15125N-UNREAL-TOURNAMENT/1ST_READ.BIN \
      > $E/outputs/inputs.txt

### 3.11 Read by hand, not stored

`dis.py` printed instructions to the terminal for the spec's 3.1 (the
second routines, their callers and the finish), 3.14 (Roadsters' restart
routine and its callers) and `outputs/tail32.txt`'s last lines:

    python3 -I $E/dis.py $R/docs/evidence/cdda-stream-ports-2026-12-12 PROGRAM START END
    python3 -I $E/dis.py $R/docs/evidence/cdda-stream-ports-2026-12-12 PROGRAM --refs VALUE

`shape.py` compared code windows of 1017 and 1173 by instruction form
(a PC-relative load by opcode and register, a branch by opcode), for
3.1's "the same code at shifted addresses", among them:

    python3 -I $E/shape.py $G/1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN 8c05d376 \
      $G/1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN 8c05d636 140

No listing is kept: the spec gives only addresses and short facts.

`rowbytes.py` printed the three programs' sizes and SHA-256s as C
initializers for the call rows in `proto.patch` (checked at the end:
the same digests as `outputs/inputs.txt`):

    python3 -I $E/rowbytes.py $G/1017-MK-51010-RIPPIN-RIDERS/1ST_READ.BIN \
      $G/1173-MK-5101050-SNOW-SURFERS/1ST_READ.BIN $G/1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD/1ST_READ.BIN

## 4. Notes

- **Checked again at the end, byte for byte:** `lease2cmp.py` on the kept
  model outputs; `calls.py`, `pool2.py`, `pool_window.py` and
  `inputs.py`; the five comparisons; `tail32.py` (the file's lines
  before the five by hand).
- **Changed after a run:**
  - `run_models_r2.sh`: its header comment only. It had said that the
    model holds Rippin' Riders and Snow Surfers in a wait before their
    second call; the model never reached that wait (skips 0). The code
    is the code that ran.
  - `tail32.py`: its listing was widened (every differing halfword,
    each marked where it lies in a literal) and it gained its SPDX line;
    its output was made again with the file as it is here.
  - `proto.patch`: one comment line (2.2).
- **Not kept:** the scratch `apply_proto.py`, which wrote the prototype
  into `TREE_PROTO`. `proto.patch` records that tree as measured (2.2).
- **An ad-hoc probe** (break points on the model, about 36 million steps
  on 1017) agreed that the model stays in the boot's file-read loop. Its
  command was not kept; the spec rests on `lease2.jsonl`, not on it.
- **Not run here:** step 0's budget plan, the lease transaction's 11
  checks and the five live comparisons; the host tests the spec's
  section 4 names; the preprocessed K-UI half of the switch-off check;
  `make test-game-vga`. The spec's section 10 lists them.
- **Deleted at the end** (scratch, outside the repository): the model's
  sources, binaries, logs and outputs; the K-UI records and stage-check
  files; the 426 rows' scratch copies and their stderr; the module
  copies; the two scratch trees and their builds; the scratch copies of
  these scripts.
