<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Cleopatra Fortune and the fixes that needed no launch first

Written 25 December 2026 (CST). The owner approved this round the day before ("Cleopatra and fixes") and asked for one
ZIP: "Send the zip when everything is done". Host work only: nothing here has run on a console.

Tags: [code]; [count] a host run; [console]; [record] an earlier document; [inference]; [estimate].

## In short

- **What it holds:** a fix for 29 discs, one K-UI, eight new reader files. The causes are in the
  [study pages](cdda-what-is-left.md); each was read twice before anything was built.
- **Nothing was left out.** Speed Devils Online (US) is in the K-UI too, but its launch waits for the files of the
  European disc: whether all of its pictures fit is not known yet.
- **Every other game keeps its reader file and its answer** [count: 426 programs, 32 readers].
- **It replaces three ZIPs of 24 December:** Looney Tunes, round B1's six games, and Yamazaki. Their reader files are
  inside, unchanged. Deep Fighter's ZIP stays on its own.
- **Odds:** they differ by disc, from 0.25 to 0.88 for a start with music [estimate]. The table is
  [here](evidence/cdda-fixes-delivery/results/independent-reads.md).

## The files

K-UI `e842d183f6c4`: `KUI/boot.kui` and `KUI/runtime.kui`, 4,112,636 bytes each, payload CRC-32 `346DAA15`, SHA-256
`963d1a47…9bed6`. All reader files are in `KUI/apps/games/`.

| File | Build | Size | Payload CRC-32 | Discs |
|---|---|---:|---|---|
| `retail-native-cdda-rows.kui` | `4f931ddd3515` | 376,892 | `B479612E` | Speed Devils (U, E, J), Jet Coaster Dream 2, Freestyle Scooter, Stunt GP, Incoming (U, E), Expendable (J) |
| `retail-native-cdda-sm.kui` | `1b8a1fb3dd39` | 377,988 | `A3F7A91D` | Hydro Thunder (E, U), Centipede, Roadsters (U, E) |
| `retail-native-cdda-m.kui` | `9279b5b7d51b` | 376,980 | `7FFE63D9` | Star Gladiator 2 and its trial, Plasma Sword (U, E); replaces `914a28b493c2` |
| `retail-native-cdda-w.kui` | `f82e93563063` | 376,496 | `9181B593` | Marionette Handler, Seventh Cross Evolution |
| `retail-native-cdda-t.kui` | `2d1c156bc592` | 376,636 | `CC4D00AF` | Shutokou Battle trial |
| `retail-native-cdda-r.kui` | `1a35e65b2b25` | 376,448 | `D6B6A094` | Rogue Spear (E) |
| `retail-native-cdda-vr.kui` | `597176e37754` | 376,144 | `070BA6AB` | Test Drive V-Rally (U), V-Rally 2 Expert Edition (E) |
| `retail-native-cdda-pd202.kui` | `2109d2a0ef78` | 376,392 | `AAB37CDC` | Cleopatra Fortune (J, V2.001) |
| `retail-native-cdda.kui` | `1897440c59f4`, unchanged | 375,408 | `A06FCA2A` | every other game; here 4 Wheel Thunder (U, E), L.O.L., Speed Devils Online (U) |
| `retail-native-cdda-s.kui`, `-b1.kui`, `-y.kui` | `5708ddc599b8`, `9b45e89e94cc`, `091554d03891`, unchanged | | | Looney Tunes (E); round B1's six; Yamazaki |

All new readers use the SCI3 card driver with runs, as the owner asked on 21 December. Against `805766aa1783`, K-UI's
table grows from 25 rows to 46. Two discs leave an older file: Centipede kit I's, and Rogue Spear kit D's [count].

## The source

Each group was built on a branch of its own, one behaviour change for each commit, and merged without rebasing, because
a reader is named after the commit that added its recipe.

