# Study: European games at 60 Hz, automatically

2 January 2027. Study only: nothing was built, and no game was run for it. It assumes
a US console on a TV cable (composite, S-video or RGB).

"Read" below means read in the game's program on a PC. "Console" means seen on a real
Dreamcast. Anything else is marked as a guess or as not known.

## Answer

Yes, for most games, but one game at a time and not with a global "force 60 Hz" switch.

- **Regular games:** most of those checked choose 60 Hz on a US console by themselves.
  Only the exceptions need a change, and K-UI already has a tested way to make it.
- **Windows CE games:** most of those resolved also end up at 60 Hz. KISS, Super Runabout
  and The Next Tetris ask only for modes that a US console cannot show on a TV.
- **Smallest safe first step, after 3.0:** add Rogue Spear (Europe) to the 60 Hz list that
  K-UI already has.

On resolution: these games already ask for 640x480. At 60 Hz a TV cable shows that as 480i,
the same as a US game. A progressive picture (480p) needs the VGA path, which is separate.

## What K-UI does today

- **Region lock:** SD Games does not check the region and starts the disc's own start-up
  code, so the console's lock is not in the way. GD Play has a Region-free option.
- **What the game sees:** K-UI does not change the console's region or TV standard. A game
  that asks is told "US, NTSC".
- **Regular games:** there is an automatic [60 Hz list](pal-60hz-tv-catalog.md). It acts only
  on an exact disc match, a TV cable and an NTSC console.

  | Game | State |
  |---|---|
  | Giga Wing | Console: 60 Hz, centred |
  | Monaco Grand Prix Online | Console: 60 Hz, centred. Needed the speed, the picture setting and the intro movie changed |
  | Speed Devils | In the list: its menu asks for 60 Hz |
  | South Park Rally | Console: plays. In one reader only |

- **Where the list is missing:** it is in the CD-music readers and the standalone reader. It is
  not in `retail-boot`, `retail-native-dual`, `retail-native-dual-a1`, `retail-physical`,
  `zso-boot` or `lzo-boot`. A listed game started through one of those is not changed. GD Play
  was not checked.
- **Windows CE games:** K-UI does nothing about the video mode.

## Regular games

All 12 European or multi-region discs at hand contain the same Sega helper. On VGA it answers
"VGA". Otherwise it answers with the console's TV standard.

| Result | Games |
|---|---|
| Read: 60 Hz path on a US console, 50 Hz only on a PAL console | Fighting Force 2, NBA Hoopz, NBA Showtime, NFL Blitz 2000, Sega Worldwide Soccer 2000 (two versions), Sega Worldwide Soccer 2000 Euro Edition, Soldier of Fortune |
| Read in part: separate US path found, its final mode not read | 4 Wheel Thunder, Sydney 2000 |
| Not finished | Ready 2 Rumble (both discs) |

These 12 are not a fair sample of the 243 regular European startups in the
[library list](library-compat-world.md), so no percentage should be drawn from them.

Known games that force 50 Hz and are not fixed:

- **Rogue Spear (Europe).** Every TV cable leads to 50 Hz, chosen in two places
  ([facts](evidence/cdda-rogue-spear-study/facts.txt)). Its reader already carries the 60 Hz
  list. The game starts its own program again before missions, so the change must survive that.
  How its speed depends on the picture was read only in part.
- **TrickStyle (Europe).** Shows 50 Hz. Its program was not available for this study.

## Windows CE games

**Updated the same day by [the work on the Windows CE games](wince-pal-60hz.md):** running every
program on an emulated US console showed that Railroad Tycoon II, Championship Surfer and Urban
Chaos also stop. KISS needs two small values and The Next Tetris no movie change. The tables
below are the study as it was.

The video driver comes on each disc. In every one read, it offers 640x480 as 60 Hz for an NTSC
TV, 50 Hz for a PAL TV, and VGA. The game asks for one, or asks for "default", which follows
the console.

