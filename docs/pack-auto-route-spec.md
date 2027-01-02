<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Pack discs, step D: K-UI chooses the reader by itself (spec)

Status: **delivered as K-UI `de6b722b12a8`, not run on a console yet** ([evidence](evidence/pack-auto-route/README.md)).

The owner, 1 January 2027: "Let's see you handle multi pack games next, I suppose." It is step D of
[the layer 2 study](pack-layer2-study.md#7-proposed-steps), kept small for 3.0. It takes the rule of
[layer 1's round 1](pack-route-layer1-spec.md#4-round-1-k-ui-chooses-the-pack-route), written on Fable at max in December,
with the changes of section 5. Written and built on Opus 5.6 at high. **No independent review was run.**

Tags: [console] an owner's result; [record] earlier docs; [code]; [design]; [inference].

## 1. In short

- A disc whose first program starts others fails on a reader that keeps part of the game's memory. That is what the usual
  settings give many of them, so the owner had to set Background loading Off and CD music Off for each [console, record].
- K-UI now knows these discs by product number and starts them on the **pack reader**, whatever Background loading and CD
  music say. No saved setting changes.
- **Sega Smash Pack** takes its own reader in the same way. It needs Virtual VMU On; with it Off, K-UI says so.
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
| Menus of demos | DreamOn 1 to 22 and its bundles; Generator Vol. 1 (J, U) and 2; Official Sega Dreamcast Magazine 1 to 11; Dreamcast Express 1 to 7 and Extra; Dream Preview 0 to 8; Dreamcast Magazine GD Vol. 1 to 11; the Fur Fighters and Dead or Alive 2 disc | By their titles and the survey's files [record] |
| A game of several programs | Sengoku Turb F.I.D. | Its menu entries stop on a New reader [console] |
| One game behind a launcher, for which K-UI would choose a reader in the game's memory | Quake III Arena (E), Striker Pro 2000, NBA 2Night, the Rush 2049 demo, Demolition Racer's demo | The survey's reader choice [record]; that they fail today is an inference |
| Its own ways with New (X) kept | Quake III Arena (US): steps B and C. With Background loading Off or Legacy it takes the pack reader | [console] |

**Run on a console with this reader:** Generator (US), Quake III (US) and King of Fighters [console]. DreamOn 4 and Dorimaga
GD Vol. 1 (`6107140`) ran on the build before it, which differs in the sound-memory rule and the placement [record]. Every
other disc is an inference.

Not listed: Unreal Tournament (US), Looney Tunes Space Race, Rogue Spear and Le Mans. K-UI gives their launchers the
stand-alone New reader, which also lies below the games; Unreal Tournament plays that way [console]. Visual Park, and every
disc of a single program.

## 4. The rule

In `src/apps/games_pack_route.inc`, asked once the disc's own data is read, and only for a plain native GDI on SCI with RAM
patches Off and the original boot encoding:

1. Smash Pack, with its menu reader in K-UI or on the card: Virtual VMU Off refuses with the reason. Otherwise, with
   Background loading or CD music not Off, the launch goes on as with both Off.
2. A listed disc, except Quake III (US) as above: if the pack reader's file is on the card, the launch goes on as with both
   settings Off, on that file. If the file is missing, K-UI launches as before and says so in the log.

"Goes on as" is literal: the preparation stops and starts again as a Standard launch, so every later check sees what it
launches. The launch report names the reader `Pack reader (chosen by K-UI)`.

## 5. Changes against layer 1's round 1

| There | Here | Why |
|---|---|---|
| Recognise the launcher by `GINXFER.BIN`, `GINSU.INI` and a small boot file | A list of product numbers | The PAL and Japanese menus have no such shape, and full games keep the transfer program; the whole library is known by number |
| Discs without that shape get a hint in the log | They are on the list | The owner wants no special setup |
| Smash Pack refuses with wrong settings | Only Virtual VMU Off refuses | The same |
| A map too large for 64 slots starts as before | It is refused, with the reader's reason | The reader in the game's memory would not run it either |

## 6. What the owner gives up, and limits

- No CD music on a listed disc, and no reading ahead: "With background loader off, though, it was kind of laggy/slow"
  [console, 11 December].
- Saves go to a real VMU.
- A demo made with Windows CE probably does not start: this is a native reader [inference; the survey says Generator 2 has
  some].
- RAM patches On keeps today's behaviour.
- Leaving a demo for the disc's menu may end on a page instead.

Faster later, not in 3.0: the stand-alone New reader for these discs. It would need the sound-memory rule, and it loses its
interrupt after the first hand-over unless each disc gets step B's row.

## 7. Checks and the console round

- `tests/test_pack_route.c`: the list, near misses, and each condition.
- `tests/test_games_pack_auto_route.py`: the real launcher on FAT32 and exFAT with the delivered reader file: a menu disc
  gives the same launch under all five settings with Virtual VMU Off and On; without the file, and for an ordinary game,
  nothing changes; Quake III (US) keeps its ways; Smash Pack.
- The older launch tests, the K-UI lines check and the reader-inputs record.

The console round: DreamOn or Generator and Smash Pack with the usual settings (New (X), CD music On), and one ordinary
game.
