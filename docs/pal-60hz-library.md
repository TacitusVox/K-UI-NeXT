# Every European game on a US console: 60 Hz, speed and picture

2 January 2027. This is the full list behind the [study](pal-60hz-automatic-study.md). It covers the 328 regular startups
(196 titles, 272 different programs) in the owner's European folder. The 37 Windows CE startups are in
[their own document](wince-pal-60hz.md) and in short at the end.

Every program was read, and run on an emulated US console and an emulated European one, both with a TV cable.
Notes that say "on the console" come from the owner's own runs. So do the picture rates in the next section.

| Group | Titles | Discs |
|---|---:|---:|
| Starts at 50 Hz and needs a change | 42 | 72 |
| Starts at 60 Hz and drops to 50 at its main menu | 2 | 2 |
| Turns a US console away | 4 | 10 |
| Shows 60 Hz but runs a fifth too fast | 6 | 11 |
| Shows 60 Hz but moves unevenly | 1 | 2 |
| Asks 50 or 60 on a US console too | 12 | 15 |
| Right by itself | 116 | 168 |
| Not judged: the game is in a later program | 11 | 14 |
| Disc menus and browsers | 2 | 34 |

How to read the tables:

- **Picture** means that the game is told to show its 60 Hz TV picture. After the change every game shows 480 lines
  (or 240, where it does so in Europe) in the same place as a US game.
- **One in six** means that the game is told about only five of every six pictures. It keeps its own 50 steps a second
  while the TV shows 60. One picture in six is then shown twice.
- **Lines in Europe** is what the disc shows on a European console: 480, 496, 512, 528, 544 or 560 lines.
- **K-UI reader** is the reader that starts the disc today: New (`retail-native-standalone`), New, combined
  (`retail-native-dual`), Standard (`retail-physical`, Background loading Off) or a CD music reader. Found with
  K-UI's own launch checks at e253e01639cb.
- Products, versions, sizes, checksums and the exact halfwords are in
  [the evidence folder](evidence/pal-60hz-library/README.md).

## Measured on the owner's console

