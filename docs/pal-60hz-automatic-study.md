# Study: European games at 60 Hz, automatically

2 January 2027. The whole European library, on a US console with a TV cable (composite, S-video or
RGB). No reader has been built for it yet.

The full list, game by game, is in [its own document](pal-60hz-library.md).

## Answer

**Yes. K-UI can do it by itself, with the 60 Hz list it already has.** There is no menu and no
question to answer, and the game files stay as they are. After the change a game shows the same
480 lines at 60 Hz as a US game.

All 196 regular titles (328 discs) from the owner's European folder were read and run in an
emulator:

| On a US console today | Titles | What to do |
|---|---:|---|
| Right by itself | 116 | Nothing |
| Starts at 50 Hz | 42 | On the list. Two are in K-UI already, one is built and parked |
| Starts at 60 Hz and drops to 50 at its main menu | 2 | On the list. One is in K-UI already |
| Turns a US console away | 4 | On the list. One is in K-UI already |
| Shows 60 Hz, but at the wrong speed | 7 | On the list |
| Asks 50 or 60 | 12 | Choose 60. For eleven of them the list holds the answer |
| Could not be judged, the game is a later program on the disc | 11 | See "Not known" |
| Disc menus and browsers | 2 | Nothing |

Of the 37 Windows CE startups, six games stop on a US console. A change for each
[was tried](wince-pal-60hz.md).

**The owner's own console agrees.** K-UI's reports show how many pictures a second 52 European discs
really ran at there. Eleven ran at 50, and all eleven are on the list. The other 41 ran at 60, each
as this study sorts it.

**Speed is the hard part, not the picture.** For 40 of the 55 titles that need something, telling
the game to show its 60 Hz picture is enough. In the other 15 the speed has to be put right, in
eight of them together with the picture. A plain "force 60 Hz" switch would run most of those a
fifth too fast, or make their clocks wrong. The list covers that too.

**The list is ready, and waits for 3.0.** It is written in K-UI's own format: 97 programs, 106 disc
releases, about 13 KB. K-UI's own code was run with it on a PC over the programs of 969 European,
Japanese and US discs. It changed 118 exactly as planned and left the other 851 alone.

