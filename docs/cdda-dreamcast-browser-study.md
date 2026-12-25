<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Dreamcast Browser 2.62 (US), study

Written 24 December 2026 (CST). Cause 8 of
[what is left](cdda-what-is-left.md). Paper work: nothing was built, and no
source changed.

Tags: [code] read in this repository at `d6d839b8`; [program] read in the
owner's program; [host] a host run
([evidence](evidence/cdda-dreamcast-browser-study/README.md)); [console]
the owner's runs; [record] an earlier document; [inference]; [estimate].

**Second reader, 25 December 2026 (UTC).** The recommendation stands: no
build, no launch, and the disc comes off the list of causes.

- **Checked:** every script, and K-UI's answers, came out the same again.
  That the browser never asks for a CD track was searched again by other
  means, and the library's play calls were run to see that they are what
  this page says ([`second_read.py`](evidence/cdda-dreamcast-browser-study/second_read.py)).
  The launcher, both refusals, the counts and the records named here were
  read again.
- **Corrected:** what K-UI's screen says (section 3); that both refusals
  have one cause, and where the memory pool lies (3); how a demo starts,
  and whose tracks 5 to 7 are (2.2); that option C needs four files, not
  three (5); that the list changes in six places, not one (7).
- **Added:** what the records say about the demos with CD music Off (4).

## In short

- **What is wrong: nothing that a CD music fix could cure.** The browser
  never asks the drive to play a CD track. Nothing in the program leads to
  its "play a track" call.
- **The four long tracks are not the browser's.** It can start demos from
  the same disc, and one of them, 4x4 Evolution, asks for track 4. Track 7
  fits the Speed Devils Online demo. Whose tracks 5 and 6 are is open, and
  nothing here depends on it.
- **What fixes it: no fix is recommended.** K-UI refuses the disc with CD
  music On, for a real gap in its checks. A small build could close the gap,
  and the browser would then play no CD music. CD music Off gives that
  already.
- **Odds that it plays CD music at its first launch:** none, with any
  reader.
- **The full games have their own CD music.** 4x4 Evolution and POD
  SpeedZone already play theirs in K-UI. Speed Devils Online is cause 13.
- **Cost:** no build, no launch, no file.
- **Next step:** the list only. The disc moves to the demo discs that are
  "not a CD music fault". That leaves 14 causes instead of 15. Section 7
  names the six places to change.
- **To use the disc:** CD music Off, as K-UI's own screen says when it
  refuses the disc [code]. With Background loading New, K-UI then sends it to
  the stand-alone New reader [host]. Nobody has tried it on the console.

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

The list has more program files than the table [host, second read]. None of
these is on hand:

- `SDONLINE/SDODREAMON.BIN`, of the same size as the program beside it, and
  `TOTD/TEAPOT.BIN` (1,145,100 bytes).
- `SAMPLE.BIN` (204,576 bytes) and a Windows CE kernel in the folder of each
  of the three Windows CE demos. On Sega Smash Pack a `SAMPLE.BIN` of that
  size is what the menu starts, and it starts Windows CE [record:
  [the Virtua Cop 2 notes](vc2-ce-vmu-integration.md)].
- `GINXFER.BIN`, which starts a demo (section 2.2), and small files of 14,856
  bytes, `MAIGO.BIN` and `TOTD/SG_DPLDR.BIN`. On Smash Pack `MAIGO.BIN` is the
  way back to the menu [record].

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

Five things say that the search is right:

- **The same library's other calls are found.** 23 other entry points use
  the same table. The browser uses 8 of them, at 26 places [host].
- **A second search by other means agrees** [host:
  `outputs/second-read.txt`]. No word at any place in the file holds one of
  these entry points in any form. No branch and no relative call lands on
  one. A walk from 12,570 starting points, which follows every jump table,
  reaches none of them. It does reach two other calls of the library that the
  browser is known to use. Run on the host, the entry points send the
  commands that this page says.
- **There is no more browser code on the disc** [host: the disc's file
  list]. Its own folder holds pages, pictures, sounds, two fonts and a sound
  driver. One more file there, `SPACE`, is exactly 1 MiB and not on hand. The
  browser names no such file.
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
  loads the program and a small transfer program, `GINXFER.BIN`, at the top
  of memory (`8C07462A`). It leaves the folder and the number at `8C0080F0`
  to `8C0080FD` and jumps to the transfer program, which copies the demo over
  the browser and starts it. Sega's disc library then moves every track
  number the demo asks for by that number less 4 (`8C1A4BF0`; the same code
  is in the full POD SpeedZone and Speed Devils Online). That is how one disc
  holds the CD tracks of several demos.
