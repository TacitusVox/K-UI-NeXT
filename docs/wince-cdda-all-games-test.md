<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music: 42 games and the regular loader in one test (24 Dec 2026)

**Status: delivered for the console, not run.** Every module is built from
`4273cae13c8c` on the new reader: SCI3 ([record](wince-sci3.md)), the music by
runs ([record](wince-music-runs.md)) and reads into video memory
([record](wince-vram-stream.md)). It is host checked only. On a console, this
reader design has played Star Trek: Armada and Worms World Party (build
`42158ee6183e`).

`KUI-WinCE-CD-Music-42-Games-24DEC2026-2012-CST-4273cae13c8c.zip`
(SHA-256 `d81702f0e374e5d5ae3151fadd0def22fde97aea3ef05833349fb43f3ae49ce0`) in the project files. It replaces the seven-game ZIP of build
`42158ee6183e`.

## What is in it

1. **Two console faults, fixed.**
   - Greatest Arcade Hits 2 stopped at its first picture with CD music On and
     Off: an ordinary disc read into video memory
     ([record](wince-vram-stream.md)). Fixed in the regular loader
     (`ce-boot.kui`) and in every music module.
   - Sega Rally 2 had music and no other sound with CD music On: the game's
     sound restart could not happen while the player held DirectSound
     ([record](wince-sound-restart.md)). Fixed in its own module.
