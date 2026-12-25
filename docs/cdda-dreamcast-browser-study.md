<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Dreamcast Browser 2.62 (US), study

Written 24 December 2026 (CST). Cause 8 of
[what is left](cdda-what-is-left.md). Paper work: nothing was built, and no
source changed.

Tags: [code] read in this repository at `d6d839b8`; [program] read in the
owner's program; [host] a host run
([evidence](evidence/cdda-dreamcast-browser-study/README.md)); [console]
the owner's runs; [record] an earlier document; [inference]; [estimate].

## In short

- **What is wrong: nothing that a CD music fix could cure.** The browser
  never asks the drive to play a CD track. Nothing in the program leads to
  its "play a track" call.
- **The four long tracks belong to demos on the same disc**, which the
  browser can start. The 4x4 Evolution demo asks for track 4. The other
  three fit the POD SpeedZone and Speed Devils Online demos.
- **What fixes it: no fix is recommended.** K-UI answers "SDK not
  recognized" because of two real gaps. A small build could close them, and
  the browser would then play no CD music. CD music Off gives that already.
- **Odds that it plays CD music at its first launch:** none, with any
  reader.
- **The full games have their own CD music.** 4x4 Evolution and POD
  SpeedZone already play theirs in K-UI. Speed Devils Online is cause 13.
- **Cost:** no build, no launch, no file.
- **Next step:** one line in the list. The disc moves to the demo discs that
  are "not a CD music fault". That leaves 14 causes instead of 15.
- **To use the disc:** CD music Off. With Background loading New, K-UI sends
  it to the stand-alone New reader [host]. Nobody has tried it on the
  console.

## 1. The disc

