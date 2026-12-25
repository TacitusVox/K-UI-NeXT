<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1's later kinds, round 3 spec (the late route bind)

The evidence for [cdda-f1-later-round-3-spec.md](../../cdda-f1-later-round-3-spec.md).
Host only, 14 December 2026, between 03:35 and 06:47 CST. Nothing here was
run on a console, and no reader was packaged.

**No game bytes.** The owner's programs were read in place, in the
corpus folder outside the repository, only by the compiled start-up model
and probe (their paths as arguments) and by `python3 -I` scripts kept
outside that folder. Nothing here holds a program's bytes: only
addresses, register values, counts, results, 32-bit marks and SHA-256
digests. The model's memory dumps and the K-UI records written for the
runs stayed in scratch and were deleted at the end of the study.

Names used below: `R` is the repository (this worktree); `E` this
folder; `S` the scratch folder outside the repository; `G` the corpus's
`games` folder (`B2_CORPUS` is its parent); `W` the scratch work folder
(`$S/work`). `TREE_BASE` and `TREE_PROTO` are the two scratch source
trees (section 2.2).

## 1. Files

| File | SHA-256 | What it is |
|---|---|---|
| `make_emu_late.py` | `a0bd98b8a2004fb7551ad14f68fd65ca5ef67c68ee4eb479afce44bdae1b2043` | Writes `emu_late.c`: round 1's start-up model with the late study's opt-in logs (VBR, the interrupt area's writes in episodes, firmware calls, register writes, cache operations), marks, dumps and a write guard |
| `late_points.py` | `42fecbbbd27d89f9471f12dc0069ded75440ad27ec583fd68a9a7e0d9cd419a5` | Per program: the model to its step limit; then dumps at the heap call and at the first drive call; then `late_probe` on both |
| `late_probe.c` | `42ef46efb2be88dca986ff19f9a9d239a78f19daa16752eaa2dbb55045b43532` | The stage's route admission, the image-only family proof and the prototype's late rule and mark, on a dump |
| `lease_guard.py` | `f0088c68efcf5f1b7fcfaeeb6d5c86ca439cb47e60c8b083e19ae6676f2de28f` | The model with the stage's three lease calls and a guard on the lease's payload: writes into it, and the game's requests by phase |
| `start_order.py` | `c3b51cdcb3ddfe4aeef9809fd065efef152225e862380062013a65b6b525ecd7` | The callers above the heap call and above the hardware set-up (a static heuristic), and the model's visits to named addresses after the call |
| `module_bits.py` | `8a11bb80c38487465c1e889424ca1114cdc60929ff4f6d214d661ee2ac6d44db` | A host-only copy of the accepted reader with more bits in its published word |
| `step0_late.sh` | `5778149f9752c545a90d76e0cbf4084d2601e781ba3188223973148fa0f6ed86` | F-1's review of a row on the model's memory, with round 1's step-0 tools, for the late programs |
| `stage_late.sh` | `16bd28b02a0f4b76b1fb105c65bb0767bbb62229837e4d73aa437a5ee71091ff` | The prototype K-UI's records for named programs through round 1's `stage_check.c` at a given stage end, with their stacks |
| `stage426_end.sh` | `227c3307568c11a66299bc975660b272c5b2113f205d35054dc45b93fd3d8116` | Every READY record of the 426 through `stage_check.c` at two stage ends |
| `proto.patch` | `c9dca0c290e56fcdbd1d32a3c14fd5a6c8a7c2b3f7f4785b15ee7382b7befc7c` | The prototype: 10 files against round 1's source |
| `outputs/late-points.jsonl` | `0febb90fb2cdfad85b24aa7a7a617886d9271e89209c79d1c4ce066ab3896f36` | 3.1's set-up, drive calls, registers and the late rule at both points, for 9 programs |
| `outputs/lease-guard.jsonl` | `f31796079b305316fd77bc13390d3112d1e2142ae5ebfa6e1347784c5767ba89` | 3.9's lease table |
| `outputs/start-order.txt` | `24ad6a9e573ed8f334c4086df351f13289b143c017cdcd193a4f2a4057ef93aa` | 3.1's chains to the install routine |
| `outputs/step0-late.txt` | `c878e9079210c8ca8cc318c3938eeb78dea25158b26aa707e097ece18a4880f4` | 3.9's step 0 |
| `outputs/stage-late.txt` | `db6782cdcaee188799664489531c6cbc72e4d572aa2e4cf58a6b3d470d0fd814` | 3.9: the five at the prototype's stage end |
| `outputs/stage426-end.txt` | `a7e897c9780bf7df97e8f62806c8709c7ef79eb21347b9e718f2d3fe554b87ca` | 3.9: the 190 records at both stage ends, the summary |
| `outputs/stage426-end.jsonl` | `d689e93e253d89d6809c382a2e481676af68f4f103dddc215ae47d522def74c0` | The same, one line per record |
| `outputs/route426-proto-bit25.jsonl` | `763536a775b03b0c2a4a53ea854a2f3a2f6e3df326e8a98dd163263bb78da52e` | K-UI's launch check over the 426: the prototype K-UI, the word `0xFE0003FF` |
| `outputs/compare-proto-bit25.txt` | `24c79b673899ac5500c452120c4f9658b57d934b8ceab11126f588fe5e2083e6` | Against round 1 (base): the prototype with bit 25 |
| `outputs/compare-proto-round1-word.txt` | `339dcd83d9a03377f02582500ca6e47a1bae0909c18b49a819c44512cdc0b4c9` | The prototype with round 1's word `0xFC0003FF` |
| `outputs/compare-proto-withdrawn-bit25.txt` | `8a54352f5b25a4ab36dfead7894c8fea6a6d1765a63304cba037ea05ebeb1898` | The prototype with the withdraw value 0 and bit 25 |
| `outputs/compare-base-kui-bit25.txt` | `3121b22ffb4db2f9bf97d3f1702ebc9c2887ddd71edc82684f7413836cc3c81c` | Round 1's K-UI with bit 25 |
| `outputs/room.txt` | `deb18780de6cddba1ac1dfb79f397d2123e2ca1b399c273ebaea884e967364e0` | 3.12's room, with its build command |

## 2. Inputs

### 2.1 The owner's programs (read in place, never copied here)

Each is `$G/<folder>/1ST_READ.BIN`, named by its `IP.BIN`.

| Number | Folder | Bytes | CRC-32 | SHA-256 |
|---|---|---|---|---|
| 425 | `425-17706D-50-F1-RACING-CHAMPIONSHIP` | 2,064,580 | `69A8D955` | `cf06ad94dd54ca6dec5e6c4161cf58594bec1cb6fe31c8ae9b34cf3a5131511d` |
| 1284 | `1284-T17703D-50-SUZUKI-ALSTARE-EXTREME-RACING` | 1,033,152 | `5EF8662C` | `35d305714769c50fd22ac3077e7650c3c57c84a40c65166085e2fc6c71bfe48a` |
| 1285 | `1285-T17703N-SUZUKI-ALSTARE-EXTREME-RACING` | 1,032,768 | `3F0D3574` | `41d5fbc3fcb4ac619a79670e1f0d269e3e4e6736a7a178f1c7f844747c2b9ecd` |
| 206 | `206-T8120D-50-DAVE-MIRRA-FREESTYLE-BMX` | 3,843,492 | `94735121` | `230b694e6445c6d0e91e8f350ad950bf27166776ba0117a16537b37ddaebe552` |
| 207 | `207-T-8120N-DAVE-MIRRA-FREESTYLE-BMX` | 3,886,244 | `77D187B2` | `92a401674dce43cd6c8239b1954fca133228285569db74e3c7f36a4f867e7fbf` |
| 1370 | `1370-MK-5109505-UEFA-DREAM-SOCCER` | 1,670,980 | `8F9E3F5F` | `668d4f6207d116b3b3f928920405b4fd1483dfaf60a3f473e3fa405331423301` |
| 1446 | `1446-T36811D-05-WWTBAM` | 518,148 | `8008A183` | `72d53d4a0c4060aef440dd88b731b058f6b1fe8da039abcc76e81d3138cdc259` |
| 946 | `946-T36811D-05-WWTBAM` | 508,388 | `5F18862E` | `8d6eae594047d3fc53f17d3e3758929fab50f45b78aacf0174b95f5a0901f30c` |
| 987 | `987-T15002M-REDLINE-RACER` | 901,280 | `48F9DCCB` | `ad84bc99530a38689fb6013ecc7b8325e7027c3e68587b5a65066c473880ef85` |

- Dave Mirra's prefixes (the files less their zero tails, which are
  zeros and then `0xDEADDEAD`): 206's first 3,712,448 bytes
  `1c4dbf145e15af17207d8696dc77f3a8dec19af10f37b01f4ba95a1174c51d17`;
  207's first 3,755,200 bytes
  `be0eb2e3689da922bf01514d960ffea305689aa6bd6721ab775139e9907806a0`.