| Merge | Group | Study |
|---|---|---|
| (before, `691b5806`) | Cleopatra Fortune | [page](cdda-cleopatra-study.md) |
| `5c352b94` | the shared file of game rows | [Speed Devils](cdda-speed-devils-music-study.md), [Jet Coaster Dream 2](cdda-jet-coaster-dream-2-study.md), [Freestyle](cdda-freestyle-study.md), [Stunt GP](cdda-stunt-gp-study.md), [Incoming, Expendable, L.O.L.](cdda-large-programs-study.md) |
| `9ec97d23` | games that load into sound memory | [page](cdda-sound-memory-games-study.md) |
| `92702598` | the 9 MB programs | [page](cdda-nine-mb-programs-study.md) |
| `f28b48dc` | Marionette Handler, Seventh Cross, Shutokou trial | [page](cdda-hidden-start-study.md), [page](cdda-shutokou-trial-study.md) |
| `72292bf8` | Rogue Spear and the V-Rally discs | [page](cdda-rogue-spear-study.md), [page](cdda-v-rally-study.md) |
| `faca3f16` | K-UI only: 4 Wheel Thunder, Speed Devils Online | [page](cdda-4-wheel-thunder-study.md), [page](cdda-speed-devils-online-study.md) |
| `8b1f17b6` | all of them, with the repairs after the reads | below |
| `32afa3e3` | the K-UI menu line `claude/great-darwin-yjmgfi`, 38 commits of 25 December | [its own page](menu-changes-2026-12-25.md) |

`e7ef7cd1` is the reader-inputs hash, now `b91d6b4a…`. The K-UI was built from `e842d183`. The two later code
commits, `1b2ef2a5` and `f1f01552`, change tests only.

**The menu merge had one conflict,** in the menu's music player. Two things met there: this line keeps the part of a
built-in song it has already read; the other line drops all songs when a song has to be alone in memory. Both are kept.
The rule is now: when the songs are dropped, the kept part goes too.

## The independent reads

Seven readers read the groups before the K-UI was built. None had built what they read. **All seven said: ready, with
notes. No reader file had to change.** They tried 331 deliberate mistakes; the tests missed 50 of them. The odds, first
suspects and everything they left unchecked are on [one page](evidence/cdda-fixes-delivery/results/independent-reads.md).

What they asked for became seven commits in K-UI and its tests:

| Commit | What it repairs |
|---|---|
| `9d363251` | A missing or wrong reader file of one game was refused without naming the file. Now the text names it |
| `172255ff` | The problem report lists 21 more reader files, so it shows which of them are on the card |
| `a274cac2` | A disc with more than 80 tracks was told to "use a reader with more map slots", which nobody can do. Now it says what to do |
| `2441a9de` | A test for the refusal that names the file to copy again |
| `a3f77fd9` | A test that every K-UI object is built with its game's switch, and that all of each SHA-256 is compared |
| `b52e86c2` | `make` runs the test of the reviewed launch records. Before, nothing ran it |
| `0d77cfef` | One evidence README had a command that did not work |

Not repaired: the other mistakes that no test found. They are listed on the reads' page.

## Host checks

One result file each: [evidence](evidence/cdda-fixes-delivery/README.md).

| # | Check | Result |
|---|---|---|
| 1 | Accepted and delivered readers rebuild to their bytes | Pass: 32 of 32, the same SHA-256 |
| 2 | Windows CE readers | Pass: 24 of 24 recipes give the recorded payload. All of them read files that changed here |
| 3 | The new readers rebuild to the packed bytes | Pass: 7 of 7. Cleopatra Fortune's is among the 32 |
| 4 | The other files that ship with K-UI | Pass: 22 of 22 are the same before and after. Three Smash Pack files and `tools.kui` could only be compared with each other, not with a stored build |
| 5 | All 426 programs, before and after, on the everyday reader | Pass: five answers differ, and all five are discs of this round |
| 6 | Each fixed disc with its own file, first and repeat launch | Pass: 28 of 28 READY. Speed Devils Online (US) passes its own check |
| 7 | Every row of K-UI's table through the real launcher | Pass: 46 rows. 87 wrong files and 46 missing files are refused |
| 8 | Older launch records on a card | Pass: the same answers |
| 9 | The built K-UI | Pass: every line of `gui-lines.json`; 1,556 admission checks; the launch records; the largest program held whole; Deep Fighter's reader `f6419bb24044` is taken |
| 10 | The repository's own tests | Pass, after three old tests were repaired that no longer linked beside the menu line (`1b2ef2a5`, `f1f01552`): every part of `make test` and `make test-images`, 143 single commands, 36 image scripts, 1,853 Python tests. 140 of those were skipped: they need an original program, a linked reader or a tool |

