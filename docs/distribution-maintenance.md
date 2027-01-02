# Maintaining the full Universal Loader nightly

A full nightly builds its GUI from the selected commit. Its external reader programs are the reviewed binaries in `resources/distribution`. `config/distribution.json` binds each path to its SHA-256 and records the source inputs that last received reader review. The same staged software feeds the SD ZIP and the full update package. Factory themes, music and dump databases come from their tracked source collections.

## RC1 reader provenance

Use the full member hashes in the distribution lock to identify software. The embedded build label alone cannot identify compiler settings, VMU profiles or role-specific builds.

| Shipped role | Origin and identity | Qualification record |
| --- | --- | --- |
| Generic WinCE, `ce-boot.kui` | RC1 selection `91b0540103f0`, SHA-256 `a75e0ce9010708953b707aad5db975bb83f9ee20f5657ddf4fdea8cf014acabd`. 96-slot map, video-memory transfers, 16-block window with two adaptive doublings. Pool and read-ahead disabled. Earlier accepted build `7b216f2e1136` remains the historical comparison. | [Generic reader observations](wince-pool-readahead-test.md) and [route contract](wince-gui-routing.md) |
| Four reference CD-music modules and Armada all-on | `1ba2fa7e7040`. Armada, Worms Armageddon, World Party and Bust-A-Move 4 each have a reference module. Armada all-on also carries a public VMU template. | [CD-music chain](wince-cdda-chain-test.md) |
| World Party and Bust-A-Move kernel variants | Eleven World Party-group modules from `1c71ba3afa17`, including the later Ducati fix at `d7fd810eb837`. Seven Bust-A-Move-group modules from `9e89e778370f`, including the later Virtua Cop 2 JPN fix at `949be40865cf`. The per-kernel records identify their full SHA-256 and image length. | [World Party group](wince-cdda-wwp-group-test.md), [Ducati](wince-cdda-ducati-repeat-test.md), [Bust-A-Move group](wince-cdda-bam4-group-test.md) |
| Native Standard, A1, disc readers, compression and legacy native CD music | Ordinary software package `KUI-Armada-VMU-Off-Fix-07NOV2026-1325-CST-4d893b3.zip`, SHA-256 prefix `a0ff7a4aa3b1d122`. Standard `retail-boot.kui` has build `9e3295bcfaec` and hash prefix `13791d32f34d6597`. The original MDK2 and Toy Story raw/cooked CD-music aliases have byte-identical partners. | [Delivery inventory](evidence/reader-corrections/delivery.json) and [Standard VMU binding](../resources/updater-bindings/installed-standard-9e3295bcfaec.json) |
| Native A2 and standalone MDK2 | A2 `f8807cb16561`, hash prefix `09c1480c6c470166`, from `KUI-Shared-Game-Launch-06NOV2026-2210-UTC-f8807cb.zip` (archive `dc607c3e89ab6bac`). Standalone 128-slot `e5af01888606`, hash prefix `a80bddb8eae8570b`, from `KUI-Test83-MDK2-Omikron-20NOV2026-1109-CST-2cc57af0a920.zip` (archive `aeacc57a471f8337`). The selected member is the standalone reader. Test 84's survey reader remains experimental. | [Regular-games console and host results](cdda-background-test-84.md) |
| Pack discs | `retail-native-pack.kui`, build `e721601c9dd6`, 76,968 bytes, hash prefix `9b82e9a9e1dbe9fb`, from `KUI-Pack-Games-2-01JAN2027-2151-CST-3b35c985ca2e.zip`. `Makefile.native-standalone-pack` gives its bytes. | [Evidence and console run](evidence/pack-new/README.md) |
| Smash stages and helpers | `cc81e63ca4d2`, from `K-UI-Smash-cc81e63ca4d2-SCI-DAMAGED-BLOCK-CANDIDATE.zip` (archive `eb469340a2a6732a`). Four stages go both into the GUI and onto the card. Two distinct 48 KiB VMU helpers remain external. | [Delivered member hashes](evidence/reader-corrections/delivery.json) |
| Loader probe, selected-image probe and tools | Source-built from `d3c8472d8302`. `probe.dat` is the deterministic G3 fixture from `tools/make_loader_probe.py`. | [Loader probe ABI](games-loader-probe.md) and [selected-image probe](games-image-probe.md) |

## CD music readers of regular games

