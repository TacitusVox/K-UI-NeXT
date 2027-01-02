# Study: European games at 60 Hz, automatically

2 January 2027, second edition: the whole European library. Nothing was built into a reader for
it, and no result comes from a real console unless the text says so. It assumes a US console on
a TV cable (composite, S-video or RGB).

The full list, game by game, is in [its own document](pal-60hz-library.md).

## Answer

**Yes. K-UI can do it by itself, with the 60 Hz list it already has.** There is no menu and no
question to answer, and the game files stay as they are. After the change a game shows the same
480 lines at 60 Hz as a US game.

All 196 regular titles (328 discs) from the owner's European folder were read and run in an
emulator:

| On a US console today | Titles | What to do |
|---|---:|---|
| Right by itself | 118 | Nothing |
| Starts at 50 Hz | 42 | On the list. Two are in K-UI already, one is built and parked |
| Turns a US console away | 4 | On the list. One is in K-UI already |
| Shows 60 Hz, but at the wrong speed | 7 | On the list |
| Asks 50 or 60 | 12 | Choose 60. For seven of them the list holds the answer |
| Could not be judged, the game is a later program on the disc | 11 | See "Not known" |
| Disc menus and browsers | 2 | Nothing |

Of the 37 Windows CE startups, six games stop on a US console. A change for each
[was tried](wince-pal-60hz.md).

**Speed is the hard part, not the picture.** For 38 of the 53 titles that need something, telling
the game to show its 60 Hz picture is enough. In the other 15 the speed has to be put right as
well. A plain "force 60 Hz" switch would run most of those a fifth too fast, or make their clocks
wrong. The list covers that too.

**The list is ready, and waits for 3.0.** It is written in K-UI's own format: 92 programs, 101 disc
releases, about 13 KB. K-UI's own code was run with it on a PC over 969 programs from European,
Japanese and US discs. 111 were changed exactly as planned, and the other 858 were left alone.

## How a change works

K-UI tells a game nothing untrue: the console says that it is American and NTSC, and 118 titles go
to 60 Hz by that alone. For the others K-UI changes a few numbers in the game's memory just before
it starts. It does so only for the exact disc, on a TV cable, on an NTSC console. There are three
kinds of change:

- **Picture.** Most of these games pick a 50 Hz picture by a number, or skip their own 60 Hz
  choice on a US console. The change gives them the 60 Hz number or that choice.
- **One in six.** Some games move one step for every picture and were tuned for 50. They are told
  about only five of every six pictures. They keep their 50 steps a second, and so do their
  clocks, their cutscenes and the music that they time themselves. The cost is that one picture in
  six is shown twice, so movement is slightly less even than in a real 60 Hz version.
- **Clocks.** Resident Evil Code: Veronica moves right at 60, and only its clocks count in
  fiftieths. Those numbers are changed one by one.

