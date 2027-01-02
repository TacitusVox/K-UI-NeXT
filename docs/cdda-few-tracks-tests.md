<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Quick CD music tests

You do not need to play Omikron, or any other game here, for hours. **The five games that got a fix on 1 January all work.** Three short tests are left, a few minutes each. Most of the other discs can be skipped.

The list covers 246 regular discs with one to three music tracks, plus the Windows CE discs of the same kind. **Corrected on the evening of 1 January 2027:** I had written that every game here asks for its music. Lodoss War never does. So I checked in every program I have what leads to the music, and two games moved to the end of the list.

## Done: NBA Showtime, NFL Blitz, Arabian Nights and Lodoss War

You ran these five on 1 January, and all of them work. The seconds come from your reports, up to the moment you saved them.

| Game | Music from the CD track |
| --- | --- |
| NBA Showtime (US) | 49 s in 35 short pieces, no dropout. They look like the announcer, not the songs |
| Prince of Persia: Arabian Nights (US) | 204 s, no dropout, still playing |
| NFL Blitz 2001 (US) | 18 s in eight short pieces, no dropout |
| NFL Blitz 2000 (US, V1.002) | 2 s in one piece, no dropout |
| Record of Lodoss War (Japan) | None. The game never asks for its track, so the music in it comes from its own files |

- **Keep** Background loading on New (X) and CD music On for these games. K-UI `4c01e6aa9a88`, from the stragglers' round 1, starts them with CD music Off too, without the sound from their CD track. Older ones stop at the start.
- **On by default:** K-UI starts the NFL Blitz games, Arabian Nights and Lodoss War that way since `d1fc94b852bd`. NBA Showtime since `a70a9d79a899`.
- **Not run:** NBA Showtime (Europe, T-9706D-50 V1.001), NFL Blitz 2000 V2.000 (US, `8781A65E`) and NFL Blitz 2000 (Europe, T-9703D-50 V1.006, `F58D2338`). They have the same fixes. The title and a few minutes of play are enough, if you want to try them.

## Test these next

Where a place is named, it was read from the game's program. That is still no proof for the console.

| # | Game | Music on the disc | Quickest test | What is known |
| --- | --- | --- | --- | --- |
| 1 | Memories Off Complete (Japan, T19702M) | 2 tracks, 6 min | In the main menu, open the third entry (extras), then its second item (the BGM test). Press Up once, then A. For the other track, press Up again, then A. | About one minute. Only this screen plays the CD tracks. They are the last two of its 18 pieces |
| 2 | Prismaticallization (Japan, T22002M) | 1 track, 95 s, once without a loop | Let the opening run, then start a game. | Its story script starts the track. The opening song is a guess |
| 3 | NFL Quarterback Club 2000 and 2001 (US, Windows CE) | 1 track, 75 s each | Title, main menu, one kickoff. Place unknown. | 2000 ran on your console on 19 November, without CD music. 2001 was never run |

**Last, because they may stay silent:** Magic: The Gathering (Japan, HDR-0116) and Pro Yakyu Team o Tsukurou (Japan, HDR-0022 V1.007). Both hold the call, but nothing in the part of the program that I have leads to it. The rest is in files I don't have. Run each for three minutes and save the report. It tells whether the game ever asked.

On the PC, Memories Off, Prismaticallization, Magic and Pro Yakyu start the same with our reader as without it, Pro Yakyu only up to its logo.

## How to run a test

1. Regular games: GDI in the SCI card slot, Background loading **On - New (X)**, CD music **On**. These games are not on by default, so set it by hand. Any K-UI since `e6383b4df9b7` will do.
2. Windows CE games: use the same K-UI and set CD music **On**. NFL Quarterback Club needs its two music files in `KUI/apps/games`, `ce-cdda-3bc1b35610c9.kui` and `ce-cdda-70202952058f.kui`. They came with the Windows CE package of 28 December. Do not copy that whole package again, because it would put an older K-UI back.
3. Stop after three minutes. Write down where music started, or "none by the first match". Silence is not a failure on its own, because some of these places are guesses.
4. Before you stop, hold L+R+A+B+X+Y until REPORT SAVED TO SD. The report shows whether the game asked for its music.

If a game shows a blue page, a photo is enough. If the screen stays black, hold L+R+A+B+X+Y for about three seconds, then send the report files.

**Do not run this one until it is fixed**

| Game | What happens | Why |
| --- | --- | --- |
| Soldier of Fortune (US, Europe) | Expected to stop at the start | It loads a second program over our reader |

- **Mr. Driller (Japan)** has no CD music for now. Its 14.5 MB block of memory does not fit beside our reader, so the new K-UI starts it with CD music Off and Background loading Off. I have not seen it run that way. If you try it, leave those two as K-UI shows them.
- The full explanation, and what was built, are in `docs/cdda-few-tracks-failures.md` and `docs/cdda-nba-showtime.md`.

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

