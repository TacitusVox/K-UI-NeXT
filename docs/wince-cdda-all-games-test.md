<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music: 49 readers, the regular loader and a K-UI in one test (24 Dec 2026)

**Status: delivered for the console, not run.** The readers and the regular loader
are built from `0119c52c0d89`, the K-UI from `bfebfd03014a`. Everything is host
checked only. On a console, this reader design has played Star Trek: Armada and
Worms World Party without a gap (build `42158ee6183e`).

`KUI-WinCE-CD-Music-All-24DEC2026-2127-CST-0119c52c0d89.zip`
(SHA-256 `c87ab31018b36f9736aa560b58d090eedef54673ed860f43be0b044eb7709f87`) in the project files. It replaces
`KUI-WinCE-CD-Music-42-Games-24DEC2026-2012-CST-4273cae13c8c.zip` (SHA-256
`d81702f0e374e5d5ae3151fadd0def22fde97aea3ef05833349fb43f3ae49ce0`) of the same
evening, and the seven-game ZIP of build `42158ee6183e`.

## What is in it

1. **Two console faults, fixed.**
   - Greatest Arcade Hits 2 stopped at its first picture with CD music On and
     Off: an ordinary disc read into video memory
     ([record](wince-vram-stream.md)). Fixed in the regular loader and in every
     music module.
   - Sega Rally 2 had music and no other sound with CD music On: the game's
     sound restart could not happen while the player held DirectSound
     ([record](wince-sound-restart.md)). Fixed in its own module, and in the
     Japanese one.