- The corpus's `library.json` (the discs' tracks, section 2 of the spec):
  `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb`.
- The other 417 programs of the 426 were read only by K-UI's launch check
  and the stage check (sections 3.6 to 3.8 below), through the corpus
  list of `docs/evidence/cdda-b2-study-2026-12-05/corpus.py`.

### 2.2 Source trees

| Tree | Identity | What it is |
|---|---|---|
| Round 1's source | `e3690f642191618e44dfda0291273c7411ae6801` | Round 1's delivered K-UI; the main branch's head `64c21eba0616550a50605f99c334a734966f5da9` has the same `src`, `include`, `tests` and `tools` |
| This branch | `d3da5bab36b4ec4cee0837aa0bbbc93009a139b3` | The docs base of this study (older than round 1's code commits) |
| `TREE_BASE` | scratch commit `4bcd27c978194cf9b29767c70db90507da45094d`, tree `2c8fe9a6af0a9b86884d4d242e450dc96f8e7b50` | `e3690f64`'s tree less the 9 images under `resources/Share-1280`; its 3,020 files under `src`, `include`, `tests`, `tools` and the Makefiles checked identical to `e3690f64`'s |
| `TREE_PROTO` | `TREE_BASE` with `proto.patch` | The prototype. It was a scratch commit (`622bfa3212beaa2f561563f9b6719ed891fcb03c`, tree `4a9f6b38dfa1ee09baa9634334df0296ee46d7b4`: the K-UI side and a first late header) plus 7 later edits; the run logs name that commit and their count of edits |
| Round 1's step 0 | `95c86abbed5e1aac4c782320e66f180a8bc01b93` | Its `docs/evidence/cdda-f1-later-round-1-step0/` tools (2.5) |

`proto.patch` was made, and checked, by:

    for p in Makefile.dc Makefile.vmu-native-toy-suite include/kui/native_exit_rule_capability.h \
      include/kui/native_sdk_sci_late.h src/apps/games_native_cache.inc src/core/vmu_native_heap.c \
      src/loader/retail_entry.S src/loader/toy_suite_report_save.inc src/loader/toy_wire_stream.c \
      src/loader/vmu_native_sdk_sci_route_stage.inc; do
      diff -u -N --label a/$p --label b/$p TREE_BASE/$p TREE_PROTO/$p; done > proto.patch
    # check: a copy of TREE_BASE with `patch -p1 < proto.patch` equals TREE_PROTO file for file

### 2.3 Modules

| Module | SHA-256 | Note |
|---|---|---|
| The accepted CD music reader `36dda6dc085a`, `docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui` | `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1` | Word `0xF80003FF` |
| Its copy with bit 26 (round 1's word `0xFC0003FF`), `$W/module-fc.kui` | `bd264550d05ff7ef3aa2d8794649225fb052a21408827211008edba8a1d6af34` | Scratch, host only |
| Its copy with bits 26 and 25 (`0xFE0003FF`), `$W/module-fe.kui` | `2917a0cc2500578b7835fe0020f47bb073d65b0c80cd51bd0a86a18f5c44d6c7` | Scratch, host only |

    python3 -I $E/module_bits.py $M 04000000 $W/module-fc.kui
    python3 -I $E/module_bits.py $M 06000000 $W/module-fe.kui     # M: the accepted reader above

K-UI's harness reads only the module's word and lease, so a copy with
another word stands for a reader that publishes it.

### 2.4 Evidence of other rounds, reused unchanged

| File (under `docs/evidence/`) | SHA-256 |
|---|---|
| `cdda-f1-later-round-1-spec/dump_records.sh` | `ba8c761a7b2175867d8562f32816ab9aa9b65d2b8a4d7b66a184352d094aae4b` |
| `cdda-f1-later-round-1-spec/build_stage_check.sh` | `622db5f58edde88904dcb5bc920c772b92ee6b7458c01a39828eb8baf8991ff7` |
| `cdda-f1-later-round-1-spec/stage_check.c` | `ab1668a32617f90d81c74a54b416c093388167c8fc7e5f46438421d345b199d5` |
| `cdda-f1-later-round-1-spec/route426zt.sh` | `7d5aa31a3633b23dad27e9841098513148b8b2d4f92194ce6e2af63d29fcf9f2` |
| `cdda-f1-later-round-1-spec/make_route426zt.py` | `82d832b611d6eb2be971418b2e13f2d778c2d64023fe6cfe9f84fab6baf86c11` |
| `cdda-f1-later-round-1-spec/compare426.py` | `5e5ca40b1adacc74fe60d8be80fc0551b5fded03ee6d6e750460e19239372969` |
| `cdda-f1-later-round-1-spec/models.txt` | `a7e429a83b014d2ab59536cdb7bdbbf07a938f953e63f018a7e927e53f9c98dc` |
| `cdda-f1-later-round-1-spec/run_models.sh` (the model's hardware words, read for `HW`) | `6506b6dbcd5e7fe460ff0b8438aade621871592219348ea60279226953f98e0f` |
| `cdda-f1-later-round-1-spec/outputs/route426-proto-bit26.jsonl` (equals this round's base run) | `690b3c3d89d6062ceb8bc5e7071663abe4feab838385356f9bee2c1b73c47de5` |
| `cdda-f1-later-round-1-spec/outputs/leasecmp.jsonl` (the spec's 3.9: free bytes and compared requests) | `522f42d6ebf1fd4983356315e1fedc336917f9880d65d0550e723342bbe41fb9` |
| `cdda-early-sdk-pd107-round-3/route426.c` | `548c672d15f50ae6a1a5927545a4ee89b86e41ffc3529c43887e920ee3120a1b` |
| `cdda-early-sdk-pd107-round-3/route426.sh` | `c740b18fa17996bea972be65688de1927804446a25b547a40efb4665f302f074` |
| `cdda-b2-study-2026-12-05/corpus.py` | `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d` |
| `cdda-f1-study-2026-12-11/emu.c` | `fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c` |
| `cdda-f1-study-2026-12-11/model-base.jsonl` | `5c75b56cdfecb029b3e12c64d575856e9508e0aa39d5c2209fe47dfdc387e0e4` |
| `cdda-f1-study-2026-12-11/proto/make_coherence_host.py` | `6323b4a0e67787940ded42f7f1d85751a4bb2e50405de877f407780e3ef69733` |
| `cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py` | `a6df20c2f936f19a94ca8ffb14d671c6d69f81e9088cc73cba6b87f6143f1e2c` |
| `cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py` | `0c8d5f55685d38eb4aab58aabf79b2de5b65186023f47be8c921cff1f04892db` |
| `cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py` | `a398f8a922b98b00cc7dd4d3fb0f8eb01e3855cf2c758257d8b7cf4e2116eb9b` |
| `cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py` | `f1cf396e236999523ce343afe373cbc1526430217d4d0d677537d9fc53446df2` |
| `cdda-groups-b-d-after-e1/stub.c` | `d0f3278fbbf2740f7d963c6fd90b333923d98c49ce0109c0deb3b13508fa72e6` |
| `cdda-edc-study-2026-12-05/switches.txt` | `979ee036798ac349977d041c37b9afcb6b0a7253497ebd9ef1f75d5e490bb189` |

### 2.5 Round 1's step-0 tools

From `95c86abb`'s `docs/evidence/cdda-f1-later-round-1-step0/`, copied
unchanged to `$W/step0src` (this branch does not have them):

| File | SHA-256 |
|---|---|
| `README.md` | `b15fbd896e691128993d1490fee56a3b77d31d7e3061e0a79cc5ea89225cf2cc` |
| `lease_at_return.c` | `666228140e7227f98ad04d24a44282961703d4caa56ed73578955283fd597193` |
| `route_at_call.c` | `ea87fe4fc1bfbd4145df8c04578c6e143f805c8fd26c3e550fe06c93ac73b128` |
| `run.sh` | `a5f98500f5465c02d0a12621a726dade2f8b7c87c3570e48b51481a9832039f4` |
| `stage_check.c` | `71436fe90150e15ff1e56a78e253b8d36c6995a627ea411083f098dca254b54c` |
| `stage_defs_host.txt` | `07590635809a10e493e0deec483760df587f005e6c66094ea6e84f40e0110065` |

### 2.6 The start-up model, the probe and the compilers

    D=$R/docs/evidence
    python3 -I $D/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py \
      $D/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py \
      $D/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py \
      $D/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py \
      $D/cdda-f1-study-2026-12-11/emu.c $W/emu_r3s.c
    python3 -I $E/make_emu_late.py $W/emu_r3s.c $W/emu_late.c
    cc -O2 -w $W/emu_r3s.c -o $W/emu_r3s;  cc -O2 -w $W/emu_late.c -o $W/emu_late
    cd TREE_PROTO; cc -std=c11 -O2 -w $(cat $W/step0src/stage_defs_host.txt) -I include -I src/core \
      $E/late_probe.c src/core/native_sdk_sci_route.c src/core/vmu_native_heap.c src/core/vmu_native_program.c \
      src/core/vmu_native_discovery.c src/core/vmu_native_runtime.c src/core/vmu_native_stage_placement.c \
      src/core/hash.c src/core/data.c src/core/native_sdk_sci_family.c src/core/vmu_native_exit.c \
      src/core/vmu_native_patch.c src/core/vmu_native_layout.c $D/cdda-groups-b-d-after-e1/stub.c -o $W/late_probe

| Item | SHA-256 |
|---|---|
| `emu_r3s.c` (equals round 1's model) | `8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63` |
| `emu_late.c` | `838a61f79245ad0a93a11e6229b111ce8a256a59798e6322ac685a1b19c70bee` |
| `emu_r3s` (binary, this host) | `586e168650a6e701f9d3bfc270fdcc3f371901d81d672066a4f66daef0794809` |
| `emu_late` (binary, this host) | `1b1f002f46d8b27bc20fb083753dc9cde709eab697a5d5f1e658393bfb602aa9` |
| `late_probe` (binary, this host) | `8812d039b628bf987f8e69b1cd76ac4a67ea5648a78b629ef0ce90998c4733c7` |

Compilers: host `cc` 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.1); `sh-elf-gcc`
15.2.0 (the repository's `.deps/sh-elf`); Python 3.13.18.

## 3. Outputs and their commands

Times are CST. `ZT="-DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1"`,
`LR="-DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1"`.

### 3.1 `outputs/late-points.jsonl` (06:25, 46 s)

    python3 -I $E/late_points.py $G $W/emu_late $W/late_probe \
      $R/docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl $W/dumps 200000000 \
      425 1284 1285 206:3712448 207:3755200 1370 1446 946 987 > $E/outputs/late-points.jsonl

The dumps went to `$W/dumps` and were removed by the script. An earlier
run of this script used an older encoding of the probe's result; it was
run again with the current probe, and only the probe's fields changed.

### 3.2 `outputs/lease-guard.jsonl` (03:52)

    python3 -I $E/lease_guard.py $G $W/emu_late \
      $R/docs/evidence/cdda-f1-later-round-1-spec/models.txt 200000000 425 1284 1285 206 207 \
      > $E/outputs/lease-guard.jsonl

### 3.3 `outputs/start-order.txt` (04:20)

    python3 -I $E/start_order.py $G $W/emu_late 7000000 \
      1284:8c0f4dbc:8c0aa8c0:8c08155e:8c0a7320,8c081548,8c0f5164,8c100dcc \
      1285:8c0f4fa4:8c0aaaa0:8c0817b6:8c0a7540,8c0817a0,8c0f534c,8c100c94 \
      206:8c045f40:8c1417d4:8c1456fe:8c13f580,8c1456e8,8c04585c,8c045994 \
      207:8c045f40:8c147914:8c14b83e:8c1456c0,8c14b828,8c04585c,8c045994 \
      425:8c190db0:8c0ccf66:-:8c0cd020,8c0ccf7c,8c1917e0,8c1ba878 > $E/outputs/start-order.txt 2>&1

### 3.4 `outputs/step0-late.txt` (04:09)

    B2_CORPUS=... EXTRA_DEF="$LR" bash $E/step0_late.sh $W/s0 $W/step0src TREE_PROTO \
      $W/module-fe.kui $W/emu_r3s 8ced8000 1284 1285 206 207 425 > $E/outputs/step0-late.txt 2>&1

Run on the prototype's scratch commit, before its 7 later edits; none
of those edits touches a file this script compiles or the K-UI records
it reads (the records equal those of 3.7). The stage end `8CED8000` is
an estimate made before the prototype was built, above the real
`8CED7948`: a stricter placement test.

### 3.5 `outputs/stage-late.txt` (06:24)

    B2_CORPUS=... EXTRA_DEF="$LR" bash $E/stage_late.sh TREE_PROTO TREE_PROTO $W/module-fe.kui 8ced7948 \
      1284:8c00f3e0 1285:8c00f3e0 206:8c00f330 207:8c00f330 425:8c00f3ec

The file holds the script's two header lines (stderr) and its results.
The stacks are the model's at the heap call (3.4).

### 3.6 `outputs/stage426-end.txt` and `.jsonl` (06:46, 42 s)

    B2_CORPUS=... EXTRA_DEF="$LR" bash $E/stage426_end.sh TREE_PROTO TREE_PROTO $W/module-fe.kui \
      8CED6728 8CED7948 $W/s426/stage426-end
    # .txt: the two header lines (stderr) and the summary; .jsonl: copied unchanged

### 3.7 K-UI's launch check over the 426, and the comparisons

    export B2_CORPUS=...; R1=$R/docs/evidence/cdda-f1-later-round-1-spec
    EXTRA_DEF="$ZT" bash $R1/route426zt.sh TREE_BASE $W/module-fc.kui $W/r426/base-fc.jsonl          # 04:00
    EXTRA_DEF="$ZT" bash $R1/route426zt.sh TREE_BASE $W/module-fe.kui $W/r426/base-fe.jsonl          # 04:01
    EXTRA_DEF="$ZT $LR" bash $R1/route426zt.sh TREE_PROTO $W/module-fe.kui $W/r426b/proto-fe.jsonl   # 06:25
    EXTRA_DEF="$ZT $LR" bash $R1/route426zt.sh TREE_PROTO $W/module-fc.kui $W/r426b/proto-fc.jsonl   # 06:26
    EXTRA_DEF="$ZT -DKUI_NATIVE_LATE_ROUTE=1" \
      bash $R1/route426zt.sh TREE_PROTO $W/module-fe.kui $W/r426b/proto-withdrawn-fe.jsonl            # 06:26
    python3 -I $R1/compare426.py $W/r426/base-fc.jsonl $W/r426b/proto-fe.jsonl  > $E/outputs/compare-proto-bit25.txt
    python3 -I $R1/compare426.py $W/r426/base-fc.jsonl $W/r426b/proto-fc.jsonl  > $E/outputs/compare-proto-round1-word.txt
    python3 -I $R1/compare426.py $W/r426/base-fc.jsonl $W/r426b/proto-withdrawn-fe.jsonl \
      > $E/outputs/compare-proto-withdrawn-bit25.txt
    python3 -I $R1/compare426.py $W/r426/base-fc.jsonl $W/r426/base-fe.jsonl   > $E/outputs/compare-base-kui-bit25.txt
    cp $W/r426b/proto-fe.jsonl $E/outputs/route426-proto-bit25.jsonl

| Run | SHA-256 of its rows |
|---|---|
| `base-fc` (round 1's K-UI and word: the base) | `690b3c3d89d6062ceb8bc5e7071663abe4feab838385356f9bee2c1b73c47de5`, equal to round 1's `route426-proto-bit26.jsonl` and its build's check 4 |
| `base-fe` | `56cba2ad77694854f286ecafc753db515d89d12bb04278e66d2198e53acf9e98` |
| `proto-fe` | `763536a775b03b0c2a4a53ea854a2f3a2f6e3df326e8a98dd163263bb78da52e` |
| `proto-fc` | `1e63480f645307e83af51e4c6b69f063f739f8b583361fa7e41b6e920da6525c` |
| `proto-withdrawn-fe` | `b6998e573304cad1510acf57ffb0549335976dedaf62bca74713ac4b573d4b58` |

- The three prototype runs were made twice: on the prototype's scratch
  commit at 04:01 (the K-UI side complete; the run logs say "changes 0")
  and on the whole prototype at 06:25 to 06:26 ("changes 7"). Each pair
  gave the same rows. The withdraw run at 04:01 set
  `-DKUI_NATIVE_LATE_ROUTE_ALLOWED=0`; the later one left it to its
  default, 0.
- A run with the accepted reader's own word (`0xF80003FF`) was made and
  not kept (rows
  `17b7fcd08341f05cc85fe20bd4f0b059b8471e4b6dbc13b8ecef2ae406c06046`).
  It shows round 1's own refusal of its four zero-tail programs beside
  this round's refusals, which the run with round 1's word shows alone.

### 3.8 `outputs/room.txt` (built 06:23 and earlier)

The file holds its command. Round 1's reader built from `TREE_BASE` gave
round 1's delivered bytes (`d48d8fda…28519d79a8`); the prototype's,
built clean in `TREE_PROTO/build/late-room` (53 s), gave 374,120 bytes,
SHA-256 `5244e6c9a9396d848143ea20f40b5e9ffc7a2fa39d9bd19979f7b7a7fbc31382`.
Both stayed in scratch and were deleted. Sizes by `sh-elf-size -A` and
`sh-elf-nm -S` on their ELF files.

## 4. Notes

- **`late_probe.c`** had one stale comment line, from the probe's older
  encoding; it was corrected (now
  `42ef46ef…5b43532`). The binary built from it is the one 3.1 used
  (`8812d039…53eb84`).
- **Not run here:** the switch-off identity of the final prototype; the
  host tests the spec's section 4 names; any test of the stage's wait or
  the front page's new branch beyond their compiled room. The spec's
  section 10 lists them.
- **Deleted at the end** (scratch, outside the repository): the model's
  dumps, the records `dump_records.sh` wrote, the step-0 working files,
  the 426 rows, the stage-check rows and the copies of the outputs.
