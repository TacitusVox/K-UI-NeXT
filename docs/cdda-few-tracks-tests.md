<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Quick CD music tests

You do not need to play Omikron, or any other game here, for hours. Five short tests cover six games, about three minutes each. Most of the other discs can be skipped.

The list covers 246 regular discs with one to three music tracks, plus the Windows CE discs of the same kind. **Corrected on 1 January 2027:** NFL Blitz 2000 and Arabian Nights failed on your console, so the list was checked again and the games that would fail the same way were taken out.

## How to run a test

1. Regular games: GDI in the SCI card slot, Background loading **On - New (X)**, CD music **On**. These games are not on by default, so set it by hand.
2. Windows CE games: use the test package of 28 December (`KUI-WinCE-CD-Music-Report-Saving-28DEC2026-2029-CST-fd3df5a0f801.zip`) and CD music **On**. Check that the setting stayed before you start; the settings list was full at 128 games.
3. Stop after three minutes. Write down where music started, or "none by the first match". Silence is not a failure on its own, because several of these places are guesses.

## Test these first

"Asks" means the game's program contains a call that plays a CD track. K-UI starting a game does not prove that the game runs. The last column says what the PC check of each game's start found.

| # | Game | Music on the disc | Quickest test | Will it start? |
| --- | --- | --- | --- | --- |
| 1 | Memories Off Complete (Japan, T19702M) | 2 tracks, 6 min | Leave the title alone for two minutes, then start. The songs may be the opening and ending (guess). | Runs through its first screens on the PC |
| 2 | Prismaticallization (Japan, T22002M) | 1 track, 95 s, asked for once without a loop | Let the opening run. Opening song is a guess. | Runs through its first screens on the PC |
| 3 | Magic: The Gathering (Japan, HDR-0116) | 2 tracks, 6 min | Opening, title, first duel. Place unknown. | No problem seen, but the PC run ends early |
| 4 | Pro Yakyu Team o Tsukurou (Japan, HDR-0022 V1.007) | 1 track, 4 min | Let the opening run, then start a new game. Place unknown. | Not known; the PC run ends too early |
| 5 | NFL Quarterback Club 2000 and 2001 (US, Windows CE) | 1 track, 75 s each | Title, main menu, one kickoff. Place unknown. | Not checked; Windows CE games use other readers |

If a game shows a blue page, a photo is enough. If the screen stays black, hold L+R+A+B+X+Y for about three seconds, then send the report files.

**Do not run these until they are fixed**

| Game | What happens | Why |
| --- | --- | --- |
| NFL Blitz 2000 (US, Europe) | Blue page at the start, seen on both US versions on 1 January | It loads its sounds straight into the sound chip's memory, which our readers refuse |
| Arabian Nights (US) | Black screen at the start, seen on 1 January | Beside our reader, its 8 MB block of memory is 5 KB too big. The sound problem comes after that |
| NFL Blitz 2001 (US) | Stopped at the start on 11 December | The same sound problem, found on the PC |
| NBA Showtime (US, Europe) | Expected to stop at the start | The same sound problem, and its controller driver |
| Record of Lodoss War (Japan, V1.001) | Expected to stay black | Beside our reader, the memory for its picture is missing |
| Soldier of Fortune (US, Europe) | Expected to stop at the start | It loads a second program over our reader |

The full explanation and what a fix would take are in `docs/cdda-few-tracks-failures.md`.

**Other games**

- **Resident Evil 2 (US, Windows CE)** is already being tested in your Windows CE work, so it is no longer on this list.
- **Japanese Windows CE games that ask but were never run:** Hello Kitty Lovely Fruit Park (13 min of music), Hundred Swords (6 min), Undercover A.D. 2025 Kei (4.5 min), Net de Para (3.7 min), Space Griffon VF-9 (2.5 min) and Biohazard 2 (1.2 min).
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
| Nightmare Creatures II (US) and KISS Psycho Circus (US, Europe) (Windows CE) | Ready in your next Windows CE round | Title and first level. Run KISS Europe with CD music Off first. |
| Wild Metal (Windows CE) | Needs a different player | Nothing to test yet. |
| Demo and multi-game discs (Quake III, Generator, DreamOn, magazines) | Wait for the multi-game disc work | Nothing to test yet. |
| Maken X (3 discs), Kitahe Photo Memories, Seimataisen | Ran and asked for no track | Skip. |
| What's Shenmue, Idol Janshi | Not worth a build | Skip. |

**On by default but never run, 17 copies.** Each has more than three tracks, so music should come early. Start each one, listen at the menu, then play one race or round, about two minutes:

- **US:** Sega GT, Soul Fighter, Xtreme Sports, Kao the Kangaroo
- **Europe:** Wetrix+, ChuChu Rocket, Coaster Works, F1 World Grand Prix, Mr. Driller
- **Japan:** Bangai-O, Sega Extreme Sports, Sega GT trial version, ChuChu Rocket, ChuChu Rocket store version, F1 World Grand Prix II, King of Fighters Dream Match 1999, Mr. Driller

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
- Web pages were found through search only. My network blocks those sites, so I could not open the pages linked here and read only the search results.
- Another 13 discs have no recorded K-UI answer. They are in the full table with every disc: `docs/evidence/cdda-few-tracks-2027-01-01/few-tracks.tsv`.