Added on 27 December 2026 by the owner's decision, each the last one delivered for its name and [accepted](accepted-progress.md). Since
1 January 2027 also `sm2`, after [its console round](evidence/cdda-sound-memory-2-build/README.md#the-console-round-1-january-2027), `q3` for Quake III Arena (US), a
pack disc, after [its own](pack-quake3-cdda-spec.md), and `sm3` for NBA Showtime, after [its run](evidence/cdda-nba-showtime-build/README.md#the-console-run-1-january-2027):
38 files, 14,293,128 bytes. The full SHA-256 is in `config/distribution.json`; `tests/test_stage_distribution.py` fails when K-UI names a
reader that the release leaves out. Their launch line reads "K-UI V3.0.0-rc.1", the version they were built with. Rebuilt at RC2's version, the
`us` reader differs from its delivered file in that one digit and the header's checksums, and at RC1's version not at all.

| File | Build | Delivered copy | SHA-256 starts |
|---|---|---|---|
| `retail-native-cdda-b1.kui` | `f4515fbd0d9d` | [cdda-b1-fire-pro](evidence/cdda-b1-fire-pro/retail-native-cdda-b1-f4515fbd0d9d.kui) | `fe2c5021d8531628` |
| `retail-native-cdda-b2.kui` | `ff76b427d4c2` | [cdda-b2-build](evidence/cdda-b2-build/retail-native-cdda-b2-ff76b427d4c2.kui) | `e999d2b1f36ed0d6` |
| `retail-native-cdda-c.kui` | `0c291a75ec0c` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-c-0c291a75ec0c.kui) | `d8909ce6880e7573` |
| `retail-native-cdda-cart.kui` | `39128c094353` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-cart-39128c094353.kui) | `e6f169997bd8ae8a` |
| `retail-native-cdda-df.kui` | `1b6534f3ce23` | [cdda-deep-fighter-build](evidence/cdda-deep-fighter-build/retail-native-cdda-df-1b6534f3ce23.kui) | `3d81b4880182ec6b` |
| `retail-native-cdda-exp.kui` | `8bcc660ce96e` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-exp-8bcc660ce96e.kui) | `578decb029173a3d` |
| `retail-native-cdda-f.kui` | `43846b92db87` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-f-43846b92db87.kui) | `cc630df9a57fab59` |
| `retail-native-cdda-few.kui` | `cd09ed622edc` | [cdda-fisheyes-wild-build](evidence/cdda-fisheyes-wild-build/retail-native-cdda-few-cd09ed622edc.kui) | `8933807842ce8470` |
| `retail-native-cdda-fp.kui` | `9f98ffd68fd3` | [cdda-fire-pro-at-once](evidence/cdda-fire-pro-at-once/retail-native-cdda-fp-9f98ffd68fd3.kui) | `28657971eb42bdd1` |
| `retail-native-cdda-g.kui` | `85afe0144d57` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-g-85afe0144d57.kui) | `5122bb7d6a03a32b` |
| `retail-native-cdda-ggs.kui` | `419e4b7611b9` | [cdda-ggs-timer-build](evidence/cdda-ggs-timer-build/retail-native-cdda-ggs-419e4b7611b9.kui) | `bc4f3a16db7d2d6a` |
| `retail-native-cdda-ggx.kui` | `264290f1b7ce` | [cdda-ggx-clock-build](evidence/cdda-ggx-clock-build/retail-native-cdda-ggx-264290f1b7ce.kui) | `936ba9e4de57184d` |
| `retail-native-cdda-h.kui` | `74331c5ed4bb` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-h-74331c5ed4bb.kui) | `81e975e400b69eed` |
| `retail-native-cdda-i.kui` | `e2ee7a3bd001` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-i-e2ee7a3bd001.kui) | `28247e69965d6da7` |
| `retail-native-cdda-j.kui` | `c8cc4d6aa6c2` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-j-c8cc4d6aa6c2.kui) | `1aef9f9141574196` |
| `retail-native-cdda-l.kui` | `398ae0c8307d` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-l-398ae0c8307d.kui) | `1369aecba8ae8cb8` |
| `retail-native-cdda-m.kui` | `38a776620a43` | [cdda-sg2-room-build](evidence/cdda-sg2-room-build/retail-native-cdda-m-38a776620a43.kui) | `2db512aa8c80112a` |
| `retail-native-cdda-mk.kui` | `dfd2c53fd015` | [cdda-mk-gold-channels](evidence/cdda-mk-gold-channels/retail-native-cdda-mk-dfd2c53fd015.kui) | `c51f7e57fd9645b6` |
| `retail-native-cdda-mke.kui` | `174f6ed7ddbc` | [cdda-mk-gold-europe-build](evidence/cdda-mk-gold-europe-build/retail-native-cdda-mke-174f6ed7ddbc.kui) | `8ebd149cb718c751` |
| `retail-native-cdda-pd202.kui` | `2109d2a0ef78` | [cdda-cleopatra-build](evidence/cdda-cleopatra-build/retail-native-cdda-pd202-2109d2a0ef78.kui) | `6681ed9e9cfd5ac9` |
| `retail-native-cdda-q3.kui` | `e87ba30e1b83` | [pack-quake3-cdda-build](evidence/pack-quake3-cdda-build/retail-native-cdda-q3-e87ba30e1b83.kui) | `e946d585d01f8609` |
| `retail-native-cdda-r.kui` | `1a35e65b2b25` | [cdda-rogue-spear-build](evidence/cdda-rogue-spear-build/retail-native-cdda-r-1a35e65b2b25.kui) | `3b1b9f0d4d4d0104` |
| `retail-native-cdda-rd.kui` | `e4f2d9876aca` | [cdda-b2-build](evidence/cdda-b2-build/retail-native-cdda-rd-e4f2d9876aca.kui) | `72a532495c4704a6` |
| `retail-native-cdda-rows.kui` | `1d2c1d1df3ee` | [cdda-rows-early-shutdown](evidence/cdda-rows-early-shutdown/retail-native-cdda-rows-1d2c1d1df3ee.kui) | `1034bcfe673f7c65` |
| `retail-native-cdda-s.kui` | `5708ddc599b8` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-s-5708ddc599b8.kui) | `2aefc249cc0c2c19` |
| `retail-native-cdda-sdo.kui` | `3e028b33f6ed` | [cdda-speed-devils-online-europe-build](evidence/cdda-speed-devils-online-europe-build/retail-native-cdda-sdo-3e028b33f6ed.kui) | `9135b131930908dd` |
| `retail-native-cdda-sdu.kui` | `46dd1d7d0211` | [cdda-speed-devils-online-us-build](evidence/cdda-speed-devils-online-us-build/retail-native-cdda-sdu-46dd1d7d0211.kui) | `5dd11e5e8f5be2c3` |
| `retail-native-cdda-sm.kui` | `1b8a1fb3dd39` | [cdda-sound-memory-build](evidence/cdda-sound-memory-build/retail-native-cdda-sm-1b8a1fb3dd39.kui) | `74c449c0a39cd861` |
| `retail-native-cdda-sm2.kui` | `9f5c2a7d1a29` | [cdda-sound-memory-2-build](evidence/cdda-sound-memory-2-build/retail-native-cdda-sm2-9f5c2a7d1a29.kui) | `359dd73b2c8fb641` |
| `retail-native-cdda-sm3.kui` | `23d4e4e0b050` | [cdda-nba-showtime-build](evidence/cdda-nba-showtime-build/retail-native-cdda-sm3-23d4e4e0b050.kui) | `eaed787fc1df10cb` |
| `retail-native-cdda-spe.kui` | `d94198d6b3f1` | [cdda-deep-fighter-build](evidence/cdda-deep-fighter-build/retail-native-cdda-spe-d94198d6b3f1.kui) | `7e4dc831fc96df7a` |
| `retail-native-cdda-t.kui` | `2d1c156bc592` | [cdda-shutokou-trial-build](evidence/cdda-shutokou-trial-build/retail-native-cdda-t-2d1c156bc592.kui) | `9d91e1a0b97f874f` |
| `retail-native-cdda-us.kui` | `81bc89e6b7a3` | [cdda-us-twins-build](evidence/cdda-us-twins-build/retail-native-cdda-us-81bc89e6b7a3.kui) | `3e1aabf9fcd2f702` |
| `retail-native-cdda-v.kui` | `c957e13a1490` | [cdda-run-fix](evidence/cdda-run-fix/retail-native-cdda-v-c957e13a1490.kui) | `005f87340c17d1e6` |
| `retail-native-cdda-vr.kui` | `597176e37754` | [cdda-v-rally-build](evidence/cdda-v-rally-build/retail-native-cdda-vr-597176e37754.kui) | `b7d90f4c61ade3da` |
| `retail-native-cdda-w.kui` | `f82e93563063` | [cdda-hidden-start-build](evidence/cdda-hidden-start-build/retail-native-cdda-w-f82e93563063.kui) | `4e539f954d0d4e15` |
| `retail-native-cdda-y.kui` | `091554d03891` | [cdda-yamazaki-build](evidence/cdda-yamazaki-build/retail-native-cdda-y-091554d03891.kui) | `a10b32db87e5e4cc` |
| `retail-native-cdda.kui` | `39945c20773a` | [cdda-late-reread](evidence/cdda-late-reread/retail-native-cdda-39945c20773a.kui) | `3690f71fe1cfa19c` |

