<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Quick CD music tests

You do not need to play Omikron, or any other game here, for hours. Start with the four games of the new build. After them, five short tests cover six more games, about three minutes each. Most of the other discs can be skipped.

The list covers 246 regular discs with one to three music tracks, plus the Windows CE discs of the same kind. **Corrected on 1 January 2027:** NFL Blitz 2000 and Arabian Nights failed on your console. So each game's own start was run on the PC, with our reader and without it, and the games that would fail were taken out. Four of them are back, with a build that should get them past their start.

## Test the new build first

These four games stopped at their start before. Use the newest K-UI, `de6b722b12a8`, from `KUI-Pack-Games-Automatic-01JAN2027-1932-CST-de6b722b12a8.zip`. It holds the fix, as does `e6383b4df9b7`, which came just before it. On the PC the games now get past that point. None got as far as its music there.

| # | Game | CRC-32 | Music on the disc | Quickest test |
| --- | --- | --- | --- | --- |
| 1 | NFL Blitz 2000 (US, T-9703N), V2.000 or V1.002 | `8781A65E` or `3209E0DF` | 1 track, 11 min | A minute at the title, main menu, then a kickoff |
| 2 | Prince of Persia: Arabian Nights (US, T41405N V1.001) | `2555B9C2` | 1 track, 32 min | A minute at the title, then the first level |
| 3 | NFL Blitz 2001 (US, T9712N V1.001) | `247C466E` | 1 track, 34 min | The same as NFL Blitz 2000 |
| 4 | Record of Lodoss War (Japan, T27903M V1.001) | `55D54262` | 1 track, 84 s | The opening, the title, then start a game |

- **Settings:** as for regular games below, with RAM patches Off.
- **Look for:** does it start, are the voices and sound effects right, and where is there music? Single wrong frames while a screen loads are a known fault of this fix.
- **Before you stop:** hold L+R+A+B+X+Y until REPORT SAVED TO SD.
- **Also fixed:** the European NFL Blitz 2000 (T-9703D-50 V1.006, `F58D2338`), if you want to try it.

## How to run a test

1. Regular games: GDI in the SCI card slot, Background loading **On - New (X)**, CD music **On**. These games are not on by default, so set it by hand.
2. Windows CE games: use the same K-UI, `de6b722b12a8`, and set CD music **On**. NFL Quarterback Club needs its two music files in `KUI/apps/games`, `ce-cdda-3bc1b35610c9.kui` and `ce-cdda-70202952058f.kui`. They came with the Windows CE package of 28 December. Do not copy that whole package again, because it would put an older K-UI back.
3. Stop after three minutes. Write down where music started, or "none by the first match". Silence is not a failure on its own, because several of these places are guesses.

## Then test these

Each of these asks for its music: its program contains a call that plays a CD track. The last column says what the PC check of its start found. That is still no proof for the console.

| # | Game | Music on the disc | Quickest test | Will it start? |
| --- | --- | --- | --- | --- |
| 1 | Memories Off Complete (Japan, T19702M) | 2 tracks, 6 min | Leave the title alone for two minutes, then start. The songs may be the opening and ending (guess). | Yes, on the PC: its first screens run the same with our reader as without it |
| 2 | Prismaticallization (Japan, T22002M) | 1 track, 95 s, asked for once without a loop | Let the opening run. Opening song is a guess. | Yes, on the PC: the same |
| 3 | Magic: The Gathering (Japan, HDR-0116) | 2 tracks, 6 min | Opening, title, first duel. Place unknown. | Yes, on the PC: the same |
| 4 | Pro Yakyu Team o Tsukurou (Japan, HDR-0022 V1.007) | 1 track, 4 min | Let the opening run, then start a new game. Place unknown. | Yes, on the PC, up to its logo. The next part of the program is in a file I don't have |
| 5 | NFL Quarterback Club 2000 and 2001 (US, Windows CE) | 1 track, 75 s each | Title, main menu, one kickoff. Place unknown. | 2000 ran on your console on 19 November, without CD music. 2001 was never run |

If a game shows a blue page, a photo is enough. If the screen stays black, hold L+R+A+B+X+Y for about three seconds, then send the report files.

**Do not run these until they are fixed**

| Game | What happens | Why |
| --- | --- | --- |
| NBA Showtime (US, Europe) | Blue page expected | It loads its sounds straight into the sound chip's memory, which our readers refuse. Its controller driver is a second problem |
| Soldier of Fortune (US, Europe) | Expected to stop at the start | It loads a second program over our reader |

- **Mr. Driller (Japan)** has no CD music for now. Its 14.5 MB block of memory does not fit beside our reader, so the new K-UI starts it with CD music Off and Background loading Off. I have not seen it run that way. If you try it, leave those two as K-UI shows them.
- **NBA Showtime** has no setting that helps. The readers refuse those reads also with CD music Off.
- The full explanation, and what was built, are in `docs/cdda-few-tracks-failures.md`.

