<!-- SPDX-License-Identifier: GPL-3.0-only -->
# WinCE CD music: 49 readers, the regular loader and a K-UI in one test (24 Dec 2026)

**Status: a trial of [a shorter slowdown](evidence/wince-slow-window-2/README.md) followed on 28 December 2026 (22:54 CST); replaced that day (20:29 CST) by [readers that save their report](evidence/wince-cd-music-report-save/README.md), and before that (19:03) by [the same readers with a K-UI on RC2](evidence/wince-cd-music-rc2/README.md);
do not copy this ZIP's K-UI over RC2. Not run on a console.** The readers and the regular loader
are built from `3745ff510b53`, the K-UI from `bfebfd03014a`. Everything is host
checked only. On a console, this reader design has played Star Trek: Armada and
Worms World Party without a gap (build `42158ee6183e`).

`KUI-WinCE-CD-Music-All-24DEC2026-2227-CST-3745ff510b53.zip`
(SHA-256 `b6107709d9ba48fcbd18bf3acb144109b0df8d01047ce79e77d63eaafa912ccc`) in the project files. It replaces:

- `KUI-WinCE-CD-Music-All-24DEC2026-2127-CST-0119c52c0d89.zip` (SHA-256
  `c87ab31018b36f9736aa560b58d090eedef54673ed860f43be0b044eb7709f87`), **withdrawn the
  same evening**: see the next section,
- `KUI-WinCE-CD-Music-42-Games-24DEC2026-2012-CST-4273cae13c8c.zip` (SHA-256
  `d81702f0e374e5d5ae3151fadd0def22fde97aea3ef05833349fb43f3ae49ce0`),
- and the seven-game ZIP of build `42158ee6183e`.

## Why the ZIP of `0119c52c0d89` was replaced

A review of the code that had never run on a console found five faults in it, all
corrected in `3745ff510b53`:

1. **Sega Rally 2 (US, JPN) with CD music On**: the sound restart's table lay where the
   game's own threads may not read. The game would have stopped as soon as the music
   had started ([record](wince-sound-restart.md#the-first-form-was-wrong)).
2. **Every game on SCI3**: after a CRC error on a card that then answers late, a read
   never ended ([record](wince-sci3.md#what-the-windows-ce-form-is)). The accepted
   readers have the same fault.
3. **The games without DirectSound**: the music's output disturbed the card, could
   leave a sound repeating when the game takes its channels back, and sounded on under
   the report ([record](wince-cdda-manatee.md#corrections)).

The K-UI and the two files of the regular games' line are the same in both ZIPs.
A result from the earlier ZIP counts, except for Sega Rally 2 with CD music On.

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
| `ce-boot.kui` | every Windows CE game with CD music Off | 84,336 | `098B7D99` | `4ba598651008b9bb808e5d4e5e85da204cf18a3c60579ec38252a9bd34f66f4b` |
| `ce-cdda-1e092410c41e.kui` | Midway's Greatest Arcade Hits 2 (US) | 137,748 | `C53FA00B` | `40da4b819ba130656218e9255b1e04eae7ea901af93d669fdb845cbf2fe5553d` |
| `ce-cdda-018e747e54e5.kui` | Sega Rally 2 (US) | 139,892 | `7C8974F3` | `5ef2dbb10f850d62c91538ac25d5818250106e09eecec322e098a93c58a9ec9b` |
| `ce-cdda-b4bb0c6a5ca3.kui` | Super Runabout (US), San Francisco Ed. (JPN) | 133,304 | `AC305FD4` | `fccdf660f93f18865efd329a684705a7dbad81067bc0175c9899efe4fec0b7cf` |
| `ce-cdda-5908b5d30c5f.kui` | Nightmare Creatures II (US) | 137,780 | `C8BC0C88` | `4769a473bcbae8ee5eaa585db5080ebf7f668483b78582c6f7225f69ae66dbe9` |
| `ce-cdda-65807058c3fb.kui` | Resident Evil 2 (US) | 133,304 | `E03601FC` | `14eecce7be358ae9a8c5a7d2f8cc81787f9a40844f67ed5cb5fb29b30b4cfc9b` |
| `ce-cdda-46d1ef5e8559.kui` | Q*bert (US) | 137,764 | `07411B6A` | `577fcb82d75922083c70057c425986cb746ec5bfd3a64b3cd75a288ec0777882` |
| `ce-cdda-70202952058f.kui` | NFL Quarterback Club 2001 (US) | 137,748 | `27083276` | `d236d5731237233d703e626d27c07cf061d10f3d79aeeec763422485cf784665` |
| `ce-cdda-c625a8811ab2.kui` | Spirit of Speed 1937 (US) | 137,748 | `C1EF1348` | `7ebe8f025e679c3ffcf767e46f140810894f580d98206a1e386add9f9e28b25b` |
| `ce-cdda-0fe894cfd697.kui` | KISS Psycho Circus (US) | 137,740 | `4A8F4ADE` | `4b1ccd8fd36fcff5db2b210b2e6dde54bf258ad6969257b3a0d0d9f68f478ce2` |
| `ce-cdda-3bc1b35610c9.kui` | NFL Quarterback Club 2000 (US) | 138,036 | `3935FB2B` | `48290da104d656a5651540bcf4017591c796e33b67c1aecdccf43266f2abc313` |
| `ce-cdda-e6f4e1b3830e.kui` | Bang! Gunship Elite (US) | 137,748 | `ED5918C2` | `0077f8d2289cd3f2dd8fd639453bcee063bb652c3462071c3e5a77ef84ce24a6` |
| `ce-cdda-b68a732a30ce.kui` | Sno-Cross Championship Racing (US) | 137,748 | `788603A8` | `3af2429516480572d09f2fb684bf10ce9cced0282be03f10bcc1ff7c93a7d33e` |
| `ce-cdda-f9fc0db1cda9.kui` | Rainbow Six (US) | 137,764 | `6938E9E5` | `c181f1bb8da64b582aea130ff5e9b6ec8cc58bca2a6b8fc839f522cff24679c8` |
| `ce-cdda-26fd1b380981.kui` | Sega Rally 2 (JPN) | 139,956 | `56B19585` | `fae5183b5da2ec89a5db12fcb0fe6da99cd7851733b7380c7da15d5c612c90f8` |
| `ce-cdda-c5424ab1c12c.kui` | Super Runabout (JPN) | 133,304 | `B7E22358` | `30948809a2f202a9f7353e9fd05c3f2af872f442a0b1a2f9cf7339cc3284faa4` |
| `ce-cdda-27f83ff9c9cf.kui` | Biohazard 2 (JPN) | 133,304 | `4236FFA6` | `353f8598f4385dd5ef0ee288c9604bf063c0f6972e51cf1c06c3b4cad5b228f7` |
| `ce-cdda-de8965255018.kui` | Undercover A.D. 2025 Kei (JPN) | 133,304 | `FD67010B` | `c014e16edb12b522da7500f7f3528333fd76d4889080cfdc54ff73db13920878` |
| `ce-cdda-b15c6fac7ad8.kui` | Hundred Swords (JPN, HDR-0124) | 133,844 | `E9F2A44E` | `496dd11e8342498ebed17d867de0844fcdc797f4c386ed97bfe558eb0b6213f2` |
| `ce-cdda-7a97c174199d.kui` | Hundred Swords (JPN, HDR-0127) | 133,844 | `A9DADBF7` | `5b5d55a2ac54c89f8caac8be60c7329bb6c90a0b23ca64f0e28059b27ea416b6` |
| `ce-cdda-76f0d197dc6b.kui` | Hello Kitty Waku Waku Cookies (JPN) | 138,096 | `F3122B28` | `a0a4d31f2ae01c6a8fc98ec4a30e3ed00e14268849dcb080dd9a007a9b08f169` |
| `ce-cdda-e10fc4a68442.kui` | Hello Kitty Lovely Fruit Park (JPN) | 137,456 | `EE3F8EF0` | `579509cadac40327358f91d5b8cb8ae84fd2d120637a4c4c0fe3d5222a2be5e8` |
| `ce-cdda-f567fb8938cc.kui` | Kitahei Gold (JPN) | 138,036 | `5A44E376` | `687251cf455d8316026141959961a92ed216bf902b2928d3d28e633b8efab493` |
| `ce-cdda-a77326593383.kui` | Eisei Meijin III (JPN) | 138,004 | `9BB176F3` | `c140cfa40733d7b7fb1f83ec53fa1a346eaeeb739016352838ed8ac5578a3bd6` |
| `ce-cdda-45ffe778a6d0.kui` | Super Producers (JPN) | 138,004 | `3D06910C` | `23d754af476a6299b385e370a192492f94812da86bd65424a8298fcae6a09261` |
| `ce-cdda-562da08daac5.kui` | Space Griffon VF-9 (JPN) | 138,036 | `73124F8F` | `714b6fa60b2fe030eda1a7c8886cb896c92a0858b8b5ce3fe4a7edb56c0895a2` |
| `ce-cdda-6f6a72907071.kui` | Net de Para (JPN) | 137,748 | `47D5AF41` | `ac4b69340a3686a2a7fc09eab265b1fe8a2b8d0ed6927eb8b0a5a0760acb71ee` |
| `ce-cdda-984f72230b9a.kui` | Yukigatari (JPN) | 137,748 | `8D86F384` | `59565e47d08309b49557455568fe9c468033693d2112c76b46617aa1364c86c9` |
| `ce-cdda-wwp.kui` | Worms World Party (US) | 137,748 | `3DDD46D9` | `4e0d75282cf69f15e615ab2a9b71f1f5e2290a8d02649fca6b14e9305ad3881d` |
| `ce-cdda-armada.kui` | Star Trek: Armada (US) | 137,124 | `56937631` | `44e708b09f27bb4767096c7e59a1ba9d15643419f13ecb8695454dddace1c926` |
| `ce-cdda-worms.kui` | Worms Armageddon (US, PAL) | 138,036 | `ED101F6E` | `4895205a08e30fa9b4f5fecc27b4694c23bd50ffb202dd3111e74662e22d1ddd` |
| `ce-cdda-bam4.kui` | Bust-A-Move 4 (US, PAL) | 137,108 | `25BEAC54` | `18cb946bd76ed2603546e66c9bab9c0eeadeea911c40519298d5a640696de6cb` |
| `ce-cdda-76e49e9f4cb7.kui` | 4x4 Evolution (US) | 137,748 | `5A1FB810` | `05beb1a2d7b408d66e7731491c830cc78452cecfeb9d4440a198be7f37a4530f` |
| `ce-cdda-25e68cedcd08.kui` | Caesars Palace 2000 (US) | 137,108 | `24139046` | `807222a0f21275d0c6c89d27c786c982359e3597537795e90a8784d15e3680af` |
| `ce-cdda-ae7b13b52064.kui` | Caesars Palace 2000 (PAL) | 137,108 | `E0DA24ED` | `e09dfaadb020bac7874034768dad07880db4808b2227541fffd87b845221c77b` |
| `ce-cdda-28ed98cbb3b9.kui` | Championship Surfer (US) | 137,748 | `0EDEE1D6` | `23e66ef7d4bf5602f55fc7343c0fba9133c00abe9c0a86b58e6ce745a9f61758` |
| `ce-cdda-41b0fe340c3a.kui` | Ducati World (US) | 137,748 | `8F1C6C17` | `075f3b89d0e05447977eb6573de0a65be89ec3cbe7d9d0e0514119c5f7319f53` |
| `ce-cdda-5a02ed6b8ad7.kui` | Hidden and Dangerous (US) | 137,748 | `3BC80441` | `730724ef81cf8a9fcd056e6df68761acf1fc6c977e5a8b9aa1ef5b34ed9f7197` |
| `ce-cdda-3b2dd28facb6.kui` | Hidden and Dangerous (PAL) | 137,748 | `BF279BDD` | `7c2b390b0c92fcc8c5b7e2916314140d04784fd9df81a4c40f2ed00405129159` |
| `ce-cdda-4a6246a5f39b.kui` | The Next Tetris: Online Edition (US) | 137,748 | `1E1C3F01` | `6306da778cd785507b01c08b52ea2111414a65d8c0616aca5fc755577bf1d063` |
| `ce-cdda-0974f36c0dfe.kui` | Railroad Tycoon II (US) | 137,748 | `BE3F074C` | `de7149f9c5cd8764bd5846e0ea92cf967f285744ff0833e63b96cf4f56744218` |
| `ce-cdda-04f9b8cd872e.kui` | Get!! Colonies (JPN) | 137,456 | `CBF17FF7` | `458d32f2703785523cc32df8467a458dd301685fa5cc2e526a15349f564eb0c2` |
| `ce-cdda-8cbfba9fc5e4.kui` | Hello Kitty: Magical Block (JPN) | 137,448 | `0A3F68F8` | `24feb8713d3aa68b821030bcc7908e424c594201dc6c9a8ba101fa435b131e48` |
| `ce-cdda-9d0ea356bd66.kui` | Puzzle Bobble 4 (JPN) | 137,108 | `0B0430BA` | `c22e8fe754e4a36fad5d6d612057b95308ed3016658ce6e220a90802a6e0c08a` |
| `ce-cdda-6c09543a5680.kui` | Virtua Cop 2 (JPN) | 137,448 | `434041A3` | `299df1d3277c9e5ea0add82aabb222c8019b39724f15e8cdb8bd2594aae50d5b` |
| `ce-cdda-3408e1ee7e3f.kui` | Atari Anniversary Edition (US) | 137,748 | `E90512A1` | `607a09226acfc3e7a90b84c064c3dda7503f2b44f984dff35c304ae215569772` |
| `ce-cdda-774e2e170096.kui` | Hoyle Casino (US) | 137,780 | `B8245FE6` | `cc0090d932da06315098fd427f25e294b8bdc342a0b073f177d258957080ab4e` |
| `ce-cdda-3c7b808ed105.kui` | StarLancer (US) | 137,748 | `42889F6A` | `0b1a01f3ba88abcfae203cc66b54838060b95d17b7002b1d3e41d312b68e236f` |
| `ce-cdda-24b52a5953d2.kui` | Who Wants to Beat Up a Millionaire (US) | 137,748 | `7238D729` | `b28832a1c1fad3fb17f8ac89236be8c84b8ae1fbe9f678e930d22f66652d1f71` |
| `ce-cdda-877c91cd3930.kui` | Marionette Company 2 (JPN) | 137,108 | `B67F07D9` | `954ecfdc42ca99de55ae87aa70e3d7a0694dc8bd2e87af73736fa51208427eac` |

All CD music modules: `KUI_CE_SCI3=1 KUI_CE_CDDA_RUNS=1 KUI_CE_CDDA_VRAM_DMA=1
KUI_CE_CDDA_VRAM_READ=1`; Sega Rally 2's two also `KUI_CE_CDDA_SOUND_RESTART=1`; the
kernels without DirectSound `KUI_CE_CDDA_OUTPUT=manatee` by default. `ce-boot.kui` is
the accepted recipe with `KUI_CE_VRAM_READ=1 KUI_CE_SCI3=1`.

## Host checks

- **What changed.** Against `0119c52c0d89` the source differs in the sound restart, in
  SCI3's Windows CE form and in the output for games without DirectSound, and nowhere
  else. All 58 modules were built from `3745ff510b53` (these 50, the seven left out and
  the regular loader on the older driver, which has the same payload as before).
- **The modules.** Each build ends with its linked checks (layout, calls, stream,
  reads into video memory, sound restart, output and bootstrap-2 repair as built).
- **K-UI.** `test-wince-packaged-prepare` runs K-UI's own launch preparation, from
  the K-UI's source, with each module and its real kernel, raw and 2048-byte DATA:
  54 of 54. The two PAL modules (Hidden and Dangerous, Caesars Palace 2000) have no
  kernel at hand and were checked by their build only.
- **The driver, the reader and the player**, on `3745ff510b53`: `tests/run_sci3_ce.sh`
  (the comparison with the old engine with the test's correction `46ba5cfa`),
  `test-sci3-cdda`, `test-ce-cdda-vram`, `test-wwp-ce-stream`, `test-worms-ce-stream`
  (with the sound restart), `test-armada-ce-stream`, `test-armada-ce-excerpt`,
  `test-wince-cdda-manatee`, `test-wince-runtime-families`, the four groups' tests, eleven
  Python tests of the checkers, the packages and the K-UI lines, and the linked
  checker's self-test (529,450 checks). Sega Rally 2's own sound code with the game's
  threads in user mode, on `130d31f2`, whose restart is the same
  ([record](wince-sound-restart.md)).
- **The whole test set** (`make -k test`), on `562bb8b3`, before the corrections: all pass
  but three tests that compare old source text (`test-ce-gd-completion-lifecycle`,
  `test-ce-virtual-vram-copy`, `test-toy-test-switches`). They fail the same way on
  `344a4b67`, the branch's merge with `main`.
- **The accepted readers.** All 24 accepted Windows CE recipes, built with the label
  `cecompare000` from `3745ff510b53`, match the payload digests recorded for `main`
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