## Replay or prepare a WinCE change

**The Windows CE readers shipped since 1 January 2027** are the set in `config/wince-readers.json`, built by `tools/build_wince_set.py`
([record](wince-everyday-set.md)). To build the same bytes again:

```sh
source .deps/kos/environ.sh
python3 tools/build_wince_set.py ../ce-set --build-id d39d3920a6c8
```

A change to one of them is a change to its options there or to the source; then build the whole set again under one commit, so that all
carry one build ID. Resident Evil 2's file is pinned by its own ID and hash. Only `ce-armada-all-on.kui` is not in the set.

The rest of this section is about the 24 readers shipped before. `tools/rebuild_distribution_wince.py` compares with the release pins of the
checkout it runs in, so run it from `01039326` or older.

For an exact reproduction of the 24 installed readers, follow the
[original launch label comparison](evidence/sci2-reader-comparison-2026-12-17/version-replay.md).
These files use the 2.0.0 launch text. The current 3.0.0-rc.1 text adds
16 bytes to every rebuild, so the default equality check below correctly
rejects them. Leave the live version header and release pins intact.

Use the pinned SH-4 toolchain and KallistiOS from the normal console build. With those dependencies installed, the replay runs offline. Commit the proposed source change first. The tool makes a temporary worktree at the selected revision and compares it with the distribution lock and binaries in the checkout where the tool was invoked.