**Other games**

- **Resident Evil 2 (US, Windows CE)** has its own test in your thread "Fix KISS and Resident Evil 2 freezes".
- **Japanese Windows CE games** have their own thread too, "Cover PAL and Japanese WinCE games". Six of them ask for their music and were never run: Hello Kitty Lovely Fruit Park, Hundred Swords, Undercover A.D. 2025 Kei, Net de Para, Space Griffon VF-9 and Biohazard 2.
- **Striker Pro 2000 (US)** also hands over to a second program, which I have not read. It should wait for the multi-game disc work.
- **Nasubi no Heya** locks up with music off too. **Tetris 4D** already played and is done.

## Omikron

**Skip it, with CD music Off.** The US and European programs are the same file. It contains no call to play a CD track, and the European disc sent no CD music command on your console on 22 November.

- The one track is 4:43. A [Bowie forum post](https://www.bowiestation.com/forums.php?action=viewtopic&topicid=1814&page=1) says "New Angels of Promise (Omikron)", also 4:43, was taken from the Dreamcast disc as an audio track, while the in-game music is stored as data.
- So the track looks like a bonus for a CD player. The Bowie concerts in the game should play without K-UI's CD music.

## Program files

Your eight ZIPs arrived complete. Every game I asked for was found, and none failed. The 82 images the tool could not read are homebrew, cheat discs and music CDs, none of them on the list.

Nothing more is needed from you now. Only Striker Pro 2000 would need two more files (`GAME.BIN` and `FRONT.BIN`), and that can wait.

## K-UI refuses these today

There is nothing to test until K-UI supports them.

| Game | Music | What is known |
| --- | --- | --- |
| Ready 2 Rumble Boxing (US, Europe, Japan) | 3 tracks, 5 min | All three regions ask, from many places. Best candidate for a fix. |
| Super Euro Soccer 2000 (Japan) | 3 tracks, 16 min | Asks. Same music length as Striker Pro 2000. |
| Sydney 2000 (US, Europe, Japan) | 2 tracks, 7 min | All regions ask, from about 12 screens. |
| Sega Worldwide Soccer 2000 and Euro Edition (Europe) | 2 tracks, 10 min; 1 track, 5 min | Both ask, from about 15 screens. Second-best candidate. |
| NBA Hoopz (US, Europe) | 1 track, 71 min | Asks. |
| Shenmue (all regions) | 3 tracks, 2.4 min on one disc; 2 tracks, 17 s on another | A [modder's guide](https://pastebin.com/cWt5D682) names tracks 4 and 5 on disc 3 as CD audio. My check could not tell where the program asks. |
| Pro Mahjong Kiwame D (Japan) | 1 track, 32 min | Asks. |
| Piacarrot 2.5, Konohana True Report, Motto Pro Yakyu, Pro Yakyu Team de Asobou and its Net version, Pro Yakyu Team o Tsukurou V1.014 (Japan) | 4 to 9 min each | All ask. |
| Sakatsuku 1 and 2 (Japan) | 1 track, 70 s | Ask only in the opening, before "press start". Shelved. |
| Power Jet Racing 2001, Dogu Senki Haoh, J-League Pro Soccer Club, Perpetual Blue (Japan) | 9 to 38 s | Ask, but there is little to hear. |
| Aero Dancing i, both versions (Japan) | 2.7 and 3.8 min | My check could not tell if they ask. |
| DreamOn and magazine discs, demos, Memories Off 2nd Making Disc, Web Browser 2.0 | 2 to 9 min | Not read. Low value. |

## Skip these

- **Filler tracks, 100 discs.** The same exact track length appears on many unrelated games, such as 6.0 s on 52 discs and 78.3 s on 37. Examples of the 78.3 s one: Spider-Man, Tony Hawk 1 and 2, Shadow Man, Slave Zero, Army Men, both Star Wars games, Alone in the Dark 4 and Evil Dead (all Europe), and Frogger 2 and Alien Front Online (US). This is a conclusion from the lengths, not from each program.
- **Programs that never ask, 34 discs.** New from your files: Fighting Force 2, NHL 2K (US), Fatal Fury: Mark of the Wolves (US), The Last Blade 2 (US) and Omikron (US and Europe). The others include Kanon, Close To, Yume no Tsubasa, Konohana 2, Space Channel 5, Rayblade, Garou, King of Fighters 2000 to 2002, NFL 2K, NHL 2K2, Winning Post 4 and Ecco (all Japanese releases).
- **Very likely the same, 2 discs.** Ecco (US, Europe) has exactly the same track length as the Japanese disc, which never asks.
- **Tracks of 13 seconds or less, 15 more discs.** There is no music to judge.
- **Windows CE programs that never ask.** Urban Chaos (US), StarLancer, Who Wants to Be a Millionaire, Maximum Pool, Atari Anniversary, Hoyle Casino, South Park: Chef's Luv Shack, Marionette Company 2, Miss Moonlight, Princess Maker, Nekoronde and Tomb Raider Chronicles.

## Stragglers

These are the open items outside the few-track group.

| Game | What is open | Quickest check |
| --- | --- | --- |
| Deep Fighter (US) | You marked it done, but mission music was not heard | At the audio menu, move the music slider; track 14 should start after one second. |
| Ducati World (US, Windows CE) | Music in the first race only | Two short races in a row. |
| Speed Devils Online (US) | Input lag | One race. Needs a fix first. |
| Speed Devils | Slow loading | Time one load. |
| Hydro Thunder | Flashes while loading | Watch one load. |
| TrickStyle and Rogue Spear (Europe, Windows CE) | 50 Hz picture | Look at the title screen. |
| Sega Extreme Sports (Europe) | Stopped at the start once | Start it three times. |
| Monaco Grand Prix (Europe) | Background loading Off | Start it once with that setting. |
| Vigilante 8: Second Battle, Vanishing Point, Disney Magical Racing | Lag | One race or fight each. Needs a fix first. |
| Nightmare Creatures II (US, Windows CE) | Never run; the European disc plays | Title and first level. |
| KISS Psycho Circus (US, Europe, Windows CE) | Both causes found on 1 January. The US disc runs out of memory beside the music reader. The European disc asks for a 50 Hz picture and quits | Nothing to test. Play the US disc with CD music Off. |
| Wild Metal (Windows CE) | Needs a different player | Nothing to test yet. |
| Demo and multi-game discs (Generator, DreamOn, magazines, Quake III Europe) | Wait for the multi-game disc work | Nothing to test yet. |
| Maken X (3 discs), Kitahe Photo Memories, Seimataisen | Ran and asked for no track | Skip. |
| What's Shenmue, Idol Janshi | Not worth a build | Skip. |

**On by default but never run, 16 copies.** Each has more than three tracks, so music should come early. Start each one, listen at the menu, then play one race or round, about two minutes. The ones marked * start the same on the PC with our reader as without it:

- **US:** Sega GT, Soul Fighter, Xtreme Sports, Kao the Kangaroo
- **Europe:** Wetrix+, ChuChu Rocket, Coaster Works, F1 World Grand Prix, Mr. Driller
- **Japan:** Bangai-O*, Sega Extreme Sports*, Sega GT trial version*, ChuChu Rocket*, ChuChu Rocket store version, F1 World Grand Prix II*, King of Fighters Dream Match 1999*

The 17th, Mr. Driller (Japan), now starts without CD music. The European one may have the same fault; I don't have its program. If it stays black, that is most likely the reason.

## A reader that plays a track on a button press

**It looks practical, but it would answer a smaller question than you want, so I would not build it yet.** Reading the program files answered "does this game ever play the track?" faster, for almost every game on the list.

- **How it would work:** K-UI's player already starts any range of the disc through one routine, and the test readers already watch for a button combination to save their report. A test version would call the first from the second.
- **What it would prove:** in that game, the track file is found, the card keeps up, and the music sounds right.
- **What it would not prove:** that the game asks at the right moment, sets the right volume, or pauses, loops and stops correctly.
- **Where it cannot help:** games K-UI refuses, and games that never ask, which includes Omikron.
- **Work:** my estimate is one short plan, one build and one console round. Room in the reader is the main risk, because only about 1,500 bytes are free in the everyday reader.
- **When it would pay off:** a game whose program asks, but only hours into play. I have not found one, also not in the programs you sent.

## What this rests on

- The disc catalog of 20 November (243 discs) and the US survey of 10 November, which adds Omikron, NBA Showtime and Soldier of Fortune (US).
- K-UI's start answers of 19 December, run again on 1 January for every program I have.
- A reading of 60 Japanese-market programs and the 32 regular discs you sent, on the PC and not on a console. Shenmue, Aero Dancing i and a few others could not be settled.
- For the corrected order: 39 programs, each run on the PC through its own start, with our reader and without it. Files I don't have read as zeros there, and nobody presses a button, so a later stop is still possible. The new build was checked the same way, on the PC only.
- Web pages were found through search only. My network blocks those sites, so I could not open the pages linked here and read only the search results.
- Another 13 discs have no recorded K-UI answer. They are in the full table with every disc: `docs/evidence/cdda-few-tracks-2027-01-01/few-tracks.tsv`.
