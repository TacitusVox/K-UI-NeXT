# Dreamcast preview catalogue

Test build `e914ef44946e` adds 63 new preview clips across 77 releases to
`e38ccd5911b7`. All conversion and playback run on the console. The
package contains the converter and indexes. It includes no video files.

## Installation and first scan

1. Power off. Back up `/KUI/boot.kui`, `/KUI/runtime.kui` and
   `/KUI/preview.kav` if present. Copy all three supplied files into the
   existing `/KUI` directory. Leave all other files in place. Restore
   the previous set together to roll back.
2. Cold boot from the K-UI CD and confirm `e914ef44946e`. In Games highlight
   a title below, press **START** and select **Scan from internet**.
   Set **Selected game** and **Previews** on. Turn **Box art** and
   **Manuals** off for an isolated test. Choose **Start scan**.
   The retry option only revisits previously failed requests.
3. Watch the transfer and video/audio conversion. **B** requests a safe
   stop. Wait for the result before powering off. Play the preview,
   then rescan. A valid KPV2 is reused without downloading or converting
   it again. Record the build, game, time taken and any issue from
   `/KUI/media/last-scan.txt` when reporting console results.

For a small initial test try **Kitahei Gold**. **Ducati World** exercises
the largest transfer and delayed audio. **Atsumare! Guru Guru Onsen** uses
the largest individual video packet and the most decoder memory.
**Morita no Saikyou Reversi** has a silent opening in its source.

The scanner fetches only the needed part of each recording. The largest
is 3,394,053 bytes. Each installed ten-second KPV2 takes 4,160,016 bytes.
Allow at least 8 MiB free for one conversion, plus space for any other
media. Downloading all 63 new clips once would transfer about 54 MiB
of video data and use about 250 MiB after conversion. Each installed
regional copy may occupy separate space.

## Coverage and source selection

| Source selected | Releases |
|---|---:|
| Primary Ogg | 327 |
| Alternate Ogg | 340 |
| H.264 | 84 |
| Total with a preview route | 751 |
| No indexed preview | 384 |

This covers 1,134 catalogue entries plus Dreamon Volume 4. The 77
additions comprise 50 Japanese, 15 European and 12 US releases. Fourteen
European releases share US captures. In the tables below each row is one
recording and lists all releases for that recording. The source key
identifies the recording. Disc matching uses the existing release
resolver. No other title, region or trial is inferred from a similar name.
These are catalogue matches. Availability still depends on the provider
serving the indexed bytes and the console having enough working memory.

## Checks

- All 84 routes were exercised with catalogue-derived disc identities.
  Their URLs and indexes matched the source manifest. No Ogg route was
  displaced. The GUI footprint is 8,386,788 bytes against
  an 8,388,608-byte limit. The on-demand module occupies 1,225,432 bytes
  on card and 1,423,232 bytes when loaded.
- The scanner retains the 32 KiB block cache and verifies the SHA-256
  of the exact download and module. The bounded input limit is 4 MiB.
  Sizes and display timestamps share one word so a 91,630-byte frame
  fits without growing the eight-byte packet entries. The decoder adds
  480×270, 480×360 and 436×360 sources and preserves delayed audio starts.
- All 70 SH-4 module conversions under QEMU matched 7,000 native reference
  frames. Of 11,200,000 samples, 603 differed by one PCM step. The seven
  existing clips kept their complete output hashes. The optimized path
  decoded 13,720 pictures compared with 21,681 in the full host path.
- Maximum live decoder requests reached 4,102,714 bytes. The guarded
  arena reached 4,425,344 of 4,456,448 bytes. The module stack watermark
  was 9,120 bytes. All 38 simulated memory, cancellation and I/O error
  cases passed. These figures exclude the rest of the GUI, KOS, network
  and physical SD access. Real hardware speed and available memory still
  need confirmation.

[Build and fixture instructions](../config/media-avc/README.md) ·
[Original seven-clip test](gui-avc-previews.md)

## 55 additional sources

