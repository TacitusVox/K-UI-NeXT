<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Quick CD music tests

You do not need to play Omikron, or any other game here, for hours. Ten short tests cover 11 of the few-track games K-UI starts today, about three minutes each. Most of the other discs can be skipped.

The list covers 246 regular discs with one to three music tracks, plus the Windows CE discs of the same kind. Nothing in it is a new console result.

## How to run a test

1. Regular games: GDI in the SCI card slot, Background loading **On - New (X)**, CD music **On**. These games are not on by default, so set it by hand.
2. Windows CE games: use the test package of 28 December (`KUI-WinCE-CD-Music-Report-Saving-28DEC2026-2029-CST-fd3df5a0f801.zip`) and CD music **On**. Check that the setting stayed before you start; the settings list was full at 128 games.
3. Stop after three minutes. Write down where music started, or "none by the first match". Silence is not a failure on its own, because several of these places are guesses.

## Test these first

"Asks" means the game's program contains a call that plays a CD track. "Not read" means I do not have that program, so the game may never ask.

| # | Game | Music on the disc | Does it ask? | Quickest test |
| --- | --- | --- | --- | --- |
| 1 | Striker Pro 2000 (US, T15111N) | 3 tracks, 16 min | The Japanese version asks, and loops track 4 | Wait one minute at the main menu, then start a match. The menu is likely, not confirmed. |
| 2 | NFL Blitz 2000 (US, T-9703N) | 1 track, 11 min | Not read. A [forum post](https://dcemulation.org/dumpcast/viewtopic.php?t=858) says copies squeal when the CD music is accessed | Title, main menu, then one kickoff. Place unconfirmed. |
| 3 | Resident Evil 2 (US, Windows CE) | 2 tracks, 74 s | Asks | Title and the start of a new game. Place unknown. |
| 4 | Arabian Nights (US, T41405N) | 1 track, 32 min | Not read | Title, menu, first level. Place unknown, but a track this long is probably real music. |
| 5 | NFL Quarterback Club 2000 and 2001 (US, Windows CE) | 1 track, 75 s each | Both ask | Title, main menu, one kickoff. Place unknown. |
| 6 | Pro Yakyu Team o Tsukurou (Japan, HDR-0022 V1.007) | 1 track, 4 min | Asks, from several places | Let the opening run, then start a new game. Place unknown. |
| 7 | Magic: The Gathering (Japan, HDR-0116) | 2 tracks, 6 min | Asks | Opening, title, first duel. Place unknown. |
| 8 | Memories Off Complete (Japan, T19702M) | 2 tracks, 6 min | Asks | Leave the title alone for two minutes, then start. The songs may be the opening and ending (guess). |
| 9 | Prismaticallization (Japan, T22002M) | 1 track, 95 s | Asks for it once, without a loop | Let the opening run. Opening song is a guess. |
| 10 | Record of Lodoss War (Japan, T27903M V1.001) | 1 track, 84 s | Asks | Opening and title. Place unknown. |

**Next, if you have time**

- **Soldier of Fortune (Europe, T17726D 50):** K-UI starts it. Its program is not read, so send the files first. K-UI's answer for the US disc is not known.
- **Japanese Windows CE games that ask but were never run:** Hello Kitty Lovely Fruit Park (13 min of music), Hundred Swords (6 min), Undercover A.D. 2025 Kei (4.5 min), Net de Para (3.7 min), Space Griffon VF-9 (2.5 min) and Biohazard 2 (1.2 min).
- **Do not spend time on these yet:** NFL Blitz 2001 stopped on your console on 11 December. NBA Showtime (Europe) will most likely stop at the start. Nasubi no Heya locks up with music off too. Tetris 4D already played and is done.

## Omikron

**Skip it, with CD music Off.** The European program contains no call to play a CD track, and on your console on 22 November it sent no CD music command.

- The one track is 4:43. A [Bowie forum post](https://www.bowiestation.com/forums.php?action=viewtopic&topicid=1814&page=1) says "New Angels of Promise (Omikron)", also 4:43, was taken from the Dreamcast disc as an audio track, while the in-game music is stored as data.
- So the track looks like a bonus for a CD player. The Bowie concerts in the game should play without K-UI's CD music.
- For the US disc this is a conclusion from the same track length. Its program is in the file list below, so nobody has to play it to find out.

## Send the program files

One run on your CHD archive collects two things: the programs of the games below, and the programs of the PAL and Japanese Windows CE discs we only have as CHD (43 images). You do not need to convert those to GDI for this step.

- Arabian Nights, NFL Blitz 2000 and 2001, NBA Showtime, NBA Hoopz
- Striker Pro 2000, Soldier of Fortune, Sydney 2000, Sega Worldwide Soccer 2000
- Ready 2 Rumble Boxing, Shenmue, Fighting Force 2, NHL 2K
- Omikron, Fatal Fury: Mark of the Wolves and The Last Blade 2 (US), to confirm that they can be skipped
- Also Hidden & Dangerous, Nightmare Creatures II and Wild Metal (US, Windows CE), whose programs were missing

Unzip `kui-collect-programs-tool.zip`, open a terminal in the `kui-collect-programs` folder, and run:

```
python3 kui-collect-programs.py /run/media/apollonius/Dreamcast/Games ~/kui-programs
```

Change the first path if your CHDs are in another folder. Then upload every `Programs-NN.zip` from `~/kui-programs`.

- **What it needs:** `chdman`, from the package `mame-tools`, and about 2 GB free in your home folder. The ZIPs should come to roughly 200 MB, in parts of about 25 MB (estimate).
- **What it does:** it reads `.chd`, `.gdi` and `.cue`, and finds games by product number. It does not unpack the CHDs; it reads only the parts it needs. If that fails for a listed disc, it unpacks that one disc, then deletes the temporary copy. A disc that fails is named at the end and the run goes on.
- **What still needs a GDI:** playing a game in K-UI on the console, and so every console test.

## K-UI refuses these today

There is nothing to test until K-UI supports them.

| Game | Music | What is known |
| --- | --- | --- |
| Ready 2 Rumble Boxing (US, Europe, Japan) | 3 tracks, 5 min | The Japanese program asks. Best candidate for a fix. |
| Super Euro Soccer 2000 (Japan) | 3 tracks, 16 min | Asks. Same music length as Striker Pro 2000. |
| Sydney 2000 (US, Europe, Japan) | 2 tracks, 7 min | The Japanese program asks from about 12 screens. |
| Sega Worldwide Soccer 2000 and Euro Edition (Europe) | 2 tracks, 10 min; 1 track, 5 min | Not read. |
| NBA Hoopz (US, Europe) | 1 track, 71 min | Not read. |
| Shenmue (all regions) | 3 tracks, 2.4 min on one disc; 2 tracks, 17 s on another | A [modder's guide](https://pastebin.com/cWt5D682) names tracks 4 and 5 on disc 3 as CD audio. |
| Pro Mahjong Kiwame D (Japan) | 1 track, 32 min | Asks. |
| Piacarrot 2.5, Konohana True Report, Motto Pro Yakyu, Pro Yakyu Team de Asobou and its Net version, Pro Yakyu Team o Tsukurou V1.014 (Japan) | 4 to 9 min each | All ask. |
| Sakatsuku 1 and 2 (Japan) | 1 track, 70 s | Ask only in the opening, before "press start". Shelved. |
| Power Jet Racing 2001, Dogu Senki Haoh, J-League Pro Soccer Club, Perpetual Blue (Japan) | 9 to 38 s | Ask, but there is little to hear. |
| Aero Dancing i, both versions (Japan) | 2.7 and 3.8 min | My check could not tell if they ask. |
| DreamOn and magazine discs, demos, Memories Off 2nd Making Disc, Web Browser 2.0 | 2 to 9 min | Not read. Low value. |

## Skip these

- **Filler tracks, 100 discs.** The same exact track length appears on many unrelated games, such as 6.0 s on 52 discs and 78.3 s on 37. Examples of the 78.3 s one: Spider-Man, Tony Hawk 1 and 2, Shadow Man, Slave Zero, Army Men, both Star Wars games, Alone in the Dark 4 and Evil Dead (all Europe), and Frogger 2 and Alien Front Online (US). This is a conclusion from the lengths, not from each program.
- **Programs that never ask, 26 discs.** They include Kanon, Close To, Yume no Tsubasa, Konohana 2, Space Channel 5, Rayblade, Garou, King of Fighters 2000 to 2002, NFL 2K, NHL 2K2, Winning Post 4 and Ecco (all Japanese releases).
- **Very likely the same, 4 discs.** Ecco (US, Europe), Fatal Fury: Mark of the Wolves (US) and The Last Blade 2 (US) have exactly the same track length as a Japanese disc that never asks.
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

**It looks practical, but it would answer a smaller question than you want, so I would not build it yet.** Reading the program files answers "does this game ever play the track?" faster, and for every game on the list.

- **How it would work:** K-UI's player already starts any range of the disc through one routine, and the test readers already watch for a button combination to save their report. A test version would call the first from the second.
- **What it would prove:** in that game, the track file is found, the card keeps up, and the music sounds right.
- **What it would not prove:** that the game asks at the right moment, sets the right volume, or pauses, loops and stops correctly.
- **Where it cannot help:** games K-UI refuses, and games that never ask, which includes Omikron.
- **Work:** my estimate is one short plan, one build and one console round. Room in the reader is the main risk, because only about 1,500 bytes are free in the everyday reader.
- **When it would pay off:** a game whose program asks, but only hours into play. I have not found one so far.

## What this rests on

- The disc catalog of 20 November (243 discs) and the US survey of 10 November, which adds Omikron, NBA Showtime and Soldier of Fortune (US).
- K-UI's start answers of 19 December, run again on 1 January for the 60 programs I have. All 60 are Japanese-market discs.
- A reading of those 60 programs on the PC, not on a console. Eleven of them could not be settled.
- Web pages were found through search only. My network blocks those sites, so I could not open the pages linked here and read only the search results.
- Another 18 discs have no recorded K-UI answer. They are in the full table with every disc: `docs/evidence/cdda-few-tracks-2027-01-01/few-tracks.tsv`.