2. **CD music for 18 more games**, 10 US and 8 Japanese. Their records:
   [sound builds](wince-cdda-wwp-sound-builds-test.md),
   [RAM ends](wince-cdda-wwp-ram-end-test.md),
   [Worms Armageddon's group](wince-cdda-worms-group-test.md),
   [Armada's group](wince-cdda-armada-group-test.md),
   [four US games](wince-cdda-four-us-games-test.md).
3. **The 22 accepted CD music modules, rebuilt on the new reader.** The accepted
   files are in the ZIP's `IF-NEEDED/`, with the accepted `ce-boot.kui`.
4. **Three discs' bootstrap 2, repaired** (`6cf1ee1`): Get!! Colonies, Hello
   Kitty: Magical Block and Hello Kitty no Waku Waku Cookies use the top of the
   music pool as scratch, as Virtua Cop 2 does
   ([record](wince-cdda-armada-group-test.md#its-bootstrap-2-writes-into-the-stream-pool)).
   The accepted modules of the first two have no repair and should stop with CD
   music On.

Not in it: Nightmare Creatures II. Its module is built, but the installed K-UI
gives CD music modules a map of 64 slots and its disc needs 92
([record](wince-cdda-four-us-games-test.md#nightmare-creatures-iis-89-tracks)).

## Modules

| Module | Game | Bytes | Payload CRC | SHA-256 |
|---|---|---:|---|---|
| `ce-boot.kui` | every Windows CE game with CD music Off | 85,368 | `C67000F7` | `a49a317717eefc997297cab566b2e73c260c6544d372c1911ea3beda57088955` |
| `ce-cdda-1e092410c41e.kui` | Midway's Greatest Arcade Hits 2 (US) | 137,716 | `E0A3C6BF` | `79e5ec887dde3cadc905a9ec392b817677ab9c715524a2d730008fd68fad4780` |
| `ce-cdda-018e747e54e5.kui` | Sega Rally 2 (US) | 139,348 | `226B872C` | `03bec977b6142f23ad976f25d39baea2b9713c8d0dc58552e3ae4f086d0f73be` |
| `ce-cdda-46d1ef5e8559.kui` | Q*bert (US) | 137,732 | `32FE3643` | `9caf71f442e09deaf99f4a43e9581224626e3266b508cfe8b27e5f4b46fe675d` |
| `ce-cdda-e4a5f96869ad.kui` | Tomb Raider Chronicles (US) | 137,764 | `427A4995` | `4f6ec99dc922388adc65bb344e42a90a7b65046b493e2fc7c45464af27bdea23` |
| `ce-cdda-70202952058f.kui` | NFL Quarterback Club 2001 (US) | 137,716 | `0B81A8C0` | `33946370cfa52202530093acaf9fff74f62b7cbc12ff585fcc4105e4a774fe9e` |
| `ce-cdda-10a7d074a115.kui` | Urban Chaos (US) | 137,716 | `6B816011` | `9668b8129d7996624c0c091bcaf8420554f3660fb29305de966f6a91ea0761da` |
| `ce-cdda-c625a8811ab2.kui` | Spirit of Speed 1937 (US) | 137,716 | `1977D47F` | `d1fca28089d7994352c21fa061a85e22d0c0546cc15879c587be7633866525d2` |
| `ce-cdda-0fe894cfd697.kui` | KISS Psycho Circus (US) | 137,708 | `7FC1F8AA` | `ab90d5ede323ee4a8486288ad2a56534834c726b6db9c6e6568eb49f0771ecad` |
| `ce-cdda-3bc1b35610c9.kui` | NFL Quarterback Club 2000 (US) | 138,036 | `20582ACF` | `00d4f94ab8d213475784b397ba2f6fe688977456f9dc1da3d4689f4eae0d0029` |
| `ce-cdda-e6f4e1b3830e.kui` | Bang! Gunship Elite (US) | 137,716 | `E8629B21` | `8706389a31b8cd5fd75fae58111063d7b5dbda90fd22449d99381d0e300ca759` |
| `ce-cdda-b68a732a30ce.kui` | Sno-Cross Championship Racing (US) | 137,716 | `121E6724` | `bb345fd40cc20c3355285ff448a2915723565fb8e1fd37c0e851775f3391da84` |
| `ce-cdda-f9fc0db1cda9.kui` | Rainbow Six (US) | 137,732 | `91709DEB` | `10643fbc0824576a5e4a53db5db713d81fd6beeb8251d14308b3af1c6ec236b5` |
| `ce-cdda-76f0d197dc6b.kui` | Hello Kitty Waku Waku Cookies (JPN) | 138,064 | `6A44919A` | `f52a47a162794c128f485077296f5ff53e8799e19554bffc2e67e9ec731a9990` |
| `ce-cdda-e10fc4a68442.kui` | Hello Kitty Lovely Fruit Park (JPN) | 137,456 | `6E76F800` | `be542df791687efaa5f55759f39876016bbf2b38ed134981aacd0efb60e99ba6` |
| `ce-cdda-f567fb8938cc.kui` | Kitahei Gold (JPN) | 138,036 | `43293292` | `b9fdce2b9eb910a2b3f9ce5b20adaf499fb9e0a0837ca4c1d4711d031aa8c122` |
| `ce-cdda-a77326593383.kui` | Eisei Meijin III (JPN) | 138,004 | `F4910715` | `c378cb1c14ced4d7f039436dd3fac1158a7647b4d9cb40836c4683da5d1ca6bf` |
| `ce-cdda-45ffe778a6d0.kui` | Super Producers (JPN) | 138,004 | `5226E0EA` | `e4d9e15e505caf3cd595b1854be5c85fa44861b765602578190697ee699e1c15` |
| `ce-cdda-562da08daac5.kui` | Space Griffon VF-9 (JPN) | 138,036 | `6A7F9E6B` | `0a20d263b4493d69ec068d029be46ba779df7f46b20e1bdc9a184b6b19edce90` |
| `ce-cdda-6f6a72907071.kui` | Net de Para (JPN) | 137,716 | `16148510` | `8404eb467a4b5e09317685767d0754457152801ac7b39068437159b3eb0d03d4` |
| `ce-cdda-e4a4e5f9e588.kui` | Miss Moonlight (JPN) | 137,716 | `8959D89F` | `967404d37faae551bc0be4aac2c4865ad7981ae5c7fad63fedd8ce4a63d3e8df` |
| `ce-cdda-wwp.kui` | Worms World Party (US) | 137,716 | `49221C25` | `64f0145caf9896e1488f61419be4314f864494f135ba320b23f75b689dd5ae9b` |
| `ce-cdda-armada.kui` | Star Trek: Armada (US) | 137,124 | `D6DA00C1` | `4b49652c05d136abc75a6ffbb7abd0b3a0034372bf6c2f9547be80985f9289e1` |
| `ce-cdda-worms.kui` | Worms Armageddon (US, PAL) | 138,036 | `F47DCE8A` | `57518e4b3632bc1afb058d5756ced4cb98a4201186e9d75adfbf06b57ea1ca99` |
| `ce-cdda-bam4.kui` | Bust-A-Move 4 (US, PAL) | 137,108 | `A5F7DAA4` | `ea8a2df383fec5e01588c51c9c8c1c0acd906d545aa9c45b89f916ccdbe5ec76` |
| `ce-cdda-76e49e9f4cb7.kui` | 4x4 Evolution (US) | 137,716 | `23CB2354` | `a8cfb5b85f35c4d5ce47fb316eee8579a51ed2c92c1d92d8921d81851525b43a` |
| `ce-cdda-3408e1ee7e3f.kui` | Atari Anniversary Edition (US) | 137,716 | `0B1BFC9C` | `7c705670e5c26fe19c61748381ae919154075cf69d87a88d036497ea8fc33780` |
| `ce-cdda-25e68cedcd08.kui` | Caesars Palace 2000 (US) | 137,108 | `A45AE6B6` | `f67b25c470e2956c2c5f6bb856057f1c8290052a8e6af0efe2bd8b0a6fe3ee00` |
| `ce-cdda-ae7b13b52064.kui` | Caesars Palace 2000 (PAL) | 137,108 | `6093521D` | `95d34fc0791cb650f70502fe46d9e5d22257f9d72bd59e612c8c22f935765202` |
| `ce-cdda-28ed98cbb3b9.kui` | Championship Surfer (US) | 137,716 | `D05D883E` | `1b1a39678b1f20ac29ee66b73298fdd3b12492f7974663239e171d3872ce4f12` |
| `ce-cdda-41b0fe340c3a.kui` | Ducati World (US) | 137,716 | `F5894C6E` | `e9102a31b0af19e4e06bf03581c10b0960358ddb99229c0b0d8ab49844a1f83c` |
| `ce-cdda-5a02ed6b8ad7.kui` | Hidden and Dangerous (US) | 137,716 | `31695E19` | `302d6798c2a84ea44f09bf057c72adaed966c9af8793e7b3f931dbdf21bf7906` |
| `ce-cdda-3b2dd28facb6.kui` | Hidden and Dangerous (PAL) | 137,716 | `DE411477` | `cf0013f10ca8a86bbbb22506d7ca2f7f752ba11c76c210bd10228bd68d674d31` |
| `ce-cdda-774e2e170096.kui` | Hoyle Casino (US) | 137,748 | `2F55E4DB` | `9609a82d5cd6dae1f887a3f258b6bcbc135575e45d4d8f63c8658ff64a8a8e11` |
| `ce-cdda-4a6246a5f39b.kui` | The Next Tetris: Online Edition (US) | 137,716 | `BD16B4B5` | `ef9acc52c36b5cac7d3b2fe2991586c515ff1e4ebcc74ad145a19d31a3b24d78` |
| `ce-cdda-0974f36c0dfe.kui` | Railroad Tycoon II (US) | 137,716 | `BA4F6B68` | `1caa811d780ce3e05b6f6e4c0747f98d820b4095bc992a2f0990c97f6c6b0358` |
| `ce-cdda-3c7b808ed105.kui` | StarLancer (US) | 137,716 | `AE3C59CA` | `c21fb266a835d2a714194999269ebbf43e756a9c9471165d2da7df9cfa4bde28` |
| `ce-cdda-24b52a5953d2.kui` | Who Wants to Beat Up a Millionaire (US) | 137,716 | `6F85B427` | `9984c8dcaf99274f7f8077c6ddefecd71a0df05f8d74ea9d8e8d01d245474a56` |
| `ce-cdda-04f9b8cd872e.kui` | Get!! Colonies (JPN) | 137,456 | `4BB80907` | `8261053f269824874e304d80e8b4e5da0482e7d4df70cabdd5e0ca619a93ee2b` |
| `ce-cdda-8cbfba9fc5e4.kui` | Hello Kitty: Magical Block (JPN) | 137,448 | `8A761E08` | `03f791e8ca164a66334384e0b2b6ed1998faf5aa19269785edc8be6bef77c90f` |
| `ce-cdda-877c91cd3930.kui` | Marionette Company 2 (JPN) | 137,108 | `36367129` | `52c6d06236ffeb3bf8adf36b091435cf80ae4a5358854352169f4dc6ac08ee94` |
| `ce-cdda-9d0ea356bd66.kui` | Puzzle Bobble 4 (JPN) | 137,108 | `8B4D464A` | `424db07299c90c2b8f315840d9013ac8d7a6333a9b719a1406c85e4ecc80f665` |
| `ce-cdda-6c09543a5680.kui` | Virtua Cop 2 (JPN) | 137,448 | `7F4FCB5D` | `0d7e58c9dceec745919c2187604f1d9e360cce1f24cb268d63b2a654d557dad0` |
| `ce-cdda-5908b5d30c5f.kui` | Nightmare Creatures II (US), not packaged | 137,748 | `D6BB8F8A` | `ae9ce33da5c1be214957837d3f5110ddd10ded6787b586242d7c948eb1bb7a55` |

All CD music modules: `KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1
KUI_CE_CDDA_VRAM_READ=1`; Sega Rally 2's also `KUI_CE_CDDA_SOUND_RESTART=1`.
`ce-boot.kui` is the accepted recipe with `KUI_CE_VRAM_READ=1` and keeps the older
SCI driver.

## Host checks

- **The modules.** Each build ends with its linked checks (layout, calls, stream,
  reads into video memory, sound restart and bootstrap-2 repair as built).
- **K-UI.** `test-wince-packaged-prepare` runs K-UI's own launch preparation with
  each module and its real kernel, raw and 2048-byte DATA. With the source of the
  installed K-UI (`9697e21d4a05`) it admits all 40 packaged modules whose kernels
  are at hand, and refuses Nightmare Creatures II's. The two PAL modules (Hidden
  and Dangerous, Caesars Palace 2000) have no kernel at hand and were checked by
  their build only.
- **The driver and the reader.** `tests/run_sci3_ce.sh`, `test-ce-cdda-vram`,
  `test-wwp-ce-stream`, `test-worms-ce-stream` (with the sound restart),
  `test-armada-ce-stream`, `test-armada-ce-excerpt`, the four groups' tests and
  `test-wince-runtime-families` pass; so do `tests/test_games_retail.py`,
  `tests/test_retail_ce_map_guest.py` and `tests/test_worms_excerpt_audit.py`.
- **The accepted readers.** All 24 accepted Windows CE recipes, built with the label
  `cecompare000` from `4273cae13c8c`, match the payload digests recorded for `main`
  in [check 7](evidence/cdda-s1-zero-tail-cache/outputs/check7-readers.txt). The
  recipes of the three discs above now say `KUI_CE_CDDA_BOOT2_SCRATCH=0`.
- **Not run:** a console, and the games' own programs, except Sega Rally 2's
  sound code ([record](wince-sound-restart.md)).

## Questions for the console

For each game: does it boot, is there music where it should be, are the other
sounds right, and is there lag, a gap, a click or a repeat? For Greatest Arcade
Hits 2 also: does it pass its first picture with CD music Off?

Known risks:

- **Rainbow Six** has the least memory: Windows CE has 3,840 KiB at boot and the
  music takes 857.
- **KISS Psycho Circus** has about 2,700 KiB left with music.
- **Discs with one CD music track** may play it only at the title or in the menus.
