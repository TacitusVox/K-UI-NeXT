<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: F-1's later kinds, round 1b spec (Vigilante 8 as driver family 3)

The evidence for [cdda-f1-later-round-1b-spec.md](../../cdda-f1-later-round-1b-spec.md).
Host only, 14 December 2026, between 09:10 and 10:55 CST. `run.sh` made
every output but one in a single run, 10:18 to 10:21 CST, on four cores;
`outputs/cache-argument.txt` was made at 10:36 CST. Nothing here was run
on a console, and no reader or K-UI was built for delivery or packaged.

**No game bytes.** The owner's programs were read in place, in the corpus
folder outside the repository: by the compiled tools (the start-up model,
the census, K-UI's route harness, the stage check and the two proof tools,
their paths as arguments) and by `python3 -I` scripts kept in this folder. Nothing here
holds a program's bytes: only ids, addresses, register and word values,
counts, results and SHA-256 digests. The start-up model's memory dumps
and K-UI's record files stayed in the scratch work folder and `run.sh`
deletes them at its end. One part is by design: `proto.patch` holds the
second form's recognition table, 53 fixed instruction words of the SDK
driver's start-up with their offsets, the same kind of table the source
already holds for the first form (`startup_p2_at()`'s `w`, `ordinary`
and `extended`).

Names used below: `R` is the repository; `E` this folder; `G` the corpus's
`games` folder (`B2_CORPUS` is its parent); `W` the scratch work folder,
`OUT` the scratch output folder (both outside the repository and the
corpus). `D` is the diagnosis's folder,
`docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/`.

## 1. Files