Check 5 ran on `16b7f9e7`, before the repairs and the menu merge. The sources of the launch check have not changed since;
only texts and menu files did [code].

**Memory.** This K-UI is 71,732 bytes larger than `805766aa1783`. About 7.76 MB are free after start, and about 5.1 to
5.5 MB after some use [inference, from the December logs]. The largest program that must be held whole, Expendable (J),
needs 4.93 MB. It fits, but not by much. If a large game is refused for memory after long use of the menus, a cold boot
helps, and the README asks for one before each launch. K-UI's file has 81,668 bytes left below its limit of 4,194,304
[count], so the next menu work should look at its size first.

## The console round

- **36 discs in two rounds,** one launch each. Round 1 has 18 discs, one or more for each new piece. Round 2 has their
  other versions, each only after its first disc has played.
- **No control** ([why](evidence/cdda-fixes-delivery/CONTROL.txt)): the changes reach named discs only, and checks 1, 2
  and 5 cover the rest. That is the owner's rule of 13 December.
- **Bring back:** `launch-timing.txt` first, `STREAM.TXT`, the page 2/2 photos, `RESULTS.txt`. For a refusal: its text
  and `diagnostics.txt`.
- The menus of the other thread are in this K-UI, and they have not run on a console either. The README warns about
  "Delete this game" and "Card space", which delete games from the card after a question.

How to read a result is on each disc's study page. Two reports look wrong and are right: 4 Wheel Thunder shows its
shortened program (U 3,629,088 bytes, `7375AAB7`; E 3,629,280, `3AD7C449`).

## On the console, round 1 (25 to 26 December 2026)

The owner ran round 1 on K-UI `e842d183f6c4`; the K-UI and the reader file of each launch are in the timing file.
[Files](evidence/cdda-fixes-delivery/console-2026-12-26-round-1/). **16 of the 18 discs play with CD music**, and each
saved its report. The rings never ran dry (UND 0), and no report shows a lost or refused read. Seconds are stream blocks
times 512 bytes at 176,400 bytes a second.

| # | Disc | Reader | Music streamed |
|---:|---|---|---:|
| 1 | Tokyo Xtreme Racer (U) | `9b45e89e94cc` | 9 s |
| 2 | TrickStyle (U) | `9b45e89e94cc` | 133 s |
| 3 | Hydro Thunder (E) | `1b8a1fb3dd39` | 124 s |
| 4 | Speed Devils (U) | `4f931ddd3515` | 169 s, 2 plays |
| 5 | Marionette Handler (J) | `f82e93563063` | 52 s, 5 plays |
| 6 | Cleopatra Fortune (J) | `2109d2a0ef78` | 93 s |
| 7 | 4 Wheel Thunder (U) | `1897440c59f4` | 111 s |
| 8 | Incoming (U) | `4f931ddd3515` | 183 s |
| 9 | Yamazaki (J) | `091554d03891` | 76 s, 12 plays |
| 10 | Jet Coaster Dream 2 (J) | `4f931ddd3515` | 37 s |
| 11 | Freestyle Scooter (E) | `4f931ddd3515` | 74 s |
| 12 | Stunt GP (E) | `4f931ddd3515` | 67 s |
| 13 | Expendable (J) | `4f931ddd3515` | 142 s |
| 14 | L.O.L. (J) | `1897440c59f4` | 133 s |
| 15 | Seventh Cross Evolution (U) | `f82e93563063` | 6 s, one play |
| 16 | Looney Tunes Space Race (E) | `5708ddc599b8` | 99 s |