- **The transfer program does not ask either** [program, second read]. This
  disc's copy is not on hand, only its size, 8,436 bytes. Five other discs
  carry one file of that size, the same byte for byte (CRC-32 `688C64ED`):
  Unreal Tournament, Quake III, Smash Pack, Speed Devils Online and Looney
  Tunes [record]. That file calls nothing in the drive.
- **4x4 Evolution** [program, host: `outputs/ce-play.txt`]. `DC.EXE` opens
  the CD drive and sends Windows CE's play code. The only track number it
  ever sends is **4**.
- **The other Windows CE programs cannot ask** [host]. StarLancer, Swirl and
  the movie player do not import the call that sends the drive a command.
- **POD SpeedZone and Speed Devils Online** probably ask [inference]. Their
  demo programs are not on hand, but both full games ask for CD tracks
  [host]. Typing of the Dead's full game has no long CD track [record].

**Whose tracks 5, 6 and 7 are is open** [host: `outputs/track-lengths.txt`].
Only the lengths speak, and they are a hint, not proof. The same music has
the same length on two discs, or differs by one or two whole seconds.

- **Track 7** is exactly one second shorter than the full Speed Devils
  Online's track 7. By chance: 0.2%.
- **Track 6** has two candidates. It is 0.04 seconds longer than POD
  SpeedZone's first CD track, which is near but not a whole second (by
  chance: 0.4%). It is exactly one second longer than the only long CD track
  of the browser disc with SegaNet (1439; by chance: under 0.05%). Smash Pack
  has a track of that length too. This disc, 1439 and Smash Pack all hold
  Sega Swirl, and 1439 holds no other demo. But Swirl's program cannot ask
  for a CD track, and the older browser disc 1438 holds Swirl without such a
  track. So track 6 may be one that nothing plays.
- **Track 5** matches nothing.

`GINSU.INI` (937 bytes) would name each demo's first track. It is not
needed: nothing below depends on it.

## 3. Why K-UI refuses it today

Both refusals that earlier pages named are real. The three other checks
that were run pass [host: `outputs/k-ui-answers.txt`]:

| Check | Answer |
|---|---|
| Controller driver | Found: family 1, send `8C1E8B7C`, start `8C1E8640` |
| Controller set-up | **Refused** at `vmu_native_layout.c` line 830. The call is at `8C06DCCA`, through `8C1A54E8`. Its two buffers are plain numbers (`8C30BA60`, `8C317A80`). Between the two loads the program adjusts the floating-point mode, and no rule allows that arithmetic there |
| Memory library | Found: family 1, start `8C19F8C0` |
| Where the memory pool starts | **Not proved.** K-UI's start-up model stops at `8C06DC80`, where the program reads the floating-point mode. The call comes just after, at `8C06DC98` |
| Exits | Pass, family 9 |

**Both have one cause** [host, second read: `outputs/one-cause.txt`]. The
start-up routine sets the floating-point mode again before six of its seven
calls. The start-up model stops at that arithmetic. The same arithmetic
pushes the load of one buffer out of the few instructions that the
controller check reads. With it taken out, in a copy in memory only, both
checks pass and K-UI's whole launch check says yes.

**What the owner sees** [code: `games_native_cache.inc` lines 228 to 236].
K-UI's screen says "Only standalone New can take this game, but it has no CD
music. Set CD music Off". Without the stand-alone New reader on the card it
asks for Background loading Off too. "SDK not recognized; the stage would
stop" is only in the log. The first version of this page gave a third text,
which is for programs that the stand-alone reader cannot take either.

**Could rows for this exact program close both gaps?** Yes [program]. The
controller row needs its two buffers, which are plain numbers. The pool row
needs the pool's bounds. They were read by hand and are plain numbers too:
`8C3DE540` to `8CFD0000`, 12,524,224 bytes. Neither row was written, because
the browser would still play no CD music.

## 4. Options