| Source key | Download bytes | Matched releases |
|---|---:|---|
| `T41903N` | 566,892 | 4x4 Evo (USA) |
| `T6807M` | 861,393 | Aero Dancing i (Japan) |
| `T20112M` | 301,644 | Air (Japan) (Rev A) |
| `T47110M` | 1,042,004 | Baldr Force EXE (Japan) |
| `T5801M` | 660,475 | Bass Rush Dream - EcoGear PowerWorm Championship (Japan) |
| `T42903M` | 1,123,654 | Bomber Hehhe! (Japan) |
| `T12504N` | 659,251 | Caesars Palace 2000 - Millennium Gold Edition (USA)<br>Caesars Palace 2000 - Millennium Gold Edition (Europe) |
| `T20111M` | 253,084 | Canary - Kono Omoi o Uta ni Nosete (Japan) |
| `T1102M` | 1,794,432 | Densha de Go! 2 - Kousoku-hen 3000 Bandai (Japan) |
| `T46701M` | 561,816 | Doki Doki Idol Star Seeker Remix (Japan) |
| `T9503M` | 397,977 | Eisei Meijin III - Game Creator Yoshimura Nobuhiro no Zunou (Japan) |
| `T39802M` | 271,539 | Eve Zero Kanzenban - Ark of the Matter (Japan) (Disc 1) |
| `T8107N` | 746,855 | Fur Fighters (USA)<br>Fur Fighters (Europe) (En,Fr,De,Es) |
| `T41501M` | 418,787 | Golem no Maigo (Japan) |
| `HDR0070` | 356,635 | Hello Kitty no Magical Block (Japan) |
| `6107381` | 499,278 | Hello Kitty no Garden Panic (Japan) |
| `T9507M` | 1,279,362 | Jikkyou Powerful Pro Yakyuu - Dreamcast Edition (Japan) |
| `T18801M` | 1,118,318 | Jissen Pachi-Slot Hisshouhou! @ VP@CHI - Kongdom (Japan) |
| `T39801M` | 400,460 | Kitahei Gold (Japan) |
| `T42401M` | 1,073,393 | Lake Masters Pro - Dreamcast Plus! (Japan) |
| `HDR0139` | 380,076 | Love Hina - Smile Again (Japan) |
| `HDR0102` | 323,915 | Love Hina - Totsuzen no Engage Happening (Japan) |
| `T39102M` | 438,597 | Morita no Saikyou Reversi (Japan) |
| `T39101M` | 418,161 | Morita no Saikyou Shougi (Japan) |
| `T8115N` | 981,416 | NFL QB Club 2001 (USA) |
| `T8101N` | 845,474 | NFL Quarterback Club 2000 (USA)<br>NFL Quarterback Club 2000 (Europe) |
| `T44702M` | 261,487 | Nakoruru - Ano Hito kara no Okurimono (Japan) |
| `T41001M` | 1,622,527 | Neppachi - 10-ren Chan de Las Vegas Ryokou (Japan) (Rev A) |
| `T41004M` | 1,319,945 | Neppachi III - CR Dokonjou Gaeru 2 - CR Dokonjou Gaeru H (Japan) |
| `T41005M` | 1,835,520 | Neppachi IV - CR Aa!! Hana no Ouendan 3 (Japan) |
| `T41006M` | 1,174,207 | Neppachi V - CR Monster House (Japan) |
| `T41007M` | 753,974 | Neppachi VI - CR Otakara Tankentai (Japan) |
| `T45706M` | 412,238 | Net Versus - Chess (Japan) |
| `T45705M` | 424,093 | Net Versus - Gomoku Narabe to Renju (Japan) |
| `T45704M` | 421,787 | Net Versus - Hanafuda (Japan) |
| `T45703M` | 395,046 | Net Versus - Igo (Japan) |
| `T45701M` | 427,080 | Net Versus - Mahjong (Japan) |
| `T45707M` | 412,212 | Net Versus - Reversi (Japan) |
| `T45702M` | 400,707 | Net Versus - Shougi (Japan) |
| `HDR0006` | 1,709,029 | Nettou Golf (Japan) |
| `T20501M` | 729,938 | Pachi-Slot Teiou - Dream Slot - Heiwa SP (Japan) |
| `T20502M` | 797,544 | Pachi-Slot Teiou - Dream Slot - Olympia SP (Japan) |
| `T5205M` | 1,660,055 | Pachinko no Dendou - CR Nanasy (Japan) |
| `T37901M` | 525,895 | Plus Plumb (Japan) |
| `T16801M` | 369,759 | Pro Mahjong Kiwame D (Japan) |
| `HDR0074` | 396,448 | Rent a Hero No.1 (Japan) |
| `MK51031` | 1,032,941 | Sega Worldwide Soccer 2000 (Europe) (En,Fr,De,Es) |
| `T9902M` | 440,090 | Shanghai - Dynasty (Japan) |
| `T16601M` | 861,739 | Shin Honkaku Hanafuda (Japan) |
| `T28202M` | 1,933,455 | Shin Nihon Pro Wrestling - Toukon Retsuden 4 (Japan) |
| `T22001M` | 411,083 | Tanaka Torahiko no Ultra-ryuu Shougi - Ibisha Anaguma-hen (Japan) |
| `51146` | 1,751,574 | Sega Smash Pack - Volume 1 (USA) |
| `T41801M` | 1,137,635 | BikkuriMan 2000 - Viva! Festiva! (Japan) |
| `T20101M` | 1,049,158 | Black-Matrix Advanced (Japan) |
| `T9504M` | 929,967 | Dancing Blade Katte ni Momotenshi! Kanzenban (Japan) (Disc 1) |