- **The owner:** no other issues. Hydro Thunder had "brief flashes of white during loading screens but was otherwise
  okay"; the cause was not looked for.
- **17 Star Gladiator 2 (J) and 18 Plasma Sword (U)**, both on `9279b5b7d51b`: stop at the Capcom logo. Star Gladiator 2
  "no longer hangs in the warning screen for 5 minutes". Plasma Sword's new copy of track 3 was accepted.
- **Plasma Sword (U), second launch, report saved** (slot 40). The owner: it "gets into and gets past bootstrap 2 veeeery
  slowly. It freezes right at the end of the Capcom logo screen."
  - A and B are equal: PC `8C8B65B4`, PR 0, SR `600000F1`, SP `8C00F1B4`, N 7E, LBA 7FA39. The game stands.
  - That PC is in the controller server, so it is not the main program's place. The reader looks for an interrupted
    program with no interrupt level masked, and found none [code]. So the main program probably stands with a level masked
    [inference].
  - S: `8C8D2BBE 8C8D2C9A 8C8E48FA 8C8D0240 8C8D0290 8C0210E2`. The third is in the SDK's interrupt entry (`8C8E4848`), and
    the first two follow from it [inference]. What it interrupted is then `8C8D0240`, called from `8C8D0290`, called from
    `8C0210E2`, which is in the logo's own program `CAP_LOGO.BIN`.
  - LBA 522809 with 3 sectors is the last piece of the logo's tune, `CAPCOM.ADX` (522671, 286,938 bytes). It ended without
    an error, and no sector failed twice (`CD E` ST 0). So it is not a disc read that hangs, and it is before the 5.5 MB
    load after the logo.
  - Read since, from the owner's files: the logo's last model most likely got no memory, a few hundred bytes short.
    [Diagnosis and fix, built since](cdda-sg2-logo-memory.md). The trial's launch is not needed for it.
- **4 Speed Devils (U)** "worked just fine". **Speed Devils Online (U)**, T17718N, was run first by mistake; it was to
  wait. It stopped on `FAULT CODE 00000100` with no saved report:
  - EXPECT `8C30A1C0` is where its reader block starts in the study's PC run. GAME PR `8C006B3E`, R14 `8C0050D4`, R13 8,
    R12 `8C2B0D70`, R11 `8C269080`, R10 `8C006C3E`, R9 `8C31BA40`, R8 2, SP `8C007F7C`; HEAP RESTARTS 0; page 1 FROM
    `8C2B1180`, all zeros; page 2 LINE NOT IN RAM `00000000`.
  - An SP that starts with `8C007F` is a refused disc read. The [study](cdda-speed-devils-online-study.md) (6, 9.8)
    expects just this when a picture or a sound table gets no room. The page does not say which, and a failed card read
    ends on the same page. The disc's files (9.5) tell. The known fix is option E; it is not built.

## On the console, round 2 (26 December 2026)

K-UI `e842d183f6c4` in every launch. [Files](evidence/cdda-fixes-delivery/console-2026-12-26-round-2/). **11 of the 18 discs
play with CD music,** one runs silent (Fire Pro Wrestling D), three stop (both Roadsters, Speed Devils Europe), one stops at
the logo as expected (Plasma Sword Europe, on the old reader M), and two have no launch in the files:
34 Incoming (Europe), and 36, the Star Gladiator 2 trial, which was to be skipped. In the 11 the rings never ran dry (UND 0) and no read was lost or refused.