```sh
source .deps/kos/environ.sh
python3 tools/rebuild_distribution_wince.py ../ce-replay
python3 tools/rebuild_distribution_wince.py ../ce-candidates --candidate
python3 tools/rebuild_distribution_wince.py ../vc2-candidate --only ce-cdda-6c09543a5680.kui --candidate
```

The default builds all 24 readers, including the generic reader, from clean objects and requires byte equality. Pass `--revision COMMIT` to test another local commit or repeat `--only FILENAME` to select roles. The group recipes come from the tracked kernel evidence and each family's makefile. Candidate mode first compares at the shipped build identity, then relinks changed readers under the selected source commit's identity. Its new output directory contains modules, individual build logs and `rebuild.json` with the source commit, build labels, old and new hashes, sizes and CRCs. It leaves the shipping inventory in place.

## Promote a reader change

1. Review which reader roles use the changed code, flags, layout or toolchain. Replay the whole WinCE cohort for shared changes. For native or Smash, use the role-specific makefile and release settings recorded with the original delivery. When retaining historical bytes, verify the full shipped hash and explain why the affected change leaves that role's qualified behavior intact. A newly compiled module can differ even with the same embedded build ID.
2. Run the relevant linked-image checks and host tests. For group WinCE changes run `make test-wince-cdda-wwp-group test-wince-cdda-bam4-group`. Check generic map capacity, kernel records, untouched CD music, and the default settings. For native or Smash changes check the launch path, both VMU positions where supported, normalized admission data and any helper's save layout. Distribute clean launch maps and canonical public VMU placeholders. A session-specific Armada `ce-probe.kui` can contain a real card identity and extents.
3. Record the actual console result for a behavior change, including title, image format, option settings and what played, launched, saved or returned. Label any remaining host-only coverage. A later candidate or survey with unresolved audio does not replace a qualified production reader until selected. Keep the old hashes and test conditions in the evidence.
4. Copy the qualified modules into their existing paths under `resources/distribution` and update the affected full member hashes in `config/distribution.json`. Update the matching GUI admission bindings, helper inventory or kernel route records when changing those contracts. Replacing a Smash stage also changes its embedded GUI copy. After the review, record the output of `python3 tools/stage_distribution.py --print-reader-inputs` as `reader_inputs_sha256` and commit these changes together.
5. Run the full release staging and build workflow. Its checks must validate the linked GUI against the same external readers, the update inventory, and the SD archive. Preserve the replay report and route-specific console results alongside the promotion record. The next full nightly can then consume the reviewed source and binaries.