| File | SHA-256 | What it is |
|---|---|---|
| `run.sh` | `35401d6c47c2f0310254d5cd7a11710bda48dbf7299170bb178dbbf16466ff4e` | Every command behind the outputs but one (section 3), in order |
| `proto.patch` | `ce8d49aaa27abc91f392034baeadfd6b5b5241058364108e1603e0b3f10fd963` | The prototype: 5 files against round 1's source (`e3690f64`) |
| `route_run.sh` | `65d79cf7487977a6c0aefd1939b19611b37bacd5f2ec73456e929f4a14421192` | K-UI's launch check over the 426 (or named programs): round 1's zero-tail route harness built in a given tree with extra switches, run with a given module's word; `SDP=1` adds the SDK proof record to the builder fixture's reader module; `DEBUG=1` prints each record built; `DUMP=` writes each READY record |
| `make_route_debug.py` | `acd7ff08f63aaf0be8f5100742212d18d01b184b31ec5e137f4a225a1719a626` | For `DEBUG=1`: the harness's builder also prints each record's families, calls and flags |
| `stage_f2.sh` | `e3d34263ee6e694a311ac4cbf0e293484e5e102474c5c2d4849c0b6d0eadc1f4` | K-UI's records of the 426 through round 1's `stage_check.c`, built as round 1's stage and as the prototype stage; named programs also with their stacks |
| `cmp_rows.py` | `072c9d5b0cf47fc9f57bb9ccbda7772bf44eeabcaa976eb4c539df259fac8a87` | Two route-row files compared, program by program |
| `cmp_drivers.py` | `72762d681ceae5f6f60217e0a0e5035763245cd918a5f2ae45aad5746888e7d5` | Two driver censuses compared, program by program |
| `p2join.py` | `fc561d6a88bce99d943c5cc800919bb28eaa90369bce6b255d768d50b07f884e` | The diagnosis's P2-store programs joined with the censuses and the route rows |
| `head_entries.py` | `de9da874f0692beb8c411a413f717297132f020076d9bdb5728bd6b32c2fc5de` | What the second form's entry rule finds in a program, with each halfword's source |
| `form2_pool.py` | `538187b5e4ca15fe9c1203932d1bf3d482f4c0e88b71c5c906e0dfa7ef729712` | The second form's pool in closed form from the end cell's word |
| `form2_words.py` | `fc5c9899ee24b9fb0af1835945edee0842917e695c6adc5e218caca7a0161f02` | A start-up head's words, on the screen only (its output holds instruction words and is never kept); the source of the prototype's word table |
| `lock_anchor_ccr.py` | `286f50923170570e131e28d6e69fd8d91d81a2a92923bd272fefb3bfcaf60a6e` | Each lock-store anchor and the cache set-up's argument after it |
| `dumpwords.py` | `174268f8254ab110e33c0fbec7541c1a3a80a2c03a4bd21ab6d7b2646ef5318c` | Words of a model dump, by address |
| `terms.c` | `988880eb575e9f16d159debefb2a8a408ba77f0afe258863bd26192d8b00032d` | Every term of the worker's first-submission proof on a model dump, one by one |
| `room_delta.py` | `7492d30c755e8b9ce4850cacb6c5a110780e734965e864195a239b7407babc1a` | Two objects' section sizes and their difference |
| `outputs/census.txt` | `3de25956d7e1d2508b3cab3f765944a9a4ceee1ffe00c1d636740c6cc77d339c` | 3.2: the driver census today and with the switch; the three programs that differ |
| `outputs/drivers426-proto.jsonl` | `e38b6017742b4b62a908f11eec9a6971dcf19ff5067dea29097002f7dabd4337` | The census with the switch, one line per program (today's equals `D/outputs/drivers426.jsonl`) |
| `outputs/head-entries.txt` | `e48590b8fcbc895b2fb2688b64881204efbaac8852965c1a7fe1ea8505179b42` | 3.2: the entry rule on 1398, 1399, 1400 |
| `outputs/form2-pool.txt` | `59f39389a34e52fa34c26aa2ce4521c5c56d3f74d0ba3ac221c3dab5df70bbc7` | 3.3: the closed-form pools |
| `outputs/route426-base-sdp.jsonl` | `5a046687286f802bbbb84178be8d2aacd27ed09713e3278cea343f239f959a4c` | K-UI's launch check over the 426: round 1's K-UI, word `0xFC0003FF`, with the SDK proof record |
| `outputs/route426-proto-bit23.jsonl` | `f46052a3d30b018f1c3bec24c76e05aee218660ab2a5c29bd1978f8d4c54c6a3` | The same: the prototype K-UI, word `0xFC8003FF` |
| `outputs/route426-runs.txt` | `b3f1644cc3a221f91e00020c8815a31cebc29e421c9ecc33f154c8c4e91b5d07` | The eight route runs' digests and logs (tree, module, switches) |
| `outputs/compare-harness-sdp.txt` | `2a7174fca7e64fbd93fda87e9abbc266d7d5f302cb1a16cfec3830fb87546680` | 3.8: round 1's harness as it was, against the module with the SDK proof record (MDK2 ×2) |
| `outputs/compare-proto-bit23.txt` | `29180c5520d8c9cfcf33d57a40767c2cf9e41bf8e2591e8c5c3313efb53ddf8d` | Section 2, check 4: the prototype with bit 23 |
| `outputs/compare-proto-round1-word.txt` | `6f7d1714252dde1e26bc299b83a6baef5d2b4dfa70dfc4a99247df756f9fdbbd` | 3.5, check 4: the prototype with round 1's word |
| `outputs/compare-proto-withdrawn-bit23.txt` | `3c7fc1efb9f2b2dde88069787b781cca52355a213bcfb7dd9e02ac11cdb56595` | 3.5, check 4: the withdraw value 0 with bit 23 |
| `outputs/compare-base-kui-bit23.txt` | `e6ecd0da0b5a1b9fe5eaaaaa2d1edd3e545e1a107bc41ce6251d6f15aca10d27` | Check 4: round 1's K-UI with bit 23 |
| `outputs/compare-proto-switch-off.txt` | `96e2a9467182e9078a7e04f002f08b7066f0fb31df8e3e9138e674674ce8186a` | Check 2: the prototype tree with the switch off |
| `outputs/mdk2-builder.jsonl` | `fd11383705f6838077846aabb7430662d2fab69946e45851fc9507df78aec705` | 3.8: the records K-UI builds for MDK2 PAL and US |
| `outputs/p2join.txt` | `c085b02c947f3f7c1e6837e85bde7677cba4302c8e6936d10dfabdca392840de` | 3.10: the 42 family 2 programs with a P2 store |
| `outputs/stage426-proto-records.txt` | `580b56af5a539a5e0c29df604b1a882486ddd6a5d18efcc49258bcb04bf256eb` | 3.6, check 8: the prototype K-UI's 188 records through both stages; the two named with their stacks |
| `outputs/stage426-proto-records.jsonl` | `c1463e0e77029c1d91ee708a7aee1c11c1c3f26864c02501336dcbbe10dc9462` | The same, one line per record |
| `outputs/stage426-base-records.txt` | `141c4a9a7a8721bfc3da8087333daa1fa0a69b35133f1bf06033f536b69ef981` | 3.6: round 1's K-UI's 188 records through both stages |
| `outputs/records.txt` | `4ac7ccb7a9e6586c29bc3a0f71e0ddbdf89fb23b82babc7010e2ebeada2aca71` | 3.4: the prototype's records of 1399 and 1400 (wire digests and rows) |
| `outputs/model-1399-init.json`, `.err` | `578f10445b4441acf1b261f42232c34cd378e20af8a1d5a418233f89bb37dd85`, `e8e23d057e12f9791c6cb4f2a4ff7433a47df95c50b7f8f3b732150e688a9bbd` | 3.7: the model to the driver initializer's entry (1399) |
| `outputs/model-1399-maple.json`, `.err` | `4784dcd5db994430a0eb50f4970127fce06afdeca43ab9c4893447d36470f68a`, `effc67b6a9134e99f186dadf4ac06900d141c4003e5a53196e2e8c0f96944570` | 3.7: the model to the Maple initializer's return (1399) |
| `outputs/model-1400-init.json`, `.err` | `b394b5bf77ea17f82c86920cf033c673f10b9e0bb9fa73bec9927dfa34caa4da`, `6be448089821f62f877499b8cfceb334d9250147a7cf871ef605cb52cbb58ada` | The same (1400) |
| `outputs/model-1400-maple.json`, `.err` | `099bc7fc65376642bc1cf2baecda2693aff922c6c5bf6a9725bfc7ff103b6093`, `9ff8807de0fa054334a02bcb8b8c834beec03b4859a0695b54e4051a3ea19eb1` | The same (1400) |
| `outputs/lock-1399-maple.json` | `27ec066c65b6a777425a3fe2e7cf392fdf6d4e7c9e7cc19d3b9e269c67c294e6` | 3.7: the worker's proof (the diagnosis's `lockcheck.c`) with the family 3 record (1399) |
| `outputs/lock-1400-maple.json` | `a8bb0c762197343cd1cd321deb493ff09eda8913efb32f1f9c4b5b1daf5cdf79` | The same (1400) |
| `outputs/terms-1399.txt` | `1956e33bdff594a020defcc24eeec6535da4efa3fe97c2df9e5ed6f51f92f090` | 3.7: every term (1399) |
| `outputs/terms-1400.txt` | `6bd9fe4d2390e4886d9c4898eef50e930683af2a948a8c8d3b621f443e3bc773` | The same (1400) |
| `outputs/gate-entry.txt` | `3c0d81d45f79854ed31cdf154c5479dbf1b05a70a54f9ff411b6ed728fab0e47` | 3.7: the gate's words at the driver initializer's entry |
| `outputs/cache-argument.txt` | `843c833df99eaa4c1437f7dc4629b204eba07499f4e944e41b0a34318231b499` | 3.1, 3.8: the cache set-up's argument in Vigilante 8 and Star Wars Demolition |
| `outputs/room-delta.txt` | `f9ef63297201c4f2f0172b6dbe288fd2be257ec2c3051023ea684b448e469c06` | 3.13: the two shared objects' growth, for the stage and for K-UI |
| `outputs/reader-records.txt` | `563dcc4ade6de007099b0f20a2d6c250e34f42772d09ef991e4682c7c59aa82e` | 3.8: the published word and the SDK proof record in the readers and the copies |
| `outputs/inputs.txt` | `5c6cf089312c6268aab703a0d747649e626e1cb8f7ba38fda7cc31633bc25952` | Section 2, as `run.sh` recorded it |