| Disc | Reader | Music streamed |
|---|---|---:|
| 4 Wheel Thunder (E) | `1897440c59f4` | 123 s |
| Centipede (U) | `1b8a1fb3dd39` | 110 s |
| Fire Pro Wrestling D (J) | `9b45e89e94cc` | **0 s, 2 plays asked** |
| Hydro Thunder (U) | `1b8a1fb3dd39` | 98 s |
| Plasma Sword (E) | `9279b5b7d51b` | none, stands at the logo |
| Roadsters (E), Roadsters (U) | `1b8a1fb3dd39` | no report |
| Shutokou Battle (J) | `9b45e89e94cc` | 8 s |
| Shutokou Battle trial (J) | `2d1c156bc592` | 47 s |
| Speed Devils (E) | `4f931ddd3515` | no report |
| Speed Devils (J) | `4f931ddd3515` | 52 s |
| Test Drive V-Rally (U) | `597176e37754` | 192 s |
| Tokyo Highway Challenge (E) | `9b45e89e94cc` | 16 s |
| Rogue Spear (E) | `1a35e65b2b25` | 6 s |
| TrickStyle (E) | `9b45e89e94cc` | 87 s |
| V-Rally 2 (E) | `597176e37754` | 45 s |

- **Fire Pro Wrestling D (J): no CD music,** which the owner did not mention. The game asked for two tracks. The output says
  "records prove nothing (the split leaves no two stream ports)", driver MANATEE 2. That is the silence of Coaster Works
  and Boku no Tennis, for which [the port split](cdda-stream-ports-spec.md) was built, run and accepted on 12 December. It
  goes by a list of discs, and this one is not in it [inference: its reader ran without a split].
- **Speed Devils (U, J), the slow loading: a lead.** In both, all 134 and 181 streams began *without* the reader's helper
  timer: `CD T ON 0`, "not taken again: TMU1 and TMU2". The game runs both spare timers itself. The other discs here had
  one for every stream but Centipede (1 of 279). Speed Devils (U) also opened only 2 read-ahead windows. That the missing
  timer makes the loading slow is an [inference]; nothing here times a load.
