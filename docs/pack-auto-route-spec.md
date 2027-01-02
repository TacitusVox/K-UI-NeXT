<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, step D: K-UI chooses the reader by itself (spec)

Status: **third form, K-UI `3b35c985ca2e`, not run on a console yet**: every listed disc on
[the pack New reader](pack-new-spec.md), and Smash Pack on its own save card with every setting. The second form,
`d1fc94b852bd` ([evidence](evidence/pack-new-route/README.md)), cured the lag on DreamOn 4, but not in Sonic Adventure's
opening movie [console]. Sections 3 to 6 are written for that form; where they differ, the new spec holds.
The first form, `de6b722b12a8`, started its three discs, but play lagged ([evidence](evidence/pack-auto-route/README.md),
[study](pack-lag-study.md)). On 1 January the owner chose: demo discs and Smash Pack to the New reader now, then a New build
with Generator's sound rule.

The owner, 1 January 2027: "Let's see you handle multi pack games next, I suppose." It is step D of
[the layer 2 study](pack-layer2-study.md#7-proposed-steps), kept small for 3.0. It takes the rule of
[layer 1's round 1](pack-route-layer1-spec.md#4-round-1-k-ui-chooses-the-pack-route), written on Fable at max in December,
with the changes of section 5. Written and built on Opus 5.6 at high. **No independent review was run.**

Tags: [console] an owner's result; [record] earlier docs; [code]; [design]; [inference].

## 1. In short

- A disc whose first program starts others fails on a reader that keeps part of the game's memory. That is what the usual
  settings give many of them, so the owner had to set Background loading Off and CD music Off for each [console, record].
- K-UI now knows these discs by product number. With Background loading New (X) it starts a demo disc on the **standalone
  New reader**, whatever CD music says; otherwise, and for Generator's kind, on the **pack reader**. No saved setting changes.
- **Sega Smash Pack** takes its own reader with Virtual VMU On, and is a demo disc to K-UI with it Off.
- The route is behind the build switch `GUI_PACK_ROUTE`, 1 by default since the owner accepted it on 1 January 2027.
- No reader is changed. One file is new on the card.

## 2. The pack reader

`KUI/apps/games/retail-native-foreground.kui`, build `9e2427c951f6`, 73,728 bytes, payload CRC32 `6A38D18E`, SHA-256
`72c1e170155ca171c317d324c3ccaae0f1f8880b33ccf81bc59981ece3c57b78`. It is the reader of
[11 December](pack-sound-memory-dma-spec.md) and lies wholly below the games. Rebuilt from its own source it gives the same
bytes [count]; [the file](evidence/pack-auto-route/retail-native-foreground-9e2427c951f6.kui) is that build.

The owner has it on the card as `retail-physical.kui`, put there by hand. The release's file of that name is another build,
without the two abilities pack discs need. A name of its own gives every card the pack reader, and leaves the release's
Standard reader alone.

## 3. The discs

The list is `src/core/pack_route.c`. It compares IP.BIN's product number, and nothing is read from the disc for it.

| Group | Discs | Why listed |
|---|---|---|
| Menus of demos | DreamOn 1 to 22 and its bundles; Dreamcast Express 1 to 7 and Extra; Dream Preview 0 to 8; Dreamcast Magazine GD Vol. 1 to 11 but not 3; the Fur Fighters and Dead or Alive 2 disc | By their titles and the survey's files [record] |
| The same, with Generator's start-up program | Generator Vol. 1 (J, U) and 2; Official Sega Dreamcast Magazine 1 to 11 | Need the sound-memory rule. Generator 2 and the magazine's are taken to be the same [inference] |
| A game of several programs | Sengoku Turb F.I.D. | Its menu entries stop on the CD music reader [console] |
| A demo behind a launcher | The Rush 2049 and Demolition Racer demos | The survey's reader choice [record] |
| Its own ways with New (X) kept | Quake III Arena (US): steps B and C. With Background loading Off or Legacy it takes the pack reader | [console] |
| A game behind a launcher | Rogue Spear (US), ESPN NBA 2Night (US), Striker Pro 2000 (US), UEFA Striker (Europe), Quake III Arena (Europe), Resident Evil 3 (French and Spanish) | The everyday New reader knows the launcher, and the game is then loaded over that reader ([study](stragglers-for-3.0-study.md), section 4). Not run on a console yet |

**Run on a console with this reader:** Generator (US), Quake III (US) and King of Fighters [console]. DreamOn 4 and Dorimaga
GD Vol. 1 (`6107140`) ran on the build before it, which differs in the sound-memory rule and the placement [record]. Every
other disc is an inference.

Not listed: Unreal Tournament (US), Looney Tunes Space Race and Le Mans. K-UI gives their launchers the
stand-alone New reader, which also lies below the games; Unreal Tournament plays that way [console]. Visual Park, and every
disc of a single program. Taken off after the first form, as no console has run them: Quake III Arena (E), Striker Pro 2000 and
NBA 2Night, which are back since the stragglers' build ([record](stragglers-for-3.0-build.md)), and GD Vol. 3, whose number
Vol. 2-2, one large program, has too.

## 4. The rule

In `src/apps/games_pack_route.inc`, asked once the disc's own data is read, and only for a plain native GDI on SCI with RAM
patches Off and the original boot encoding:

1. Smash Pack with Virtual VMU On: the launch goes on as with Background loading and CD music Off, which picks its own
   modules. With it Off: rule 2.
2. A listed disc of the first, third or fourth kind with New (X): the launch goes on as New (X) with CD music Off, and K-UI
   takes the standalone New reader, also where the combined one would take the program. It reads the first program once and
   looks for the system library table that reader needs. Without the table, or without the reader's file: rule 3.
3. Any other listed disc, or Background loading Off or Legacy: if the pack reader's file is on the card, the launch goes on as
   with both settings Off, on that file. If not, K-UI launches as the settings say and notes it in the log.

A listed disc whose tracks and up to 3 data pieces need more than 64 slots (Rogue Spear (US), 98 tracks) fits neither pack reader: with New (X) it takes the standalone
New reader, 128 slots; without it, or without that file, it starts as its settings say
([record](stragglers-for-3.0-build.md#rogue-spear-us-98-tracks)).

"Goes on as" is literal: the preparation stops and starts again with the chosen options, so every later check sees what it
launches. The launch report
names the reader: `Background New (X) for a pack disc (chosen by K-UI)` or `Pack reader (chosen by K-UI)`.

## 5. Changes against layer 1's round 1

| There | Here | Why |
|---|---|---|
| Recognise the launcher by `GINXFER.BIN`, `GINSU.INI` and a small boot file | A list of product numbers | The PAL and Japanese menus have no such shape, and full games keep the transfer program; the whole library is known by number |
| Discs without that shape get a hint in the log | They are on the list | The owner wants no special setup |
| Smash Pack refuses with wrong settings | It never refuses | With Virtual VMU Off its Genesis games start on a plain reader [console, 5 November] |
| A map too large for 64 slots starts as before | It is refused, with the reader's reason | The reader in the game's memory would not run it either |

## 6. What the owner gives up, and limits

- No CD music on a listed disc. On the pack reader no reading ahead either, and play lags [console].
- Saves go to a real VMU.
- A demo made with Windows CE probably does not start: this is a native reader [inference; the survey says Generator 2 has
  some].
- RAM patches On keeps today's behaviour.
- Leaving a demo for the disc's menu may end on a page instead.

Since the third form: New (X) takes `retail-native-pack.kui`, Generator's kind included. Without that file, standalone New
for the others and the pack reader for Generator's kind. Smash Pack has its own save card whatever the Virtual VMU setting
says (the owner's choice, 1 January 2027); only without `retail-smash-menu.kui` is it a demo disc.

## 7. Checks and the console round

- `tests/test_pack_route.c`: the list, near misses, and each condition.
- `tests/test_games_pack_auto_route.py`: the real launcher on FAT32 and exFAT with the delivered reader file: a menu disc
  under all five settings with Virtual VMU Off and On; a program New does not know; missing files; games that are not listed;
  Quake III (US); Smash Pack; the switch off.
- The older launch tests, the K-UI lines check and the reader-inputs record.

The console round: Dream On Collection 4 and Smash Pack with Virtual VMU Off, both on New (X), and one ordinary
game.