| | |
|---|---|
| Disc | Sega Dreamcast Browser 2.62, US, `MK-51142` V2.613 |
| Start program | `1ST_READ.BIN`, 3,604,480 bytes, CRC-32 `B1C8A382`, SHA-256 `9d8c7650…58b4448a` |
| Long audio tracks | 4 to 7: 167, 61, 119 and 216 seconds |
| Libraries | gdFs 1.08 (Sega's disc library), Shinobi 1.62 |

Its file list names six demos beside the browser [host]:

| Demo | Program on the disc | Kind | CD tracks in the full US game [record] |
|---|---|---|---|
| 4x4 Evolution | `DC.EXE`, 1,638,439 bytes, on hand | Windows CE | 7 |
| POD SpeedZone | `POD/POD.BIN`, 1,658,692 | Sega library | 7 |
| Speed Devils Online | `SDONLINE/1ST_READ.BIN`, 2,518,772 | Sega library | 9 |
| StarLancer | `LANCER/GAME.EXE`, 955,964, on hand | Windows CE | none |
| Typing of the Dead | `TOTD/TOTD.BIN`, 1,114,572 | Sega library | none |
| Sega Swirl | `SWIRL/SWIRLDC.EXE`, 340,480, on hand from three other discs | Windows CE | no disc of its own on record; its songs are WAV files |

`DCMOVIE.EXE`, on hand, only shows a movie.

## 2. Who plays the tracks

### 2.1 The browser: never

A program built with gdFs reaches the drive in four steps. All four were
read in the browser, from the drive back to the program [program, host:
`outputs/play-callers.txt`]:

1. **One routine talks to the drive** (`8C1C8B08`). It is used at 12 places,
   each with a fixed command number. Only two of those commands play CD
   audio: 20 (by track) and 21 (by sector).
2. **The driver routines** that send them (`8C1C1922`, `8C1C1944`) are named
   once each, in the driver's own table.
3. **The library routines** that use that table (`8C1A4BF0`, `8C1A4CFC`,
   and `8C1A4F5A`, which carries on after a pause) are named once each, in
   the library's own table.
4. **The entry points** that a program calls (`8C19F808`, `8C19F820`,
   `8C19F872`) are named **nowhere**: no call, no branch, no stored address,
   and no computed jump lands on them. The same holds for pause
   (`8C19F838`, `8C19F850`).

Four things say that the search is right:

- **The same library's other calls are found.** 23 other entry points use
  the same table. The browser uses 8 of them, at 26 places [host].
- **There is no more browser code on the disc.** Its own folder holds pages,
  pictures, sounds, a font and a sound driver, and no other program [host:
  the disc's file list].
- **The menu agrees** [program]. A page on the disc can give the browser
  four commands (`8C069CDE`): play an MPEG file, play an ADX file, a memory
  card command, and start a program. There is none for a CD track.
- **It finds the call where music is known to play** [host:
  `outputs/survey.tsv`]. It was run on all 183 discs that carry four or more
  CD tracks. Of the 91 that the triage of 19 December counts as heard, 90
  have a play call. The one without is Unreal Tournament (US), whose start
  program is only a launcher.

### 2.2 The demos: yes

- **How a demo starts** [program]. The "start a program" command looks the
  name up in `GINSU.INI` and takes three things from there: the program, its
  folder, and `FirstGDDA`, the number of its first CD track. The browser
  loads the program, leaves the folder and that number at `8C0080F0` to
  `8C0080FD`, and jumps. Sega's disc library then moves every track number
  the demo asks for by that value (`8C1A4BF0`; the same code is in the full
  POD SpeedZone and Speed Devils Online). That is how one disc holds the CD
  tracks of several demos.
- **4x4 Evolution** [program, host: `outputs/ce-play.txt`]. `DC.EXE` opens
  the CD drive and sends Windows CE's play code. The only track number it
  ever sends is **4**.
- **The other Windows CE programs cannot ask** [host]. StarLancer, Swirl and
  the movie player do not import the call that sends the drive a command.
- **POD SpeedZone and Speed Devils Online** [inference]. Their demo programs
  are not on hand. Both full games ask for CD tracks [host]. Typing of the
  Dead's full game has no long CD track [record]. So tracks 5, 6 and 7 are
  theirs by exclusion.
- **The lengths agree for two of the three** [host:
  `outputs/track-lengths.txt`]. Track 6 is 0.04 seconds longer than the full
  POD SpeedZone's first CD track. Track 7 is exactly one second shorter than
  the full Speed Devils Online's track 7. For one track against one game,
  chance gives a match like these less than once in 200 tries. Track 5
  matches nothing.

`GINSU.INI` (937 bytes) would name each demo's first track. It is not
needed: nothing below depends on it.

## 3. Why K-UI refuses it today

Both gaps that earlier pages named are real. The three other checks that
were run pass [host: `outputs/k-ui-answers.txt`]:

| Check | Answer |
|---|---|
| Controller driver | Found: family 1, send `8C1E8B7C`, start `8C1E8640` |
| Controller set-up | **Refused** at `vmu_native_layout.c` line 830. The call is at `8C06DCCA`, through `8C1A54E8`. Its two buffers are plain numbers (`8C30BA60`, `8C317A80`). Between them the program adjusts the floating-point mode, and no rule allows that arithmetic there |
| Memory library | Found: family 1, start `8C19F8C0` |
| Where the memory pool starts | **Not proved.** The start-up model never reaches the call |
| Exits | Pass, family 9 |

On the console K-UI says "The CD music reader can't recognize this game's
system library" [code: `games_native_cache.inc` line 223].

**Could rows for this exact program close both gaps?** The controller row:
yes, its buffers are plain numbers. The pool row: probably, once its bounds
are read by hand [inference]. Neither was written, because the browser would
still play no CD music.

## 4. Options

| | What it takes | What the owner gets |
|---|---|---|
| **A. Take it off the list (recommended)** | One line in the list | The disc as it is, with CD music Off. No launch spent |
| B. Let the browser in with CD music On | Two rows in K-UI for this exact program, one K-UI build, one launch [estimate]. What would stop it next was not read | The browser, with no CD music |
| C. Start one demo in the browser's place | For POD SpeedZone or Speed Devils Online: three files from the owner; a direct start that can name a file in a folder (today only in the root [code: `native_direct_start.h`]); the launcher's bytes at `8C0080F0` (only Sega Smash Pack's loaders write them [code]); then each demo's own checks and launch. Not for 4x4 Evolution: a direct start runs a plain program, and that demo needs Windows CE [code] | About six and a half minutes of music in two demos |
| D. Follow the browser's menu into its demos | Loaders made for this disc's exact files. K-UI has that for one disc, Sega Smash Pack: about 6,500 lines, with no CD music part [code] | All four tracks, each in its demo |

**Why A:**

- **B gives nothing to hear.** The reader plays a track when the program
  asks, and this one never asks. The demos would not play theirs either: the
  browser loads a demo over itself, and the reader is set up for one program
  only [inference]. Rogue Spear's launcher does the same, and the console
  restarted [console, record: [A1 spec](cdda-a1-direct-start-spec.md)].
- **C and D are for demos of games that the owner has in full.** The owner
  confirmed 4x4 Evolution's CD music on 22 November, and POD SpeedZone has
  been the control of many rounds [record:
  [accepted progress](accepted-progress.md)]. A fix for Speed Devils Online
  belongs to the full game.
- **It is the same choice as before.** The exit study recommended leaving
  out six launcher and browser discs [record:
  [group B](cdda-group-b-exit-study.md), decision 3].

**No build spec follows.** There is no commit, module, ZIP or console run to
describe. No other cause can share a build with this one.

## 5. If the demos are ever wanted

Only at the owner's word, and only as option C:

1. **Files from the owner's copy of this disc:** `GINSU.INI`,
   `POD/POD.BIN` and `SDONLINE/1ST_READ.BIN`. No launch. Reading cannot
   replace them: they are in no bundle on hand [host].
2. **What each would say.** `GINSU.INI`: whose track is whose. The two
   programs: whether K-UI's launch check admits them.
3. **Stop there if either program is refused.** New rules for a demo are not
   worth it beside the full games.

## 6. When to stop and ask

- Before any build, file request or launch for this disc. This page gives no
  reason for one.
- If a program turns up on it that is not a demo of another game and asks
  for a CD track.

## 7. Corrections to earlier pages

- [cdda-what-is-left.md](cdda-what-is-left.md): this disc is not a CD music
  cause. It belongs in section C, first row (demo discs whose menu starts
  other programs). Section A becomes 13 discs with 7 causes. Section C
  becomes 17 discs, its first row 10. The total of 49 does not move. The
  discs in A and B, which a fix could still help, go from 33 to 32.
- The same page says "183 have a real CD soundtrack", and
  [cdda-coverage-plan.md](cdda-coverage-plan.md) (line 154) calls them "real
  soundtracks". The number counts discs with four or more CD tracks in the
  main area. It does not say that the start program plays them. In 14 of the
  183 it never asks [host]: six launchers (Unreal Tournament US, Speed
  Devils Online E, Rogue Spear, Looney Tunes, Quake III E and U) and eight
  menus (this browser, Sengoku Turb F.I.D., DreamOn 1, 4 and HW2, Dreamcast
  Magazine 1, Dreamcast Generator J and U). Two more were not judged: What's
  Shenmue and Idol Janshi.
- [cdda-per-game-triage.md](cdda-per-game-triage.md) (row B8) and
  [cdda-group-e-study.md](cdda-group-e-study.md) name the two refusals
  correctly. They treat the browser as a disc whose music waits for them,
  and it has none.
- This study's own brief said that none of the demo programs is on hand.
  Three are: 4x4 Evolution's and StarLancer's in the bundle of 20 November,
  and Swirl's from discs 1090, 1438 and 1439.

**One thing for section C, not studied here.** Five of its nine menus do
hold code that asks for a CD track: Dreamcast Magazine 3, 5 and 8, Dreamcast
Express Extra and Visual Park [host]. Nobody has read when it runs.

## 8. What is not established

- Which demo owns track 5, 6 or 7. Only `GINSU.INI` says so for certain.
- Whether the demos' music is also in the full games. The lengths suggest it
  for tracks 6 and 7. The full 4x4 Evolution's track lengths are not on hand.
- Whether Windows CE moves the 4x4 demo's track number too, as Sega's disc
  library does. The demo's kernel is not on hand. It asks for one track
  either way.
- Which demos the menu really offers. Its pages were not read.
- Whether the browser starts from K-UI with CD music Off, and whether its
  demos then run. Never tried.
- What would stop the browser after the two refusals. Its pool's size, its
  sound driver and its restarts were not read, on purpose.

## 9. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| Move the disc in the list | Opus, low | off |
| Option C, only at the owner's word and with the three files: a study | Opus, high | off |
| Anything else for this disc | none | off |