## 2. Inputs

### 2.1 The owner's programs (read in place, never copied here)

Each is `$G/<folder>/1ST_READ.BIN`, with its `IP.BIN` beside it.

| Number | Folder | Bytes | CRC-32 | SHA-256 |
|---|---|---|---|---|
| 1398 | `1398-T36501M-VIGILANTE8-SECOND-BATTLE` | 3,556,324 | `6F076661` | `3a255b477b78bbd5e329bf00f2f7c8482e69e4352637f6e5674b5ab8ef33e399` |
| 1399 | `1399-T13002D-VIGILANTE-8-SECOND-OFFENSE` | 3,531,172 | `8B124A00` | `bf1c70dd574beb682a45926b5fee26fd224a1145f39b4c797c01018358b42362` |
| 1400 | `1400-T13002N-VIGILANTE-8-SECOND-OFFENSE` | 3,530,372 | `4553A3B1` | `06f5a6fcdc9f8e0ef486a1ce1df7fcf61f5a756dbef7248139291ae520e3d3e7` |
| 681 | `681-T12501D-50-MDK2` | 751,572 | `E1852F48` | `037ad342e4a3a169679f9212407f53b0c1ae76e0d9303b5efce6541fc6a47bc0` |
| 682 | `682-T12502N-MDK2` | 750,804 | `682D90E3` | `ac5826c9a371de04207748e60e49e0a3c13a39468902f89d8c1c82e1f544bb48` |
| 1232 | `1232-T13010D-05-STAR-WARS-DEMOLITION` | 3,812,260 | `ED2B99ED` | `bea8797033725629a4a65eb92c5d9364130f36cd0d03f5dee97e03195829a6a3` |
| 1233 | `1233-T23003N-STAR-WARS-DEMOLITION` | 3,813,220 | `9252350F` | `5a2e46e7b4c0937837923552592319b00f06cf49e433a7da97e24327efbace0f` |
| 780 | `780-T-9706D-50-NBA-SHOWTIME-NBA-ON-NBC` | 3,175,076 | `26543994` | `80261f3bb758cef39913be45f1e24bfb991f5770b059aab6fd05abad88045c9d` |