## What to fix next

NBA Showtime was the first on this list and works now. Your thread "Study straggler games for 3.0" is building the next ones.

1. **First:** Ready 2 Rumble Boxing, with five minutes of music on six discs, and Sydney 2000.
2. **Then:** NBA Hoopz and Sega Worldwide Soccer 2000.

## K-UI refuses these today

There is nothing to test until K-UI supports them.

| Game | Music | What is known |
| --- | --- | --- |
| Ready 2 Rumble Boxing (US, Europe, Japan) | 3 tracks, 5 min | All three regions ask, from many places. Being built for 3.0. |
| Super Euro Soccer 2000 (Japan) | 3 tracks, 16 min | Asks. Same music length as Striker Pro 2000. Some of its data lies inside its free memory, so there is no quick fix. |
| Sydney 2000 (US, Europe, Japan) | 2 tracks, 7 min | All regions ask, from about 12 screens. Being built for 3.0. |
| Sega Worldwide Soccer 2000 and Euro Edition (Europe) | 2 tracks, 10 min; 1 track, 5 min | Both ask, from about 15 screens. Next in line after Ready 2 Rumble and Sydney 2000. |
| NBA Hoopz (US, Europe) | 1 track, 71 min | Asks. Next in line after Ready 2 Rumble and Sydney 2000. |
| Shenmue (all regions) | 3 tracks, 2.4 min on one disc; 2 tracks, 17 s on another | A [modder's guide](https://pastebin.com/cWt5D682) names tracks 4 and 5 on disc 3 as CD audio. My check could not tell where the program asks. |
| Pro Mahjong Kiwame D (Japan) | 1 track, 32 min | Asks. |
| Piacarrot 2.5, Konohana True Report (Japan) | 9 and 4 min | Both can ask, from a story script. |
| Motto Pro Yakyu, Pro Yakyu Team de Asobou and its Net version, Pro Yakyu Team o Tsukurou V1.014 (Japan) | 4 min each | Not settled. They hold the call, but nothing in the part I have leads to it. |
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
| Vigilante 8: Second Battle, Vanishing Point, Disney Magical Racing, Sega GT (US, a little) | Lag | One race or fight each. Needs a fix first. |
| Nightmare Creatures II (US, Windows CE) | Never run; the European disc plays | Title and first level. |
| KISS Psycho Circus (US, Europe, Windows CE) | Both causes found on 1 January. The US disc runs out of memory beside the music reader. The European disc asks for a 50 Hz picture and quits | Nothing to test. Play the US disc with CD music Off. |
| Wild Metal (Windows CE) | Needs a different player | Nothing to test yet. |
| Demo and multi-game discs (Generator, DreamOn, magazines, Quake III Europe) | Wait for the multi-game disc work | Nothing to test yet. |
| Maken X (3 discs), Kitahe Photo Memories, Seimataisen | Ran and asked for no track | Skip. |
| What's Shenmue, Idol Janshi | Not worth a build | Skip. |

**Done late on 1 January:** the four US games that were on by default but had never run. All of them play with music, and none had a dropout.

| Game | CD music up to your report |
| --- | --- |
| Sega GT (US) | 54 s. Your thread "Find the lag in Vanishing Point" looks at the small lag |
| Soul Fighter (US) | 186 s |
| Xtreme Sports (US) | 127 s. The music stood aside five times, about two seconds each, while the game used its sound channels |
| Kao the Kangaroo (US) | 110 s |

**On by default but never run, 12 copies.** Each has more than three tracks, so music should come early. Start each one, listen at the menu, then play one race or round, about two minutes. The ones marked * start the same on the PC with our reader as without it:

- **Europe:** Wetrix+, ChuChu Rocket, Coaster Works, F1 World Grand Prix, Mr. Driller
- **Japan:** Bangai-O*, Sega Extreme Sports*, Sega GT trial version*, ChuChu Rocket*, ChuChu Rocket store version, F1 World Grand Prix II*, King of Fighters Dream Match 1999*

One more, Mr. Driller (Japan), now starts without CD music. The European one may have the same fault; I don't have its program. If it stays black, that is most likely the reason.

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
- Since the evening of 1 January, also a check of what leads to the music in each program. My first reading only looked for the call itself. That was too little for Lodoss War, where nothing uses it. The new check does not show how far into a game the place is.
- For the corrected order: 39 programs, each run on the PC through its own start, with our reader and without it. Files I don't have read as zeros there, and nobody presses a button, so a later stop is still possible. Both new builds were checked the same way, and then ran on your console.
- Web pages were found through search only. My network blocks those sites, so I could not open the pages linked here and read only the search results.
- Another 13 discs have no recorded K-UI answer. They are in the full table with every disc: `docs/evidence/cdda-few-tracks-2027-01-01/few-tracks.tsv`.