2. **CD music for 27 kernels that are not in the accepted set.** Their records:
   [sound builds](wince-cdda-wwp-sound-builds-test.md),
   [RAM ends](wince-cdda-wwp-ram-end-test.md),
   [Worms Armageddon's group](wince-cdda-worms-group-test.md) (with Sega Rally 2),
   [Armada's group](wince-cdda-armada-group-test.md),
   [four US games](wince-cdda-four-us-games-test.md) (with Nightmare Creatures II),
   [games without DirectSound](wince-cdda-manatee.md) (Super Runabout, Resident
   Evil 2, Biohazard 2, Undercover, Hundred Swords).
3. **The 22 accepted CD music modules, rebuilt on the new reader.** The accepted
   files are in the ZIP's `IF-NEEDED/`, with the accepted `ce-boot.kui`.
4. **The regular loader on SCI3** ([record](wince-loader-sci3.md)), checked on the
   way of all 84 discs at hand ([audit](wince-boot-audit.md)).
5. **Three discs' bootstrap 2, repaired** (`6cf1ee1`): Get!! Colonies, Hello
   Kitty: Magical Block and Hello Kitty no Waku Waku Cookies use the top of the
   music pool as scratch, as Virtua Cop 2 does
   ([record](wince-cdda-armada-group-test.md#its-bootstrap-2-writes-into-the-stream-pool)).
   The accepted modules of the first two have no repair and should stop with CD
   music On.
6. **K-UI `bfebfd03014a`** ([record](wince-main-merge-2026-12-25.md)): K-UI
   `805766aa1783` and the 96-slot map that Nightmare Creatures II's module asks
   for. The two reader files that the regular games' line added that evening
   (`retail-native-cdda-b1.kui`, `retail-native-cdda-y.kui`) are in the ZIP
   unchanged.

**No CD audio to play.** Eight modules belong to games whose programs send no play
request ([reading](evidence/wince-cd-audio-requests-2026-12-25.md)). Five are in the
accepted set and stay in the ZIP: Atari Anniversary Edition, Hoyle Casino,
StarLancer, Who Wants to Beat Up a Millionaire and Marionette Company 2. The three
others were in the replaced ZIP and are left out: Urban Chaos, Tomb Raider
Chronicles and Miss Moonlight. So are the new records of Princess Maker Collection,
Evangelion Type C and Type E and Nekoronde.

## Modules

| Module | Game | Bytes | Payload CRC | SHA-256 |
|---|---|---:|---|---|
| `ce-boot.kui` | every Windows CE game with CD music Off | 84,336 | `A67FE2D2` | `a7cff93246e803ace357f6ce42b708d9e12b16666bc1c594c2444d4e8c7d7491` |
| `ce-cdda-1e092410c41e.kui` | Midway's Greatest Arcade Hits 2 (US) | 137,716 | `FD1DC0CC` | `cec2c0d7fb327c0275aba58951cb7017a195354ff53238969d5e68cabc0caed0` |
| `ce-cdda-018e747e54e5.kui` | Sega Rally 2 (US) | 139,348 | `120334A5` | `cf9a6bba89d05bd969a66755f5e5e3b62f6f20c00793c179fc32314a9e93de2d` |
| `ce-cdda-b4bb0c6a5ca3.kui` | Super Runabout (US), San Francisco Ed. (JPN) | 133,080 | `B64A72E1` | `f0968dc5f287267e6d01bb8a0a7f4af3651502bd66b9034764ae362009454b93` |
| `ce-cdda-5908b5d30c5f.kui` | Nightmare Creatures II (US) | 137,748 | `6684F2BB` | `2cd3733176e0aa9286feb99d7080b76dee8eda106087648360cb488bb3c103ee` |
| `ce-cdda-65807058c3fb.kui` | Resident Evil 2 (US) | 133,080 | `10440854` | `db20f21885f90bb9e1b0502311863c35f42c2ebac40f23f71faf689464997b6d` |
| `ce-cdda-46d1ef5e8559.kui` | Q*bert (US) | 137,732 | `2F403030` | `d931ca99228f7d0162866107121692b6cc687c05f2000eb5712651026d556b75` |
| `ce-cdda-70202952058f.kui` | NFL Quarterback Club 2001 (US) | 137,716 | `163FAEB3` | `93d6c78e91b151b86b3e1c56f2103b96321c123637f653ef9a7b8505768af9b1` |
| `ce-cdda-c625a8811ab2.kui` | Spirit of Speed 1937 (US) | 137,716 | `04C9D20C` | `2f5da091c045a0f2b7c63786e77d8c20669aabe1ebaf1ee4a2f05ff11163fe00` |
| `ce-cdda-0fe894cfd697.kui` | KISS Psycho Circus (US) | 137,708 | `627FFED9` | `22ed04d7cd43cd3c95126edb61d87db2725c1cd17e3ee58fcf2d6e2eeb71e954` |
| `ce-cdda-3bc1b35610c9.kui` | NFL Quarterback Club 2000 (US) | 138,036 | `F9A6A6EF` | `4bb4bd912b029f72f5d65fdeff9dc2ba6eda64b78c00524fc9983ea8ee625789` |
| `ce-cdda-e6f4e1b3830e.kui` | Bang! Gunship Elite (US) | 137,716 | `F5DC9D52` | `3ed89b7b2bb885ab79310ff8156c14e3a0a1837e817f3a16b6fcc6a31ff0bf01` |
| `ce-cdda-b68a732a30ce.kui` | Sno-Cross Championship Racing (US) | 137,716 | `0FA06157` | `daf3f7a484859952b4ad6acbcb81db6bcc0e77faed76d528f038b7ea1ada0c76` |
| `ce-cdda-f9fc0db1cda9.kui` | Rainbow Six (US) | 137,732 | `8CCE9B98` | `7dcca73223cb8cb73696528cd8ebd2907d6c22c32c42c03fe4418019f9e5cb69` |
| `ce-cdda-26fd1b380981.kui` | Sega Rally 2 (JPN) | 139,444 | `3B671946` | `0e83dcb5664af387153852af029ab37ec26bd30fc26252898367d228c0ce1405` |
| `ce-cdda-c5424ab1c12c.kui` | Super Runabout (JPN) | 133,080 | `14F7E357` | `82cdb9704dd3d4f89944a45d1c2e5cbc4cae0cadabe3f31ef84274cae40677cb` |
| `ce-cdda-27f83ff9c9cf.kui` | Biohazard 2 (JPN) | 133,080 | `AC0BBCBD` | `a9539a36066f123c01a60230045fae2e537cd8112a5cb8485e50be3c08d7a5c3` |
| `ce-cdda-de8965255018.kui` | Undercover A.D. 2025 Kei (JPN) | 133,080 | `EA2B92F7` | `6492d9aec68bdc80baa06e82b8c2b51b1bfe8bdff8e0814980647085cc438977` |
| `ce-cdda-b15c6fac7ad8.kui` | Hundred Swords (JPN, HDR-0124) | 133,556 | `7FE48416` | `2ea41ce5a365c59b27a90225ed9c9027717ab517f5dcef253c26a4ed5ec0430a` |
| `ce-cdda-7a97c174199d.kui` | Hundred Swords (JPN, HDR-0127) | 133,556 | `9D29494D` | `4c9bd45799d5a63ef988ef2613167d7e8975d311b99fd0ee583c956fe1c74416` |
| `ce-cdda-76f0d197dc6b.kui` | Hello Kitty Waku Waku Cookies (JPN) | 138,064 | `77FA97E9` | `4994fafc7aafdb4a394cf6381d5ad0a2bb29af9ad132f98cc644d63fa165d366` |
| `ce-cdda-e10fc4a68442.kui` | Hello Kitty Lovely Fruit Park (JPN) | 137,456 | `373F64AC` | `4fa5eddf51159dc6a22e4ca837178265efaa037b456cb3600e5b7dfaf0927c22` |
| `ce-cdda-f567fb8938cc.kui` | Kitahei Gold (JPN) | 138,036 | `9AD7BEB2` | `6fd845aad6992d72f1c58f76e4a68418234ce8a7c4be27611fdcd48e7d33b6f6` |
| `ce-cdda-a77326593383.kui` | Eisei Meijin III (JPN) | 138,004 | `7F92D754` | `bb494e84c8cd0f7f15650fefad03a077787151ae144ba3e7bb110c2dafadf2bf` |
| `ce-cdda-45ffe778a6d0.kui` | Super Producers (JPN) | 138,004 | `D92530AB` | `4f4e14742e618db161c2b32ebd7271a09055fd507dbc8068d8b69c78259b4369` |
| `ce-cdda-562da08daac5.kui` | Space Griffon VF-9 (JPN) | 138,036 | `B381124B` | `4ae109df206f81571d79cb4caa8cbc86f40edb0cfdb28b958b6564a9568981b4` |
| `ce-cdda-6f6a72907071.kui` | Net de Para (JPN) | 137,716 | `0BAA8363` | `db0c30398d66f20c7aaca51bb8891c978b9f917e488824953b6e4ee591b34fb8` |
| `ce-cdda-984f72230b9a.kui` | Yukigatari (JPN) | 137,716 | `C6D45D9F` | `0afbd8b7399355017a96dd397b7d65f3d80106528818388ff3d14e49e2bb638e` |
| `ce-cdda-wwp.kui` | Worms World Party (US) | 137,716 | `549C1A56` | `025fc7781036cf8e8422a1bfeb39283707144c0feb367257c45e04f6439a84a0` |
| `ce-cdda-armada.kui` | Star Trek: Armada (US) | 137,124 | `8F939C6D` | `70caac6e4919fd1d703df4f5750a31039771e2f36721cbd0819a5bb2571745ae` |
| `ce-cdda-worms.kui` | Worms Armageddon (US, PAL) | 138,036 | `2D8342AA` | `69b59c235b304d141543fc42ee83edebd7034044d45fc26ef2b710386d2dae7f` |
| `ce-cdda-bam4.kui` | Bust-A-Move 4 (US, PAL) | 137,108 | `FCBE4608` | `cd14b649eb53d4ca62c681c8fdd71e1fc8fbfeea1507601526fbc98c27caf0dc` |
| `ce-cdda-76e49e9f4cb7.kui` | 4x4 Evolution (US) | 137,716 | `3E752527` | `0ebffb10e9de1eab2561690e81dd2a881db20dfbbcd78d18466243f0cd587589` |
| `ce-cdda-25e68cedcd08.kui` | Caesars Palace 2000 (US) | 137,108 | `FD137A1A` | `403124f61f5e35c39e6d30b7fa73fff90ba4a84d8352b772f8e4d326e3545489` |
| `ce-cdda-ae7b13b52064.kui` | Caesars Palace 2000 (PAL) | 137,108 | `39DACEB1` | `020a251ccf18668b300de4a7e32fd3ed50829f283df11ab75edf4ebd073edf9f` |
| `ce-cdda-28ed98cbb3b9.kui` | Championship Surfer (US) | 137,716 | `CDE38E4D` | `0b873f6792c8abd55801f079dced564d4fd99b39a4e5d75834d26b2ac37c2cfe` |
| `ce-cdda-41b0fe340c3a.kui` | Ducati World (US) | 137,716 | `E8374A1D` | `2d9360993ea2a1bafdf8e6424b955bcc44572d947f2ac3353ec4c0277627f3f8` |
| `ce-cdda-5a02ed6b8ad7.kui` | Hidden and Dangerous (US) | 137,716 | `2CD7586A` | `9e42765910e16dd3e77a43a2bb092de6e3c40859ebcc7cfdd9cca738b1bf3e48` |
| `ce-cdda-3b2dd28facb6.kui` | Hidden and Dangerous (PAL) | 137,716 | `C3FF1204` | `ccc29cc867876a7690fa9361fdb76b438355a7a0f2805f35f609769d03e39ee0` |
| `ce-cdda-4a6246a5f39b.kui` | The Next Tetris: Online Edition (US) | 137,716 | `A0A8B2C6` | `69039e0c24611936bbb3ac18b22e5e3a4a5134431d619df9ad7c657ea82ac926` |
| `ce-cdda-0974f36c0dfe.kui` | Railroad Tycoon II (US) | 137,716 | `A7F16D1B` | `a72746dae6cb6850b4b7c566f5e558977ef729f3b4cc04dca5b8f8488ca309fe` |
| `ce-cdda-04f9b8cd872e.kui` | Get!! Colonies (JPN) | 137,456 | `12F195AB` | `4405e168ff80454044abaa7e63cacc0e4a97a779d9cd8e372b6aabb1ef4935ec` |
| `ce-cdda-8cbfba9fc5e4.kui` | Hello Kitty: Magical Block (JPN) | 137,448 | `D33F82A4` | `97ee2cf824c0c04d92d4139a5e5931c765e94fd9cf9d1a8aa3bb44f4b246e473` |
| `ce-cdda-9d0ea356bd66.kui` | Puzzle Bobble 4 (JPN) | 137,108 | `D204DAE6` | `50f05f1e27566d6b03ee75959fbfeda666b87df2254d149c8b3f2566fa94d3bb` |
| `ce-cdda-6c09543a5680.kui` | Virtua Cop 2 (JPN) | 137,448 | `260657F1` | `97ccd2ad3e5d29d49f97801245c8c82d6e04c72c550b054fd2b4a5e99826ea07` |
| `ce-cdda-3408e1ee7e3f.kui` | Atari Anniversary Edition (US) | 137,716 | `16A5FAEF` | `a95d8eb1fcf10bac7546a1adeaba435d42ea3049c692bfecf5a66cdfe7799960` |
| `ce-cdda-774e2e170096.kui` | Hoyle Casino (US) | 137,748 | `9F6A99EA` | `a61cef49b90a2e0516ee409b90aad70a330493e4e08b7969cfc6bac2ee151f40` |
| `ce-cdda-3c7b808ed105.kui` | StarLancer (US) | 137,716 | `B3825FB9` | `5bfb4672aa0418cf79832801dccb6a18c181a7405e7e4ef607c066bc58d953b0` |
| `ce-cdda-24b52a5953d2.kui` | Who Wants to Beat Up a Millionaire (US) | 137,716 | `723BB254` | `c1fdc96cf63e9aad1b6dc9aed580e60eef7a5440912ffa9e9f9cae1a99d6ca14` |
| `ce-cdda-877c91cd3930.kui` | Marionette Company 2 (JPN) | 137,108 | `6F7FED85` | `8f25e143c0289b194c2f34f2b7d548ae821c793fa41c8026a82b022e68d8a5b0` |

All CD music modules: `KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1
KUI_CE_CDDA_VRAM_READ=1`; Sega Rally 2's two also `KUI_CE_CDDA_SOUND_RESTART=1`; the
kernels without DirectSound `KUI_CE_CDDA_OUTPUT=manatee` by default. `ce-boot.kui` is
the accepted recipe with `KUI_CE_VRAM_READ=1 KUI_CE_SCI3=1`.

## Host checks

- **One code.** All 58 modules built from `0119c52c0d89` (these 50, the seven left
  out and the regular loader on the older driver) have the same payload, but for the
  build label, as the builds their records tested: 44 of `4273cae13c8c`, seven of
  `1cde58447a8a`, six of `886c84416886` and the SCI3 loader `166d782cb06c`.
- **The modules.** Each build ends with its linked checks (layout, calls, stream,
  reads into video memory, sound restart, output and bootstrap-2 repair as built).
- **K-UI.** `test-wince-packaged-prepare` runs K-UI's own launch preparation, from
  the K-UI's source, with each module and its real kernel, raw and 2048-byte DATA:
  54 of 54. The two PAL modules (Hidden and Dangerous, Caesars Palace 2000) have no
  kernel at hand and were checked by their build only.
- **The driver and the reader**, on `4273cae13c8c`: `tests/run_sci3_ce.sh`,
  `test-ce-cdda-vram`, `test-wwp-ce-stream`, `test-worms-ce-stream` (with the sound
  restart), `test-armada-ce-stream`, `test-armada-ce-excerpt`,
  `test-wince-runtime-families`, `tests/test_games_retail.py`,
  `tests/test_retail_ce_map_guest.py` and `tests/test_worms_excerpt_audit.py`. On the
  merged tree: the four groups' tests, 56 kernels.
- **The accepted readers.** All 24 accepted Windows CE recipes, built with the label
  `cecompare000` from `0119c52c0d89`, match the payload digests recorded for `main`
  in [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt).
- **Not run:** a console, and the games' own programs, except Sega Rally 2's
  sound code ([record](wince-sound-restart.md)).

## Questions for the console

For each game: does it boot, is there music where it should be, are the other
sounds right, and is there lag, a gap, a click or a repeat? For Greatest Arcade
Hits 2 also: does it pass its first picture with CD music Off? For Sega Rally 2 with
CD music Off: is REPAIRED 0, and how do the CRC errors and overruns compare with the
older driver's 82 and 116 in 51,570 blocks? For Super Runabout: the row `DRIVER PHASE
GAP EVENTS MORE` of the report ([what it says](wince-cdda-manatee.md#questions-for-the-console)).

Known risks:

- **Games without DirectSound**: the ring in sound memory holds 184 ms, and the
  longest gap between two visits of the player during play was never measured.
- **Rainbow Six** has the least memory: Windows CE has 3,840 KiB at boot and the
  music takes 857.
- **KISS Psycho Circus** has about 2,700 KiB left with music.
- **Nightmare Creatures II**'s three data files may lie in at most seven pieces on the
  card together.
- **Discs with one CD music track** may play it only at the title or in the menus.