Changing the numbers of a tuned game one by one is not safe in general. In Skies of Arcadia the
sound tables and cutscene scripts on the disc are tuned for 50 as well, and a fan patch had to
remake them ([RetroRGB](https://admin.retrorgb.com/?p=48163),
[Time Extension](https://timeextension.com/news/2025/02/25-years-on-skies-of-arcadias-technical-issues-have-been-fixed)).
One in six covers them without touching the disc.

## How it was checked

- **Picture.** Every program ran on an emulated US console and an emulated European one. Every
  change that does not need missing data files ran again with the change in place.
- **Picture height.** On a US console all games show the usual 480 lines. A few fighting and
  shooting games show 240, as they do in Europe. F355 Challenge and Tee Off sit 8 lines lower,
  Snow Surfers 6 and Daytona USA 2001 one, by their own choice.
- **Speed, first check.** Each program was compared, function by function, with its Japanese or US
  version where one was at hand. For the others, the code that tells the time was read.
- **Speed, second check.** Every number in 84 programs was compared with the same place in the
  Japanese or US version. Games tuned for 50 have dozens to hundreds of numbers in a 5 to 6
  relation. The others have none beyond chance. Both checks agree for all 84.
- **Speed, measured.** For ten games the emulator counted how often a second the game's own
  functions run: for example 50 as sold, 59.8 with the picture alone, 49.8 with one in six.
- **Movies and sound.** The usual movie player takes its rate from the picture number, so it
  follows the change. 101 programs that need no change hold this player, and two of them tell it
  50 on a US console: Spec Ops II and Star Wars Episode I: Jedi Power Battles. One number each
  corrects that. Recorded music and CD music run at their own rate (by reading).
- **Console record.** The ten European games that the owner has seen with a low or 50 Hz picture
  are all on the list for their picture. None of the 32 discs that ran without such a remark is.
  Four of those are on it for something else: Snow Surfers and UEFA Dream Soccer for their speed,
  Bangai-O for its 50 or 60 question, Spec Ops II for its movies. Sega GT and Soul Fighter are
  listed for their picture, and the record of their runs says nothing about it.
- **Other people's lists.** Two lists of 50 Hz-only games by European players
  ([1](https://bordersdown.net/forum/gaming/retro-gaming/24182-dreamcast-pal-60hz-game-list),
  [2](https://bordersdown.net/forum/gaming/get-answers-games-and-tech/37923-pal-dreamcast-which-games-are-50hz-only-have-no-vga-support))
  and a [fan FAQ](https://gamefaqs.gamespot.com/dreamcast/916412-dreamcast/faqs/23963) agree with
  the result, except for Conflict Zone, which goes to 60 by itself here. No public list of games
  that run too fast at 60 was found.

**What these checks cannot show.** Only the programs were at hand, not the discs' data, so most
games ran in the emulator as far as their first loading screens. What happens in play is from
reading. A game made for 20 ms a picture may also not finish in 16.7 ms and slow down in busy
scenes. Only the console shows that.

## Where the list has to go

Each K-UI reader carries its own copy of the list. Which reader starts each disc was found with
K-UI's own launch checks (K-UI e253e01639cb, Background loading New, CD music as K-UI sets it).

| Reader | Has a list today | Titles that wait for a change |
|---|---|---:|
| New (`retail-native-standalone`) | yes, two games | 24 |
| CD music (`retail-native-cdda`) | yes, two games | 10 |
| Standard (`retail-physical`), for games that New cannot start | no | 7 |
| New, combined (`retail-native-dual`) | no | 4 |
| CD music readers of single games | yes, two or three games | 4 |
| Virtual VMU, compressed images, GD Play | no | 0 |

UEFA Dream Soccer counts twice, because its English disc starts with CD music. Street Fighter III:
3rd Strike waits for more than the list: its program is 14.3 MB, and K-UI starts programs up to
12 MiB (12.6 MB).

- **One reader for everything would not work.** New has no CD music. K-UI starts a game with the
  CD music reader only after it has proved that the reader's worker fits beside the game.
- Only the start-up part of a reader changes. The parts that run during play stay the same bytes,
  and the build has to prove that.
- For the first four readers K-UI itself does not change: it accepts a rebuilt file in the same
  place. It knows the readers of single games by size and checksum, so those need a new K-UI.
- The list fits. It needs about 13 KB, and the tightest of these readers has about 160 KB left. No
  game changes its reader when the start-up part grows by that much (K-UI's placement model, 851
  programs). The CD music readers have wider rules than that model, so their build has to check
  their own games again.
- This was done once before, on 6 December, with `tools/build_startup_fixes.py`. The owner ran the
  New and the Standard reader from it, and only Monaco on Standard failed, as it had before
  ([record](startup-fixes-every-reader.md)). Both have newer SD drivers since then, so the step
  has to be repeated on their present recipes.
- If European games are going to be stored as LZO files, `lzo-boot` needs the list too.
- **A better home for the list, later.** K-UI can already hand two changes to the Standard reader:
  that is how its RAM patches page works. With a larger record of that kind in every reader, the
  list could live in K-UI alone, and a new game would no longer need new readers.

## Order to build in

Everything waits for 3.0. Each step is one package with the old readers beside it.

| Step | What | Games |
|---|---|---|
| 0 | Test what is built, rebuilt on 3.0 | Rogue Spear; Super Runabout, The Next Tetris, Railroad Tycoon II, Championship Surfer |
| 1 | The New reader with the whole list | 24 titles, among them **Fighting Vipers 2, Who Wants to Be a Millionaire, European Super League and UEFA Dream Soccer**, which have no US version in the library. Also AeroWings 1 and 2, Buggy Heat, Dead or Alive 2, Soulcalibur, NHL 2K, Tokyo Highway Challenge 2, Spider-Man, Rush 2049 |
| 2 | The everyday CD music reader with the same list | **F1 Racing Championship** (no US version), ChuChu Rocket!, Maken X, Monaco Grand Prix 2, PenPen, Sega GT, Soul Fighter, Suzuki Alstare, Snow Surfers, UEFA Dream Soccer |
| 3 | The Standard and the combined New reader | 18 Wheeler, Blue Stinger, Dynamite Cop, Marvel vs. Capcom, Outtrigger, Psychic Force 2012, Sydney 2000; Code: Veronica, Lodoss War, Skies of Arcadia, Sword of the Berserk |
| 4 | The CD music readers of single games | TrickStyle, Deadly Skies, Plasma Sword, **Sega Worldwide Soccer 2000** (no US version), Rogue Spear in French and German |
| 5 | Windows CE: program changes in `ce-boot` | KISS, Urban Chaos |

**Steps 1 and 2 matter most.** Six of the waiting games have no US version in the owner's library.
Five of them are in these two steps, and the sixth is Sega Worldwide Soccer 2000 in step 4. All
other waiting games are there as a US disc too, which runs at 60 already.

Smaller things ride along with the step of their reader: the answer to the 50 or 60 question
(seven titles), the movie number of Spec Ops II and Jedi Power Battles, the first screens of
Gunbird 2. The speed of two entries was only read, never measured: European Super League and
Chicken Run. They need a closer look on the console first.

## What to test on the console

**Without a build, whenever it suits.** K-UI can already change two numbers in a game at the start,
by hand, on its RAM patches page (Options, Advanced; with Background loading and CD music Off).
That is enough for 23 of the waiting titles. K-UI's own code accepts all of the values, and each
showed a 60 Hz picture in the emulator. They are in the project file `by-hand-60hz-values.md`.
These few would say most:

- **Fighting Vipers 2** or **F1 Racing Championship:** is the picture whole and centred?
- **European Super League:** does it run at its normal speed with the values, and too fast without?
- **UEFA Dream Soccer** as it is now, a five minute match: 15 minutes on the match clock should take
  about 42 seconds instead of 50. That would confirm that the game runs too fast.

**With the first package** not every game has to be tried. Five launches are enough:

1. Fighting Vipers 2: picture whole and centred, one fight.
2. UEFA Dream Soccer with CD music Off, a five minute match: 15 minutes on the match clock take
   50 seconds.
3. AeroWings: one flight with a busy scene, and its sound.
4. Rush 2049: it starts at all.
5. A European game that is not on the list: nothing has changed.

K-UI shows `PAL 60 HZ ON TV:` and the product number when a change was made.

## What can still go wrong

| Risk | Sign | Answer |
|---|---|---|
| A game cannot finish its picture in time | Slow in busy scenes only | Give that game one in six, or leave it at 50 |
| One picture in six shown twice | A slight, regular hitch in smooth movement | Expected for the tuned games. The US version has none |
| A part of the game in a later program goes back to 50 | The picture drops after a menu | The list cannot reach programs that a game loads later. Each needs its own look |
| A change breaks a rule of the real processor that the emulator does not enforce | Crash at the start | A script checks every changed place for it. Two early versions failed and were replaced |

## Found on the way

- **K-UI's automatic VGA list has the speed fault in four European games.** On a VGA cable Deadly
  Skies, Skies of Arcadia and Snow Surfers run a fifth too fast (measured in the emulator), and so
  do the clocks of Code: Veronica (read). The same corrections fix them.
- **Sega Worldwide Soccer 2000** has CD music in the newest test K-UI. With it or without it, the
  game runs a fifth too fast on a US console: a five minute match lasts 4 minutes 10. That is the
  game, not the reader.

## Not known

- Eleven titles, among them MSR, NBA 2K, Phantasy Star Online Ver. 2, Planet Ring, Quake III and
  Sonic Adventure 2, start the real game from a later program that the collector did not take.
  Their first programs are fine at 60. Quake III has shown a good picture on the console.
- Five startups of the [library table](library-compat-world.md) were not in the ten parts.
- 82 discs in CD format (unlicensed games, cheat discs, music CDs) were not read.

## For whoever builds it

[The evidence folder](evidence/pal-60hz-library/README.md) has the list as rows for
`include/kui/game_tv60_catalog.inc`, every change by address, one line of facts for each disc, the
reading notes and the scripts.