| Result (read) | Games |
|---|---|
| Only asks for modes a US console's TV output lacks | KISS, Super Runabout, The Next Tetris |
| Asks for 50 Hz first, then falls back to 60 Hz or default | Resident Evil 2, the Tomb Raider discs, Giant Killers |
| Follows the console | Urban Chaos, StarLancer |
| Asks for 60 Hz or default | Sno-Cross, Championship Surfer, South Park, Quarterback Club 2000, Ducati World, both Worms games |
| Not resolved | Caesars Palace, Spirit of Speed, Taxi 2, Railroad Tycoon II, Bust-A-Move 4, Midway, Rainbow Six, Jimmy White, Hidden & Dangerous, Nightmare Creatures II, Wild Metal |

The fix for the first row is to ask for "default", as US games do. By the driver's design this
also follows a PAL console and a VGA cable, so it should need no region check.

| Game | Places | What is known |
|---|---|---|
| KISS | 1 | In an emulator the change reached the title screen |
| Super Runabout | 1, two values | The US disc asks for exactly this. Its only 50 Hz value is used for the display set-up |
| The Next Tetris | 2, two values each | A 50 beside the movie code is 60 on the US disc, so it probably must change too |

K-UI has a tested method for changing a Windows CE program as it loads (console: Resident
Evil 2), on the branch `claude/project-thread-n1quic`, not on `main`. It is only in
the readers for CD music by runs, so not in `ce-boot`. It would need a small extension for the
last two games.

**Do not change the driver for all games.** Making it accept 50 Hz requests as 60 Hz looks
simpler, but Resident Evil 2 and Tomb Raider would then believe they run at 50 Hz. They work
today because that request fails.

## Risks

| Risk | What can happen | Check |
|---|---|---|
| Speed | A game that counts pictures as 50 per second runs 20% fast | Time a race clock or intro against a stopwatch |
| Music | Music stepped once per picture plays too fast. CD tracks are not affected | Listen to menu and in-game music |
| Movies and cutscenes | Sound and picture drift apart, or a 50 Hz movie stutters | Watch the intro and one cutscene |
| Picture height | PAL has more lines. A taller picture is cut off or off centre | Look at the top and bottom edges |
| Wrong console or cable | The change harms a PAL console or VGA | Keep the exact disc, TV cable and NTSC checks |

Monaco Grand Prix showed the first, third and fourth in practice. Skies of Arcadia is a warning
from outside: its 60 Hz work for Europe had to correct music, sounds, cutscene audio and
walking speed ([RetroRGB](https://admin.retrorgb.com/?p=48163),
[Time Extension](https://timeextension.com/news/2025/02/25-years-on-skies-of-arcadias-technical-issues-have-been-fixed)).

No reliable public list per game was found. One
[fan FAQ](https://gamefaqs.gamespot.com/dreamcast/916412-dreamcast/faqs/23963) claims that about
75% of European games offer 60 Hz and that 90 to 95% work when forced. Treat that as an opinion.

## Recommendation

Keep it per game and automatic. A game gets 60 Hz only after someone has read its program and
watched it on the console. Every other game starts exactly as it does today.

1. **First step, after 3.0: Rogue Spear (Europe).** Finish reading how its speed depends on the
   picture, and check that the change survives the restart before a mission. Then add its two
   places to the existing list. No new mechanism and no change for any other disc. Test: intro,
   menu, one mission, back to the menu, a second mission. If its speed turns out to depend on
   50 Hz, stop there and report it.
2. **KISS (Europe)** as the first Windows CE game: one place, already tried in an emulator. It
   waits for the program-change method to reach `main`. Memory with CD music On is tight on the
   US disc, so check that first.
3. **A checker on the PC** that sorts the European discs into "chooses 60 Hz itself", "forces
   50 Hz" and "unclear". It changes nothing on the console and replaces guessing with a list.
4. **Then** Super Runabout, The Next Tetris and TrickStyle, and the 60 Hz list in the readers
   that lack it.

## Places for whoever builds it

File offsets or addresses only, for the exact discs read.

| Game | Places |
|---|---|
| Rogue Spear T45002D-05 | TV choice at 8C212380 and 8C2123BE. VGA choice at 8C212374 and 8C2123AC stays |
| KISS | 75932 |
| Super Runabout | 3E004 and 3E008. The later 60 at 3E030 is the VGA fallback |
| The Next Tetris | 5A72E and 5A73A, 5B88E and 5B896. Movie value at 5C028 |