## Eight extended sources

| Source key | Download bytes | Matched releases |
|---|---:|---|
| `T41003M` | 2,220,448 | Neppachi II - CR Harenchi Gakuen (Japan) |
| `T22904N` | 2,684,419 | Worms World Party (USA) (En,Fr,De,Es,It,Nl,Sv,Da)<br>Worms World Party (Europe) (En,Fr,De,Es,It,Nl,Sv,Da) |
| `T8113N` | 3,394,053 | Ducati World - Racing Challenge (USA)<br>Ducati World (Europe) (En,Fr,De,It) |
| `T36812N` | 953,569 | Tomb Raider Chronicles (USA)<br>Tomb Raider Chronicles (Spain)<br>Tomb Raider Chronicles (Europe)<br>Tomb Raider - Die Chronik (Germany)<br>Tomb Raider - Sur les Traces de Lara Croft (France)<br>Tomb Raider Chronicles - La Leggenda di Lara Croft (Italy) |
| `T40207N` | 1,077,958 | SnoCross Championship Racing (USA)<br>SnoCross Championship Racing (Europe) (En,Fr,De) |
| `T17708N` | 950,577 | Stupid Invaders (USA)<br>Stupid Invaders (France) (Disc 1)<br>Stupid Invaders (Europe) (En,Fr,De,It) (Disc 1) |
| `T36810N` | 1,156,606 | Urban Chaos (USA) (En,Fr)<br>Urban Chaos (Europe) (En,Fr) |
| `HDR0015` | 960,261 | Atsumare! Guru Guru Onsen (Japan) |

## Seven retained sources

| Source key | Download bytes | Matched releases |
|---|---:|---|
| `T2202M` | 382,731 | Heisei Mahjong-sou (Japan) |
| `T18701M` | 264,329 | Nihon Pro Mahjong Renmei Kounin - Tetsuman Menkyokaiden (Japan) |
| `T-43401M` | 515,129 | Jahmong (Japan) |
| `HDR-0091` | 680,454 | Pro Yakyuu Team de Asobou Net! (Japan) |
| `T2102M` | 931,862 | Panzer Front (Japan) (En,Ja) |
| `T17718N` | 1,761,072 | Speed Devils - Online Racing (USA) |
| `T41802M` | 857,559 | Boku Doraemon (Japan) |