| | What it takes | What the owner gets |
|---|---|---|
| **A. Take it off the list (recommended)** | Six small changes in the list | The disc as it is, with CD music Off. No launch spent |
| B. Let the browser in with CD music On | Two rows in K-UI for this exact program, one K-UI build, one launch [estimate]. The launch check would then pass [inference: section 3]. What would stop the browser after that was not read | The browser, with no CD music |
| C. Start one demo in the browser's place | For POD SpeedZone or Speed Devils Online: four files from the owner; a direct start that can name a file in a folder (today only in the root [code: `native_direct_start.h`]); the launcher's bytes at `8C0080F0` (only Sega Smash Pack's loaders write them [code]); then each demo's own checks and launch. Not for 4x4 Evolution: a direct start runs a plain program, and that demo needs Windows CE [code] | At most about six and a half minutes of music (tracks 5 to 7) in two demos |
| D. Follow the browser's menu into its demos | Loaders made for this disc's exact files. K-UI has that for one disc, Sega Smash Pack: about 6,500 lines, with no CD music part [code] | Every track that a demo asks for |

**Why A:**

- **B gives nothing to hear.** The reader plays a track when the program
  asks, and this one never asks. The demos would not play theirs either: the
  browser loads a demo over itself, and over the reader's part that sits in
  its memory [inference]. The launchers of Unreal Tournament and Rogue Spear
  do the same, and the console restarted [console, record:
  [Unreal Tournament](cdda-unreal-diagnosis.md),
  [A1 spec](cdda-a1-direct-start-spec.md)]. The
  [hand-over study](cdda-f2-handover-spec.md) gives the reasons in section 3,
  and leaves nine discs like this one with CD music Off (its section 8).
- **C and D are for demos of games that the owner has in full.** The owner
  confirmed 4x4 Evolution's CD music on 22 November, and POD SpeedZone has
  been the control of many rounds [record:
  [accepted progress](accepted-progress.md)]. A fix for Speed Devils Online
  belongs to the full game.
- **It is the same choice as before.** The exit study recommended leaving
  out six launcher and browser discs [record:
  [group B](cdda-group-b-exit-study.md), decision 3].

**Would the demos start with CD music Off?** Not tried. What the records say
[second read]:

- **For it.** The stand-alone New reader keeps nothing in the program's
  memory [code: `Makefile.native-standalone-general`]. Two discs whose
  launcher uses the same transfer program worked on a reader that keeps
  nothing there: Unreal Tournament (US) on the stand-alone New reader, and
  Quake III on a test reader, on 2 November [console, record:
  [Unreal Tournament](cdda-unreal-diagnosis.md), "Why CD music Off works"].
- **Against it.** Quake III and three demo discs fail with CD music Off too
  [console, record: [roadmap](cdda-finish-roadmap.md), Out of reach]. But
  K-UI gives those to its other New reader, which does keep a part in the
  program's memory [host; record: [Test 89](cdda-background-test-89.md)]. So
  they say little about this disc.
- **The three Windows CE demos** are the least sure. For that step Smash Pack
  needed loaders of its own [record].

If the owner ever finds that the browser fails with CD music Off too, it
belongs in the second row of the list's section C, not the first.

**No build spec follows.** There is no commit, module, ZIP or console run to
describe. No other cause can share a build with this one.

## 5. If the demos are ever wanted

Only at the owner's word, and only as option C:

1. **Files from the owner's copy of this disc:** `GINSU.INI`,
   `POD/POD.BIN`, and both programs of the `SDONLINE` folder, `1ST_READ.BIN`
   and `SDODREAMON.BIN`. Only `GINSU.INI` says which of those two the menu
   starts. No launch. `tools/kui-launcher-files-bundle.py` collects files by
   name. Reading cannot replace them: they are in no bundle on hand [host].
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
  other programs). Six places change. The numbers are for this disc alone,
  against today's list:
  1. "about 15 causes, not 49" becomes 14.
  2. "about 15 first launches instead of 49" becomes 14.
  3. The heading of section A: 13 discs, 7 causes.
  4. Row 8 of section A goes. The other causes keep their numbers, because
     other pages use them.
  5. The heading of section C: 17 discs.
  6. The first row of section C: 10 discs, with this one named.

  The total of 49 does not move. The discs in A and B, which a fix could
  still help, go from 33 to 32.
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

- Which demo owns track 5, 6 or 7, and whether each of them has a player at
  all. `GINSU.INI` gives each demo's first track. Only the demo programs say
  what they ask for.
- Whether the demos' music is also in the full games. The lengths suggest it
  for track 7. For track 6 they fit two demos. The full 4x4 Evolution's track
  lengths are not on hand.
- Whether Windows CE moves the 4x4 demo's track number too, as Sega's disc
  library does. The demo's kernel is not on hand. It asks for one track
  either way.
- Which demos the menu really offers. Its pages were not read.
- Whether the browser starts from K-UI with CD music Off, and whether its
  demos then run. Never tried. Section 4 gives the records for and against.
- What would stop the browser once K-UI let it in. Its pool is large
  (section 3). Its sound driver and its restarts were not read, on purpose.
- What is in the files that are not on hand: `SPACE`, `TEAPOT.BIN`,
  `SDODREAMON.BIN`, the three `SAMPLE.BIN`, and this disc's own `GINXFER.BIN`.
  They could change what is said about the demos. They cannot make the
  browser ask for a CD track.

## 9. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| Move the disc in the list | Opus, low | off |
| Option C, only at the owner's word and with the four files: a study | Opus, high | off |
| Anything else for this disc | none | off |