The reports of K-UI's CD music readers show how many pictures a second a game really ran at
([how](evidence/pal-60hz-library/README.md#the-picture-rate-on-the-console)). 52 European discs have such a report.
**Every one ran as this list says:**

- **50 as sold (11 discs):** Deadly Skies, F1 Racing Championship, Giga Wing, POD 2, PenPen, Monaco Grand Prix Racing Simulation 2, Monaco Grand Prix On-line, Soul Fighter, Suzuki Alstare Extreme Racing, Rogue Spear, TrickStyle. All are on the list.
- **60 with K-UI's change (3):** Monaco Grand Prix On-line, South Park Rally, Speed Devils.
- **60 as sold, right by themselves (31 discs):** Aqua GT, Dave Mirra Freestyle BMX, Deep Fighter, Exhibition of Speed, F1 World Grand Prix II, The Flintstones in Viva Rock Vegas, Freestyle Scooter, Hydro Thunder, Incoming, Kao the Kangaroo, Looney Tunes: Space Race, MDK2, MagForce Racing, Millennium Soldier: Expendable, Mortal Kombat Gold, Re-Volt, Roadsters, Sega Extreme Sports, Spec Ops II: Omega Squad, Star Wars: Demolition, Stunt GP, Tokyo Highway Challenge, Toy Commander, Toy Racer, Unreal Tournament, V-Rally 2: Expert Edition, Vanishing Point, Vigilante 8: 2nd Offense, 4 Wheel Thunder.
- **60 as sold, and a fifth too fast (4 discs):** Snow Surfers, UEFA Dream Soccer, Sega Worldwide Soccer 2000, its Euro Edition.
- **60 after their own 50/60 page (3):** Bangai-O, Plasma Sword, Sega GT.
- **60, game program not read (1):** Speed Devils Online Racing.

## Games that start at 50 Hz

| Game | Change | Why the speed is right | Lines in Europe | K-UI reader today | US version in the library | Notes |
|---|---|---|---|---|---|---|
| 18 Wheeler: American Pro Trucker | Picture | Its own 60 Hz mode sets the speed | 560 | Standard | yes | Its 50/60 page is skipped |
| AeroWings | Picture and one in six | Made for 50; corrected | 480 | New | yes | Gravity, clocks and about 90 more numbers are set for 25 steps a second |
| AeroWings 2: Airstrike | Picture and one in six | Made for 50; corrected | 512 | New | yes | About 125 numbers retuned |
| Blue Stinger (3 discs) | Picture | Its own 60 Hz mode sets the speed | 480 | Standard | yes | Three languages, three programs. Its movies were made again for Europe and run at 59.94 already |
| Buggy Heat | Picture and one in six | Made for 50; corrected | 480 | New | yes | Gravity set for 50 steps a second |
| Captain Buzz Lightyear: Star Command (3 discs) | Picture | Its own 60 Hz choice only changes the picture | 560 | New | yes | Its 50/60 page is skipped. It picks its 60 Hz movies by itself |
| ChuChu Rocket! | Picture | Its own 60 Hz mode sets the speed | 512 | CD music | yes | Its 50/60 page is skipped |
| Dead or Alive 2 | Picture | Its own 60 Hz mode sets the speed | 480 | New | yes | Its own 60 Hz choice is refused on a US console, so the change goes around that |
| Deadly Skies | Picture and one in six | Made for 50; corrected | 480 | CD music, own reader | yes | Over 500 numbers retuned. 50 Hz even on VGA |
| DreamKey, versions 1.0 and 1.5 (9 discs) | Picture | Nothing to time | 480 | New | **no** | Browser |
| Dynamite Cop | Picture | Same numbers as the Japanese version | 480 | Standard | yes |  |
| ECW Anarchy Rulz | Picture | Its own 60 Hz choice only changes the picture | 480 | New | yes | Its 50/60 page is skipped |
| ECW Hardcore Revolution (2 discs) | Picture | Counts 60 or 30 steps a second | 480 | New | yes | Its clocks count 30 steps a second. Two languages, two programs |
| F1 Racing Championship | Picture | Its own 60 Hz mode sets the speed | 480 | CD music | **no** | Its movie player was told 50 on every console; changed too |
| Fighting Vipers 2 (2 discs) | Picture | Same numbers as the Japanese version | 560 | New | **no** | Its 50/60 page is skipped. One of the two is a beta disc with the same program |
| Giga Wing | In K-UI | Its own 60 Hz mode sets the speed | 480 | CD music | yes | K-UI has this change. Seen on the console |
| Maken X | Picture | Same numbers as the Japanese version | 512 | CD music | yes | Only the closing credits are retuned: they end about half a minute before their music |
| Marvel vs. Capcom | Picture | Its own 60 Hz mode sets the speed | 480 | Standard | yes | Its 50/60 page is skipped. 240 lines in play |
| Monaco Grand Prix Racing Simulation 2 | Picture | Its own 60 Hz mode sets the speed | 512 | CD music | yes | Same kind of change as Monaco On-line |
| Monaco Grand Prix On-line | In K-UI | Its own 60 Hz mode sets the speed | 560 | CD music | **no** | K-UI has this change. Seen on the console |
| NBA 2K2 | Picture | Not known: the game is a later program | 480 | New | yes | The change is for the title movie's program. The game itself (MAIN*.BIN) is a later program that was not collected |
| NHL 2K | Picture | Its own 60 Hz mode sets the speed | 544 | New | yes | Its 50/60 page is skipped. Same numbers as the US version as well |
| Outtrigger | Picture | Same numbers as the Japanese version | 480 | Standard | yes | Its 50/60 page is skipped. Memory card time-outs are 10 s instead of 12 s |
| PenPen | Picture and one in six | Made for 50; corrected | 480 | CD music | yes | About 170 numbers retuned |
| Plasma Sword | Picture | Same numbers as the Japanese version | 480 | CD music, own reader | yes | Its 50/60 page is skipped. 240 lines in play |
| Psychic Force 2012 | Picture | Same numbers as the Japanese version | 480 | Standard | yes | Its 50/60 page is skipped at the start and stays in the options. It is also pointed at its folder for NTSC |
| Record of Lodoss War (3 discs) | Picture | Same numbers as the Japanese version | 480 | New, combined | yes | Its 50/60 page is skipped. Three languages, three programs |
| Resident Evil Code: Veronica (9 discs) | Picture and clocks | Movement right; clocks corrected | 544 | New, combined | yes | Movement is right at 60. Its clocks are set for 50, so 155 more values put them right, 120 of them in the table of clear times (32 values in the demo disc) |
| Rogue Spear (and with Urban Operations) (4 discs) | Built, parked | Moves by measured time | 480 / 512 | CD music, own reader / New | yes | The English disc's reader is built and parked. The French and German discs need their own two places |
| Sega GT | Picture | Its own 60 Hz mode sets the speed | 512 | CD music | yes | Its 50/60 page is skipped. Same numbers as the Japanese version |
| Skies of Arcadia (2 discs) | Picture and one in six | Made for 50; corrected | 512 | New, combined | yes | Walking, sound tables and cutscene scripts are tuned for 50, on the disc too |
| Soul Fighter | Picture | Its own 60 Hz choice only changes the picture | 480 | CD music | yes | Its 50/60 page is skipped |
| Soulcalibur | Picture | Its own 60 Hz mode sets the speed | 480 | New | yes | Its 50/60 page is skipped |
| Street Fighter III: 3rd Strike | Picture | Same numbers as the Japanese version | 480 | None can | yes | Its 50/60 page is skipped. K-UI cannot start it today: its program is 14.3 MB, and K-UI takes up to 12.6 MB (12 MiB) |
| Surf Rocket Racers | Picture | Counts 60 or 30 steps a second | 512 | New | yes | Its clocks count 60 steps a second |
| Suzuki Alstare Extreme Racing | Picture | Moves by measured time | 560 | CD music | yes | It measures the milliseconds since the last picture |
| Sword of the Berserk | Picture | Its own 60 Hz mode sets the speed | 480 | New, combined | yes | Its 50/60 page is skipped. It has separate 50 Hz movies and uses the others at 60 |
| Tee Off | Picture | Same numbers as the Japanese version | 480 | New | yes | The game sets its picture 8 lines lower, as in Europe |
| Tokyo Highway Challenge 2 | Picture | Same numbers as the Japanese version | 560 | New | yes | An RGB cable already gives 60; composite gives 50 |
| TrickStyle | Picture | Moves by measured time | 560 | CD music, own reader | yes | It moves by the measured time of the last ten pictures |
| Who Wants to Be a Millionaire / Qui veut gagner des millions (2 discs) | Picture | Its own 60 Hz choice only changes the picture | 560 | New | **no** | A quiz |
| WWF Attitude (2 discs) | Picture | Counts 60 or 30 steps a second | 480 | New | yes | Its clocks count 30 steps a second. One program on both discs |

## Games that drop to 50 Hz at their main menu

They start at 60 Hz. Then the main menu uses an answer that is stored in the program, and that is 50.

| Game | Change | Why the speed is right | Lines in Europe | K-UI reader today | US version in the library | Notes |
|---|---|---|---|---|---|---|
| POD 2 | Picture | Moves by measured time | 480 | CD music | yes | Its menu uses a stored answer, and 50 is stored in the program. Its shifted picture was seen on the console |
| Speed Devils | In K-UI | Moves by measured time | 480 | CD music, own reader | yes | The same with its own stored answer. K-UI has this change, and its speed was heard on the console |

## Games that turn a US console away

| Game | Change | Why the speed is right | Lines in Europe | K-UI reader today | US version in the library | Notes |
|---|---|---|---|---|---|---|
| MTV Sports: Skateboarding | Picture | Moves by measured time | 512 | New | yes | Goes back to the console's menu |
| San Francisco Rush 2049 (2 discs) | Picture | Its own 60 Hz mode sets the speed | 560 | New | yes | One is a preview disc. K-UI's CD music reader already starts that one at 60 Hz by itself, and it played on the console. It fills lines 4 to 443 of 480, its own choice |
| South Park Rally | In K-UI | Moves by measured time | 544 | CD music, own reader | yes | K-UI has this change. Seen on the console |
| Sydney 2000 (6 discs) | Picture and one in six | Made for 50; corrected | 544 | Standard | yes | 50 is written 193 times where the US version has 60. Two sets of addresses for six discs |

## Games that show 60 Hz at the wrong speed

They look fine on a US console, but all or part of the game runs a fifth too fast. UEFA Dream Soccer and the Euro Edition of
Sega Worldwide Soccer do so on a European console too, with their own 60 Hz option.

| Game | Change | Why the speed is right | Lines in Europe | K-UI reader today | US version in the library | Notes |
|---|---|---|---|---|---|---|
| Charge 'N Blast | One in six | Made for 50; corrected | 560 | New | yes | Only its clocks are set for 50: movement right, clocks too fast |
| European Super League | Its own 50 Hz speed set | Corrected by its own 50 Hz numbers | 544 | New | **no** | Two numbers give it its own 50 set back; it paces itself by the console's clock. Read only: the run waits for a data file |
| Sega Worldwide Soccer 2000 (two versions) and Euro Edition (3 discs) | One in six | Made for 50; corrected | 560 | CD music, own reader | **no** | One step per picture; a five minute match lasts 4 min 10 s. Leave the Euro Edition's 50/60 item at 60 |
| Snow Surfers | One in six | Made for 50; corrected | 560 | CD music | yes | Retuned throughout |
| Spider-Man | One in six | Made for 50; corrected | 512 | New | yes | 124 places retuned. The US disc in the same folder needs nothing |
| UEFA Dream Soccer (4 discs) | One in six | Made for 50; corrected | 560 | CD music / New | **no** | Same engine as Sega Worldwide Soccer. Too fast even with its own 60 Hz option. Leave its 50/60 item at 60 |
| Chicken Run (2 discs) | Its own 60 Hz set | Held back by the console's clock | 512 | New | yes | It keeps its 50 Hz numbers and the console's clock holds it back: 25 or 20 steps a second instead of 30 |

### The correction, measured

How often a second the game's own functions run in the emulator. The first column is the speed the game was made for.

| Game | As sold in Europe | 60 Hz picture alone | With one in six |
|---|---:|---:|---:|
| PenPen | 48.0 | 57.3 | 47.8 |
| AeroWings | 50 | 59.8 | 50.0 |
| AeroWings 2 | 50 | 59.8 | 49.8 |
| Deadly Skies | 50 | 59.8 | 49.8 |
| Buggy Heat | 46 | 57.4 | 47.0 |
| Skies of Arcadia | 43 | 51.8 | 43.2 |
| Snow Surfers | 50 | 59.8 | 49.8 |
| Spider-Man | 50 | 59.8 | 49.8 |
| Sega Worldwide Soccer 2000 Euro Edition | 44 | 53.0 | 44.0 |
| UEFA Dream Soccer | 45 | 54.0 | 45.0 |

Sydney 2000 was checked by its loading time only: 9 seconds as in Europe, 8 with the picture alone. Charge 'N Blast stops
after 4 seconds without its data files, so its correction was seen working only that far. European Super League and
Chicken Run were read, not run.

## Games that ask 50 or 60

On a US console too. As sold, choose 60. With the list, two of them start at 60 Hz without asking. In the others every
answer gives 60 Hz. Each change was tried in the emulator. Where the page waits for a data file that was not collected,
that wait was left out for the test.

| Game | Change | Why the speed is right | Lines in Europe | K-UI reader today | US version in the library | Notes |
|---|---|---|---|---|---|---|
| Army Men: Sarge's Heroes | Every answer gives 60 | Not known: the game is a later program | 544 | New | yes | The page stays, because it asks the language too. Both answers then start the separate 60 Hz program of the disc, which was not collected |
| Bangai-O | Every answer gives 60 | Same numbers as the Japanese version | 240 | CD music | yes | 50 is marked first. Speed is right with both answers |
| Capcom vs. SNK | Every answer gives 60 | Same numbers as the Japanese version | 480 | New | yes | 50 is marked first |
| Coaster Works | Page left out | Moves by measured time | 544 | CD music | yes | 50 is marked first, and 60 can be chosen only after its test. It measures the rate it reaches |
| ESPN International Track & Field | Every answer gives 60 | Same numbers as the Japanese version | 480 | New, combined | yes | 50 is marked first. Speed is right with both answers |
| Grand Theft Auto 2 (2 discs) | Every answer gives 60 | Its own 60 Hz choice only changes the picture | 528 | New | yes | 50 and 60 both leave the picture at 60; only its test goes back to 50 |
| Heavy Metal: Geomatrix | Page left out | Same numbers as the Japanese version | 528 | New | yes | 50 is marked first; left alone for 50 seconds it takes it |
| Marvel vs. Capcom 2 | None needed | Same numbers as the Japanese version | 480 | New | yes | Both answers leave the picture at 60 |
| NBA Hoopz | Every answer gives 60 | Same numbers as the US version | 480 | CD music, own reader | yes | 50 leaves the picture at 60; only its test goes to 50 |
| Project Justice | Every answer gives 60 | Same numbers as the Japanese version | 480 | New | yes | 50 is marked first; left alone for a minute it takes 60 |
| Shenmue, discs 1 to 3 (3 discs) | Every answer gives 60 | Same numbers as the Japanese version | 480 | Standard | yes | 50 is marked first and saved. With the change, a memory card saved at 50 starts at 60 too |
| Tech Romancer | Every answer gives 60 | Its own 60 Hz choice only changes the picture | 528 | New, combined | yes | Three answers: the second is 50 |

## Games that are right by themselves

Nothing to do. They see a US console and show 60 Hz, and their speed is right for this reason:

- **Same numbers as the Japanese version (51):** Cannon Spike, Carrier, Confidential Mission, Crazy Taxi 2, Daytona USA 2001, Dead or Alive 2 (first European version), Dino Crisis, Ecco the Dolphin: Defender of the Future, Evolution, Evolution 2, F1 World Grand Prix, F1 World Grand Prix II, F355 Challenge, Grandia II, Gunbird 2, The House of the Dead 2, Incoming, Jet Set Radio, JoJo's Bizarre Adventure, Mr. Driller, Phantasy Star Online, Power Stone, Power Stone 2, Rayman 2: The Great Escape, Re-Volt, Ready 2 Rumble Boxing, Resident Evil 3: Nemesis, Samba de Amigo, Sega Bass Fishing, Sega Extreme Sports, Shenmue II, Silent Scope, Sonic Adventure, Sonic Shuffle, Space Channel 5, Spawn: In the Demon's Hand, Street Fighter Alpha 3, Street Fighter III: Double Impact, Super Magnetic Neo, Time Stalkers, Tokyo Highway Challenge, Toy Commander, Ultimate Fighting Championship, Vigilante 8: 2nd Offense, Virtua Athlete 2K, Virtua Fighter 3tb, Virtua Striker 2 ver. 2000.1, Virtua Tennis, Virtua Tennis 2, WWF Royal Rumble, Zombie Revenge.
- **Same numbers as the US version (8):** Alone in the Dark: The New Nightmare, Crazy Taxi, Donald Duck: Quack Attack, Fighting Force 2, Floigan Bros., NBA Showtime: NBA on NBC, NFL Blitz 2000, Shenmue Passport.
- **Its own 60 Hz mode sets the speed (25):** 102 Dalmatians: Puppies to the Rescue, Aqua GT, Dinosaur, Evil Dead: Hail to the King, Exhibition of Speed, Freestyle Scooter, Fur Fighters, The Grinch, Headhunter, Looney Tunes: Space Race, MagForce Racing, The Nomad Soul, Pro Pinball Trilogy, Red Dog, Roadsters, Shadow Man, Silver, Stunt GP, Tony Hawk's Skateboarding, Tony Hawk's Pro Skater 2, UEFA Striker, Unreal Tournament, V-Rally 2: Expert Edition, Vanishing Point, Wacky Races.
- **Its own 60 Hz choice only changes the picture (8):** 4 Wheel Thunder, The Flintstones in Viva Rock Vegas, Gauntlet Legends, Millennium Soldier: Expendable, Rez, Star Wars: Demolition, Toy Story 2: Buzz Lightyear to the Rescue!, Wetrix+.
- **Moves by measured time (20):** Conflict Zone, Dave Mirra Freestyle BMX, Deep Fighter, Dragonriders: Chronicles of Pern, Dragon's Blood, Evil Twin: Cyprien's Chronicles, Hydro Thunder, Jeremy McGrath Supercross 2000, Kao the Kangaroo, Le Mans 24 Hours, Legacy of Kain: Soul Reaver, MDK2, MoHo, Slave Zero, Soldier of Fortune, Spec Ops II: Omega Squad, Star Wars Episode I: Jedi Power Battles, Star Wars Episode I: Racer, Stupid Invaders, Toy Racer.
- **Counts 60 or 30 steps a second (2):** Mortal Kombat Gold, Ready 2 Rumble Boxing: Round 2.
- **US discs in the same folder (2):** Skies of Arcadia, Spider-Man.

Notes on some of them:

- **A 50/60 item in the options** (they start at 60; leave it alone): 4 Wheel Thunder, Aqua GT, Evil Twin: Cyprien's Chronicles, The Flintstones in Viva Rock Vegas, MagForce Racing, The Nomad Soul, Red Dog, Samba de Amigo, Star Wars: Demolition, Stunt GP, Vigilante 8: 2nd Offense.
- **Mortal Kombat Gold** and **Silent Scope** have such an item too. Leave it alone, or go through it to the end, or the
  picture stays at 50.
- **At 50 for a moment:** Jet Set Radio until its own 60 Hz program is loaded, and Gunbird 2 on its first loading screens
  (one number would make those 60 too).
- **Spec Ops II** and **Star Wars Episode I: Jedi Power Battles** tell their movie player 50. One number each corrects that.
  Their movies carry sound, which the player follows, so the effect should be small.
- **240 lines:** JoJo's Bizarre Adventure and Street Fighter Alpha 3. **Lower on the screen** by their own choice: F355
  Challenge by 8 lines, Daytona USA 2001 by one.
- **Wacky Races:** a memory card that a European console saved at 50 would put it at 50.
- **60 on a European console too:** Floigan Bros., Street Fighter III: Double Impact and the start of Grandia II.
- **US or worldwide discs in the same folder:** Alone in the Dark (two), Crazy Taxi, Donald Duck, Floigan Bros., NBA 2K2,
  Ready 2 Rumble Boxing, Skies of Arcadia (two), Spider-Man and Virtua Tennis.

## Games that could not be judged

Their first program shows 60 Hz on a US console. The game itself is a later program on the disc, which the collector did
not take.

| Game | Notes |
|---|---|
| 90 Minutes: Sega Championship Football | Same numbers as the Japanese version as far as its first program goes |
| Fur Fighters and Dead or Alive 2, demo disc |  |
| Iron Aces | Flight and briefing programs are separate |
| MSR: Metropolis Street Racer (3 discs) | Three versions |
| NBA 2K |  |
| NBA 2K2, US disc | US release, in the same folder |
| Phantasy Star Online Ver. 2 |  |
| Planet Ring | Its four games are separate programs |
| Quake III: Arena |  |
| Sonic Adventure 2 (2 discs) | Same numbers as the Japanese version as far as its first program goes. One is a beta disc |
| Speed Devils Online Racing | It ran at 60 pictures a second on the console |

Some games in the lists above also keep parts in later programs: Carrier, Grandia II, NBA 2K2, Rez, Sonic Adventure (its
movies), Sonic Shuffle and Time Stalkers. Their first programs were read, those parts were not.

## Windows CE games

37 startups. Six stop on a US console, and a change for each was built or tried:
KISS Psycho Circus, Super Runabout, The Next Tetris, Railroad Tycoon II, Championship Surfer and Urban Chaos.
Seventeen titles need nothing, six of them seen running on the console. For five more the run does not prove it. Details:
[Windows CE games](wince-pal-60hz.md).

## Disc menus and browsers

| Disc | Notes |
|---|---|
| DreamKey, versions 2.0 to 3.1 (6) | Browser |
| DreamOn discs (28) | Only the disc menus were read. Every demo is its own program |

## What is not in this list

- 82 discs in CD format in the same folder: unlicensed games, cheat discs and music CDs. They were not read.
- Five startups that the [library table](library-compat-world.md) has and the ten parts do not: Walt Disney World Quest
  Magical Racing Tour, Fighting Force 2 in German, a second Ultimate Fighting Championship, and two demo discs (Fur
  Fighters, Super Magnetic Neo).
- Six duplicates.