**One line of K-UI's code has to change with it.** Without that line the nine discs of Resident Evil
Code: Veronica stay at 50 Hz, although the screen says that they were changed
([details](#where-the-list-has-to-go)).

## How a change works

K-UI tells a game nothing untrue: the console says that it is American and NTSC, and 116 titles go
to 60 Hz by that alone. For the others K-UI changes a few numbers in the game's memory just before
it starts. It does so only for the exact disc, on a TV cable, on an NTSC console. There are three
kinds of change:

- **Picture.** Most of these games pick a 50 Hz picture by a number, or skip their own 60 Hz
  choice on a US console. The change gives them the 60 Hz number or that choice. Many also have a
  page that asks 50 or 60, or a stored answer, that would put them back at 50 later. The change
  covers that as well.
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

**On the console**

- **Pictures a second, measured.** A CD music reader looks after its music once for every picture
  that the game asks the controllers about, and its report counts those looks. Divided by the
  seconds of music, they give the picture rate
  ([how](evidence/pal-60hz-library/README.md#the-picture-rate-on-the-console)). Of 84 US and Japanese
  discs, which always run at 60, 83 come out at 57.6 to 60.1. NBA Showtime plays many short pieces
  of music and cannot be measured this way.

  | European discs on the owner's console | Discs | Pictures a second |
  |---|---:|---:|
  | On the list for a 50 Hz picture | 11 | 47.3 to 50.1 |
  | Right by themselves | 31 | 57.1 to 60.7 |
  | On the list as a fifth too fast: Snow Surfers, UEFA Dream Soccer, Sega Worldwide Soccer 2000 and its Euro Edition | 4 | 58.4 to 59.7 |
  | 60 chosen on their own 50/60 page: Bangai-O, Plasma Sword, Sega GT | 3 | 58.5 to 59.6 |
  | With K-UI's change: South Park Rally, Speed Devils | 2 | 59.5 and 59.7 |
  | Speed Devils Online, whose game program was not collected | 1 | 59.9 |

  Monaco Grand Prix On-line was measured twice: 50.1 as sold, and 59.9 with K-UI's change.
- **The owner's words.** A low or shifted picture was reported for ten of the eleven discs that ran
  at 50, and for the menu of Speed Devils. The eleventh, Soul Fighter, was never remarked on. No
  other European disc was reported with that fault. V-Rally 2 shows stray lines at the edges of its
  menus. It ran at 59.6, and the US disc has such lines too.

**In the emulator and by reading**

- **Picture.** Every program ran on an emulated US console and an emulated European one. Every
  change that does not need missing data files ran again with the change in place.
- **Every program read twice.** The second reading followed each game past its start, into its
  50/60 pages, its stored answers and its options, because a game can go back to 50 there. The
  console record had shown that POD 2 does. The changes of nine more titles were made longer for
  this reason, and all ten were run with the change in place.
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
  follows the change. Of the 168 discs that are right by themselves, 82 hold this player. Two of
  them tell it 50 on a US console: Spec Ops II and Star Wars Episode I: Jedi Power Battles. One
  number each corrects that. Recorded music and CD music run at their own rate (by reading).
- **Beside K-UI's readers.** K-UI's readers change some places in a game for themselves. No change on
  the list touches one of those (97 programs, 1,242 places).
- **Other people's lists.** Two threads by European players
  ([1](https://bordersdown.net/forum/gaming/retro-gaming/24182-dreamcast-pal-60hz-game-list),
  [2](https://bordersdown.net/forum/gaming/get-answers-games-and-tech/37923-pal-dreamcast-which-games-are-50hz-only-have-no-vga-support))
  name five games that cannot be forced to 60. Dynamite Cop, Maken X, PenPen and Skies of Arcadia
  are on the list here. Conflict Zone, unconfirmed there, goes to 60 by itself on a US console. The
  pages could not be opened from here and were read as search summaries only. No public list of
  games that run too fast at 60 was found.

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
| CD music (`retail-native-cdda`) | yes, two games | 11 |
| Standard (`retail-physical`), for games that New cannot start | no | 7 |
| New, combined (`retail-native-dual`) | no | 4 |
| CD music readers of single games | yes, two or three games | 4 |
| Virtual VMU, compressed images, GD Play | no | 0 |

UEFA Dream Soccer counts twice, because its English disc starts with CD music. Street Fighter III:
3rd Strike waits for more than the list: its program is 14.3 MB, and K-UI starts programs up to
12 MiB (12.6 MB).

- **The line to change.** For Code: Veronica the combined New reader goes on with a program size that is
  6 bytes smaller. The list's code compares sizes, so it skips the game without a word, after the
  screen has said `PAL 60 HZ ON TV`. `native_game_vga_stage.inc` has to hand
  `kui_game_tv60_apply` the size from the row itself, as it does for the memory list already. Over
  the 969 discs the list changes 109 of its 118 as the code is now, and all 118 with that line.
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
| 1 | The New reader with the whole list and the changed line | 24 titles, among them **Fighting Vipers 2, Who Wants to Be a Millionaire, European Super League and UEFA Dream Soccer**, which have no US version in the library. Also AeroWings 1 and 2, Buggy Heat, Dead or Alive 2, Soulcalibur, NHL 2K, Tokyo Highway Challenge 2, Spider-Man, Rush 2049 |
| 2 | The everyday CD music reader with the same list | **F1 Racing Championship** (no US version), ChuChu Rocket!, Maken X, Monaco Grand Prix 2, PenPen, POD 2, Sega GT, Soul Fighter, Suzuki Alstare, Snow Surfers, UEFA Dream Soccer |
| 3 | The Standard and the combined New reader | 18 Wheeler, Blue Stinger, Dynamite Cop, Marvel vs. Capcom, Outtrigger, Psychic Force 2012, Sydney 2000; Code: Veronica, Lodoss War, Skies of Arcadia, Sword of the Berserk |
| 4 | The CD music readers of single games | TrickStyle, Deadly Skies, Plasma Sword, **Sega Worldwide Soccer 2000** (no US version), Rogue Spear in French and German |
| 5 | Windows CE: program changes in `ce-boot` | KISS, Urban Chaos |

**Steps 1 and 2 matter most.** Six of the waiting games have no US version in the owner's library.
Five of them are in these two steps, and the sixth is Sega Worldwide Soccer 2000 in step 4. All
other waiting games are there as a US disc too, which runs at 60 already.

Smaller things ride along with the step of their reader: the answer to the 50 or 60 question
(eleven titles), the movie number of Spec Ops II and Jedi Power Battles, the first screens of
Gunbird 2. The speed of two entries was only read, never measured: European Super League and
Chicken Run. They need a closer look on the console first.

## What to test on the console

**Without a build, whenever it suits.** K-UI can already change two numbers in a game at the start,
by hand, on its RAM patches page (Options, Advanced; with Background loading and CD music Off).
That is enough for 24 of the waiting titles. K-UI's own code accepts all of the values, and each
showed a 60 Hz picture in the emulator. They are in the project file `by-hand-60hz-values.md`.
These few would say most:

- **Fighting Vipers 2** or **F1 Racing Championship:** is the picture whole and centred?
- **POD 2:** does the picture stay whole after the main menu?
- **European Super League:** does it run at its normal speed with the values, and too fast without?
- **UEFA Dream Soccer** or **Sega Worldwide Soccer 2000** as they are now, a five minute match:
  15 minutes on the match clock should take about 42 seconds instead of 50. That would confirm that
  the games run too fast.

**With the first package** not every game has to be tried. Five launches are enough:

1. Fighting Vipers 2: picture whole and centred, one fight.
2. UEFA Dream Soccer with CD music Off, a five minute match: 15 minutes on the match clock take
   50 seconds.
3. AeroWings: one flight with a busy scene, and its sound.
4. Rush 2049: it starts at all.
5. A European game that is not on the list: nothing has changed.

K-UI shows `PAL 60 HZ ON TV:` and the product number when a change was made.

**With CD music the report checks the speed too** (steps 2 and 4). A game that only gets a new
picture has to come out at 60 in `STREAM.TXT`. A game with one in six has to come out at 50, because
the report counts the game's own pictures, not the TV's. Snow Surfers says most: it gives 59.7 today,
and 50 would prove its speed without a stopwatch. In the emulator Snow Surfers and UEFA Dream Soccer go
from 60 to 50 controller readings a second with the change.

## What can still go wrong

| Risk | Sign | Answer |
|---|---|---|
| A game cannot finish its picture in time | Slow in busy scenes only | Give that game one in six, or leave it at 50 |
| One picture in six shown twice | A slight, regular hitch in smooth movement | Expected for the tuned games. The US version has none |
| A part of the game in a later program goes back to 50 | The picture drops after a menu | The list cannot reach programs that a game loads later. Each needs its own look |
| A change breaks a rule of the real processor that the emulator does not enforce | Crash at the start | A script checks every changed place for it |

## Found on the way

- **K-UI's automatic VGA list has the speed fault too.** On a VGA cable Deadly Skies, Skies of
  Arcadia and Snow Surfers run a fifth too fast (measured in the emulator). The clocks of Code:
  Veronica do as well where the list reaches that game (read). The same corrections fix them.
- **The VGA list also skips Code: Veronica** in the combined New reader (8 European discs), for the
  same reason as the 60 Hz list. By reading, the same cure fits.
- **Sega Worldwide Soccer 2000** and its Euro Edition have had CD music since 2 January, and both ran
  on the console at 58 to 59 pictures a second. By the emulator and the program a five minute match
  then lasts 4 minutes 10. That is the game, not the reader.
- **San Francisco Rush 2049, the European preview disc,** already starts at 60 with CD music: K-UI's
  CD music readers change it, and it was played on the console on 18 and 19 December.

## Not known

- Eleven titles, among them MSR, NBA 2K, Phantasy Star Online Ver. 2, Planet Ring, Quake III and
  Sonic Adventure 2, start the real game from a later program that the collector did not take.
  Their first programs are fine at 60. The European Speed Devils Online, one of the eleven, ran at
  60 pictures a second on the console.
- Five startups of the [library table](library-compat-world.md) were not in the ten parts.
- 82 discs in CD format (unlicensed games, cheat discs, music CDs) were not read.

## For whoever builds it

[The evidence folder](evidence/pal-60hz-library/README.md) has the list as rows for
`include/kui/game_tv60_catalog.inc`, every change by address, one line of facts for each disc, the
picture rates from the console, the reading notes and the scripts.