Their `IP.BIN` (each 32,768 bytes; the model read 1399's and 1400's):

| Number | SHA-256 |
|---|---|
| 1398 | `5e5117046eaf92a2a6982ca72aa49a1afbc24651c972b4411e036418b7b71073` |
| 1399 | `614d7d1411a1538bba6a0e294ccde417f484ead3e581301b438bfaf3c9036d94` |
| 1400 | `4ee653f853986bcaa0c21606e92e51c6cb3ce36f862a3d691e80c035b61390a8` |
| 681 | `b184fbdca5edaeeaf87463699059c4bdec0f8f8115368158ce3d7d56bc35830f` |
| 682 | `4464b5bb4fb168de7b5ea0f197699c6253027a85ec0be0a4dbf9a2790d644acf` |
| 1232 | `5c6200a68abb18006639d62b6d0e928a7053ada2b3d62cfd2c99b973534dfc6e` |
| 1233 | `44a0dfdf44d9356a9b50bbad089a9d985ea3850f9dfe49073d2fb9869555e5a9` |
| 780 | `2c3c277628788dbdb4c238e2097a0974cf68f262b497a5fd374a9a048600ede3` |

- The census, the route harness and the stage check read all 426 of the
  corpus's programs, listed by the B2 study's `corpus.py` from the
  corpus's `library.json` (SHA-256
  `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb`), as
  every round since the B2 study.
- The model ran on 1399 and 1400; `head_entries.py` and `form2_pool.py` on
  1398, 1399 and 1400; `lock_anchor_ccr.py` on 1399, 1400, 1232 and 1233;
  `form2_words.py` (on the screen) on 1398, 1399 and 1400.

### 2.2 Source trees

- **tree:** `git archive e3690f64 src include tests` (commit
  `e3690f642191618e44dfda0291273c7411ae6801`, tree
  `f4a49828b2e0f174700a48b6d81b58ac6fb5e668`): round 1's delivered source.
  This study's branch head, `faa610f5`, has the same `src/`, `include/`,
  `tests/` and Makefiles.
- **proto:** that tree with `proto.patch` (`patch -p1`). Checked: a fresh
  archive patched equals the prototype the study ran.

### 2.3 Modules

- `docs/evidence/cdda-f1-later-round-1/retail-native-cdda-005d600b1889.kui`
  (SHA-256 `d48d8fda3af5d052c8fe64bc5aa70a2a02bc2fb0ba7a3f0dbf664b28519d79a8`):
  round 1's reader, read for its records only.