- **Plasma Sword (E)** was launched on the old reader. A and B are equal: PC `8C8B77F8`, LBA 7FA37, in the same place of the
  logo as the US disc. [The logo's memory](cdda-sg2-logo-memory.md) had expected it.
- **Roadsters, both versions** ("RC7" is the US disc's own title in its header): "still crashes and reboots right after the initial
  loading screen. The one listed as Roadsters RC7 also looks like it's having a real hard time loading (slow frames
  looking at the initial credits)." No stop page was reported.
  - The place and the slow logos are those of 15 December. By [the study](cdda-sound-memory-games-study.md) (8.4, 4.2), a
    reboot with no page on this reader is no longer the game's own way out. It is a CPU fault with exceptions blocked, in
    the reader's code or in the game's own interrupt code [inference]. The next step is a diagnosis; no second launch.
- **Hydro Thunder, a video of its loading screen** (E or US was not said). The owner: it "otherwise works and plays fine",
  and "it is like that transitioning menus too - basically wherever the game needs to load the next screen".
  - Seen, 11.7 s at 24 frames a second: the loading picture stands whole for about 9 s with single wrong frames 0.4 to
    2.7 s apart, then wrong frames follow each other until the race appears. A wrong frame is black, dark, or white.
    In several, a strip at the top still shows the right picture and everything below it is black or white.
  - So the video output changes to another picture partway down the screen and back a frame later [inference]. The
    text and the picture themselves are never damaged. That is not what a wrong disc read looks like [inference].
  - Asked whether the game did this from its own disc: "It did not do that, no." So it most likely comes with K-UI's
    reader [inference]. How is not known.
- **23 Test Drive V-Rally (US), with a 20 s video:** "music didn't seem to start until i changed the volume. It also had
  some weird visual glitches at the top of the screen in the menus."
  - The music: [the study](cdda-v-rally-study.md) (7.7) had expected this of a game whose own music volume starts low,
    as in Spec Ops. The report fits: one play, 192 s streamed, the ring never dry. When the volume was changed is not in it.
  - Seen: a bar over the full width of the picture's top edge. Solid white on "Game mode", light with fine stripes on
    "Time trial", faint on "Cars". It stays, alone, while the menu fades to black. Not seen on the loading pictures or in the race.
  - **CD music Off:** "Turning CD music off does not fix this issue." The six numbers of the memory change are then not
    written, so they are not the cause. Most likely the game leaves those lines undrawn and a TV was meant to hide
    them [inference]; the real disc was not compared.
- **24 V-Rally 2 Expert Edition (Europe):** "has the same issue during the menu screen at both tops and bottom." No other
  fault was reported.
- **22 TrickStyle (Europe) and 25 Rogue Spear (Europe):** both "have the Pal screen issue (shifted 1/3 down)". No other
  fault was reported. It is [the known 50 Hz picture on a TV cable](pal-50hz-on-tv.md), and neither disc is in
  [the 60 Hz table](pal-60hz-tv-catalog.md).
- **26 Shutokou Battle trial (J):** "music was fine but then started glitching." When: "About 30 seconds when I
  started pressing the buttons to trigger the report page." The report has 47 s of music
  from one play, the ring never dry, no dropped key and no lost read. So nothing went wrong in the reader's music before
  the report, and the glitch most likely belongs to saving it [inference]. This also is the first time that sound
  driver 1.01.1d played with music here.
- **31 Speed Devils (Europe):** stopped on a reader page. Reader `4f931ddd3515`: FAULT CODE `00000046`, AT and VALUE
  `8CF71160`, EXPECT `8C376620`, RESULT 0; HEAP RESTARTS 0; FRAME `8C2FC490`, PR `8C0F81C6`, SR `600001F1`, COPY PR and
  SR 0. It came "right after bootstrap 2".
  - Code `46` comes only from the reader's checks as the game hands a controller request to the hardware [code]. The
    page does not say which of the four places. EXPECT is the reader's own block and right for this disc.
  - The game starts its controllers again at every change of the picture mode, and the European disc asks for its mode in
    its own way ([study](cdda-speed-devils-music-study.md)). A stop right after the bootstrap
    fits the first of these [inference]. That restart is the first place to look.
  **Likely cause found since:** a frame between the game's controller shutdown and restart ([page](cdda-speed-devils-pal-stop.md)).
- **Speed Devils (J)** "works fine though (though the loading screens of both working copies takes forever)": the US one
  too. `launch-timing.txt` does not cover loading inside a game.

## Delivery

- **ZIP:** `KUI-CD-Music-All-Fixes-25DEC2026-0439-CST-e842d183f6c4.zip`, 14,948,903 bytes, SHA-256
  `ceee0a638e8cd213125d96900905658d4821ef056d81ce601b9e955f87dfeb3f`. The archive is not in the repository; its README,
  inventory and hashes are [here](evidence/cdda-fixes-delivery/).
- **Inside:** `1-NEW/` with the K-UI and twelve reader files; `2-BACK/` with K-UI `9697e21d4a05`, the last one the
  owner's console has run, and the older file `m` that belongs to it.
- **Status:** sent to the owner on 25 December 2026. Both rounds have run.

## Not established

- Anything on a console.
- The 426 programs with Virtual VMU On or with CD music Off, exits to the console's menu, saves, and long play.
- Whether Speed Devils Online (US) has room for all of its pictures and sounds. If its files show that something does not
  fit, a further change is known (the study's option E) and waits for the owner's word.
- (Settled 26 December: Star Gladiator 2 and Plasma Sword stopped at the logo for want of memory. The next reader M,
  `38a776620a43`, [fixed it on the console](cdda-sg2-logo-memory.md#console-result-26-december-2026).)
- "Set CD music Off" is in every refusal text, but Freestyle Scooter and the five sound-memory discs stop with CD music
  Off as well.