- `docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui`
  (SHA-256 `9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1`):
  the accepted reader. Round 3's `module_bits.py` makes two host-only
  copies in `$W/mod`, as the earlier rounds' harness did:
  - `module-fc.kui` (`bd264550d05ff7ef3aa2d8794649225fb052a21408827211008edba8a1d6af34`):
    the word `0xFC0003FF` (round 1's);
  - `module-fc8.kui` (`0968daab732c2563c635ef8785f203342d36305dbb913fe5388c1a323150ed88`):
    the word `0xFC8003FF` (with bit 23).
  K-UI's harness reads only a module's word and lease.

### 2.4 Evidence of other rounds, reused unchanged

| File | SHA-256 | Used for |
|---|---|---|
| `docs/evidence/cdda-f1-later-round-3-spec/module_bits.py` | `8a11bb80c38487465c1e889424ca1114cdc60929ff4f6d214d661ee2ac6d44db` | The module copies |
| `docs/evidence/cdda-f1-later-round-1-spec/make_route426zt.py` | `82d832b611d6eb2be971418b2e13f2d778c2d64023fe6cfe9f84fab6baf86c11` | The route harness (`route_run.sh`) |
| `docs/evidence/cdda-early-sdk-pd107-round-3/route426.c` | `548c672d15f50ae6a1a5927545a4ee89b86e41ffc3529c43887e920ee3120a1b` | The same |
| `docs/evidence/cdda-f1-later-round-1-spec/stage_check.c` | `ab1668a32617f90d81c74a54b416c093388167c8fc7e5f46438421d345b199d5` | The stage check (`stage_f2.sh`) |
| `docs/evidence/cdda-b2-study-2026-12-05/corpus.py` | `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d` | The 426's ids and paths |
| `docs/evidence/cdda-f1-later-round-1-step0/stage_defs_host.txt` | `07590635809a10e493e0deec483760df587f005e6c66094ea6e84f40e0110065` | The CD music reader's stage defines |
| `docs/evidence/cdda-groups-b-d-after-e1/stub.c` | `d0f3278fbbf2740f7d963c6fd90b333923d98c49ce0109c0deb3b13508fa72e6` | The host stub for the census and the proof tools |
| `D/lockcheck.c` | `26ee30b13a2e24d15d2348a324ff83076f546107929308ad40fadea90e2eed61` | The worker's first-submission proof |
| `D/drivers426.c` | `93c9d96441af6e3699523d0095cf790a3a7365e6b158519a25adeab949a3514b` | The driver census |
| `D/outputs/normalizers.jsonl` | `bb46277e4a7a2ff864d269dae9e699840407b8d95a12e5ae233a4c09a4466f63` | The P2-store programs (`p2join.py`) |
| `D/outputs/startform.jsonl` | `2605ee3d71528e5f9c0f50e255a0e7ecc0567f661a33ee1e4a013c67744901b4` | Their forms |
| `D/outputs/drivers426.jsonl` | `b94b4274f84880e34367c46be00082a142421135ef9b3d1003f70cce090007f7` | Today's census, compared |

### 2.5 The start-up model and the compilers

- **The model:** round 1's, generated as step 0 and the diagnosis did,
  from these (all under `docs/evidence/`):

  | File | SHA-256 |
  |---|---|
  | `cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py` | `a6df20c2f936f19a94ca8ffb14d671c6d69f81e9088cc73cba6b87f6143f1e2c` |
  | `cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py` | `0c8d5f55685d38eb4aab58aabf79b2de5b65186023f47be8c921cff1f04892db` |
  | `cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py` | `a398f8a922b98b00cc7dd4d3fb0f8eb01e3855cf2c758257d8b7cf4e2116eb9b` |
  | `cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py` | `f1cf396e236999523ce343afe373cbc1526430217d4d0d677537d9fc53446df2` |
  | `cdda-f1-study-2026-12-11/emu.c` | `fe0915ad831b8547b329de869b80e8ecb57052a40685f32ac7760d544574f59c` |

  The generated `emu_r3s.c` is checked against
  `8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63`
  before it is compiled. The hardware words are the diagnosis's (`run.sh`,
  `HW=`).
- **Host compiler:** `cc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`; Python
  3.13.18.
- **The room objects:** the repository's `sh-elf-gcc (GCC) 15.2.0`
  (`$R/.deps/sh-elf/bin`), with the flags in `outputs/room-delta.txt`.

## 3. Outputs and their commands

Every output but `outputs/cache-argument.txt` comes from one run:

    B2_CORPUS=<corpus> bash docs/evidence/cdda-f1-later-round-1b-spec/run.sh <W> <OUT>

with `<W>` and `<OUT>` empty scratch folders outside the repository and
the corpus. Its outputs were then copied here unchanged. The sections of
`run.sh`:

| `run.sh` section | Outputs | What it runs |
|---|---|---|
| 1 | (the trees) | `git archive e3690f64`, then `proto.patch` |
| 2 | (the module copies) | `module_bits.py` with `04000000` and `04800000` |
| 3 | `route426-base-sdp.jsonl`, `route426-proto-bit23.jsonl`, `route426-runs.txt`, `mdk2-builder.jsonl`, the six `compare-*.txt` | `route_run.sh` eight times: base-fc (no SDK proof record), base-fc-sdp, proto-fc8-sdp, proto-fc-sdp, proto-withdrawn-fc8-sdp (`KUI_NATIVE_EARLY_P2_FORM2` without `_ALLOWED`), base-fc8-sdp, proto-off-fc-sdp, and base-fc-sdp for 681 and 682 with `DEBUG=1`; then `cmp_rows.py` |
| 4 | `census.txt`, `drivers426-proto.jsonl` | `D/drivers426.c` built in each tree (the prototype with the switch), over the 426; `cmp` with `D/outputs/drivers426.jsonl`; `cmp_drivers.py` |
| 5 | `p2join.txt` | `p2join.py` on the diagnosis's scans, both censuses and both route runs |
| 6 | `head-entries.txt`, `form2-pool.txt` | `head_entries.py` at each head; `form2_pool.py` at each end cell |
| 7 | `stage426-proto-records.txt` and `.jsonl`, `stage426-base-records.txt` | `stage_f2.sh` with round 1's stage end `8CED6728` and the named stacks `8CFFFF8C` (1399) and `8CFFFF90` (1400): the prototype K-UI's records (word `0xFC8003FF`), and round 1's K-UI's |
| 8 | `records.txt` | `route_run.sh` with `DUMP=` for 1399 and 1400 (the prototype, word `0xFC8003FF`) |
| 9 | `model-*.json`, `model-*.err`, `lock-*-maple.json`, `terms-*.txt`, `gate-entry.txt` | The model to `8C03BB9C` and to `8C05BAF6` (1.5 billion steps at most), the lock cell and byte watched, a dump at each; `D/lockcheck.c` and `terms.c` built in the prototype tree with the stage defines and the switch, on the Maple return's dump with the record and the lease payload (`8C34E1E0`, `8C34DEC0`); `dumpwords.py` on the entry's dump |
| 10 | `room-delta.txt` | `vmu_native_discovery.c` and `vmu_native_resolution_cache.c` compiled from the prototype tree with the switch off and on, with the stage's flags and defines and with K-UI's; `room_delta.py` |
| 11 | `reader-records.txt` | `od` at file 0x190 (the word) and 0x230 (the SDK proof record) |
| 12 | `inputs.txt` | `sha256sum` of the inputs |
| 13 | (none) | Deletes the dumps and the record files |

`outputs/cache-argument.txt` (10:36 CST):

    for d in 1399-T13002D-VIGILANTE-8-SECOND-OFFENSE 1400-T13002N-VIGILANTE-8-SECOND-OFFENSE \
        1232-T13010D-05-STAR-WARS-DEMOLITION 1233-T23003N-STAR-WARS-DEMOLITION; do
      echo "== $d"; python3 -I "$E/lock_anchor_ccr.py" "$G/$d/1ST_READ.BIN"
    done > "$E/outputs/cache-argument.txt"

That the routine after the anchor writes CCR (`8C032654` in Vigilante 8,
called through P2) was read by hand on the screen and is not kept.

The spec's section 1 dry run on round 2's tree (10:52 CST, no program
read, nothing kept):

    git archive 4fc9c955 src include tests | tar -x -C <empty folder>
    patch --dry-run -p1 -d <that folder> < docs/evidence/cdda-f1-later-round-1b-spec/proto.patch

It reports hunk 2 of `include/kui/native_exit_rule_capability.h` failed
and the other four files clean.

## 4. Notes

- **The harness's reader and the SDK proof record.** Round 1's harness and
  the diagnosis ran K-UI's builder with the test fixture's reader module,
  which has no SDK proof record (KUISDP01). Both CD music readers read
  here have one, round 1's and the accepted one
  (`outputs/reader-records.txt`). Without it, MDK2's kind-5 records read
  READER_TOO_OLD in the harness only (`outputs/compare-harness-sdp.txt`):
  READY 186 there, 188 with it.
  Every comparison in the spec is made with it (`SDP=1`). The run without
  it (base-fc) gives `690b3c3d89d6062ceb8bc5e7071663abe4feab838385356f9bee2c1b73c47de5`,
  equal to round 1's `cdda-f1-later-round-1-spec/outputs/route426-proto-bit26.jsonl`.
- **The stage end.** The stage check ran at round 1's stage end for both
  stages. The prototype stage was not linked, so its own end is not known
  (the spec's check 8 runs both ends).
- **The model has no cache.** The P1 and P2 views in `gate-entry.txt` read
  one RAM word.
- **Not kept:** the model's dumps, K-UI's record files, `form2_words.py`'s
  output, the routine read by hand. The scratch work folder was deleted
  at the end of the study.
