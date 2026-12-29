<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Dreamcast Browser 2.62 (US)

Scripts and outputs behind
[`docs/cdda-dreamcast-browser-study.md`](../../cdda-dreamcast-browser-study.md).
Host work only: nothing ran on a console, and nothing here changes `src/`.
The programs are private. They are read in place and never copied. The
outputs hold addresses, sizes, hashes, counts and answers only.

## Inputs

- The source tree at `d6d839b8`, and the CD music reader `1897440c59f4`.
- `B2_CORPUS`: the unpacked CD-audio corpus of 20 November 2026. `GAMES`
  below is its `games` folder.
- `SDO.BIN` of Speed Devils Online (US, T17718N): from the owner's files of
  25 December 2026 (UTC), not in the corpus. It is a control only.

## Files

| File | What it is |
|---|---|
| `play_callers.py` | Does a program ever ask the drive to play a CD track, and from where? For programs with Sega's gdFs library |
| `outputs/play-callers.txt` | Its answer for the browser (disc 1440), the four earlier browser discs (1436 to 1439), and three games that do play CD tracks: POD SpeedZone (859), Puyo Puyo 4 (941) and Speed Devils Online |
| `survey.py` | The same search over all 183 discs with four or more CD tracks |
| `outputs/survey.tsv` | One row for each disc: places that start a track by number and by sector, pause, carry on. `heard` is the triage's list of 19 December |
| `ce_play.py` | The same question for Windows CE programs: do they send the disc driver the play code, and with which track number? |
| `outputs/ce-play.txt` | Its answer for the disc's 4x4 Evolution, movie, StarLancer and Swirl programs |
| `track_lengths.py` | Compares the disc's CD track lengths with every other disc and with named ones, and says how often unrelated tracks come that close |
| `outputs/track-lengths.txt` | Its answer for disc 1440, with the full POD SpeedZone (859) and Speed Devils Online (1221) named, and two other discs that hold Sega Swirl: the browser disc with SegaNet (1439) and Sega Smash Pack (1090). The second reader added the last two |
| `second_read.py` | The second reader's own search of the browser. It starts from the bytes and trusts no name: words in every form, branches and relative calls of every kind, and a walk from every word that could be an address in the program. It also runs the library's play calls in `tests/sh4_mini.py` |
| `outputs/second-read.txt` | Its answer for the browser |
| `one_cause.py` | The second reader's test that both refusals have one cause. It takes the floating-point mode arithmetic out of the start-up routine, in a copy in memory only, and asks K-UI's checks again. It needs the tools from `build.sh` |
| `outputs/one-cause.txt` | Its answer |
| `outputs/k-ui-answers.txt` | What K-UI's own launch code answers for the five browser discs and POD SpeedZone, and where its proofs stop |

## Rerun

Run the Python scripts from any folder with `python3 -I`.

    python3 -I play_callers.py GAMES/1440-*/1ST_READ.BIN
    B2_CORPUS=... python3 -I survey.py > outputs/survey.tsv        # about 100 seconds
    python3 -I ce_play.py DC.EXE DCMOVIE.EXE LANCER/GAME.EXE SWIRL/SWIRLDC.EXE
    B2_CORPUS=... python3 -I track_lengths.py 1440 859 1221 1439 1090 > outputs/track-lengths.txt
    python3 -I second_read.py GAMES/1440-*/1ST_READ.BIN > outputs/second-read.txt        # about 6 seconds

The first three programs of `ce_play.py` are in the folder of disc 1440.
Swirl's is in the folder of disc 1439 (1438 and 1090 hold the same file).

`outputs/k-ui-answers.txt` was put together from existing tools, in this
order. `TREE` is the source tree, `MAKELOG` its `make -n` output, `MODULE`
the reader, `paths.tsv` one line for each program (`ID<TAB>PATH`):

    ../cdda-b1-build/routes.sh TREE MAKELOG MODULE OUT.jsonl 1436 1437 1438 1439 1440 859
    bash ../cdda-b2-seven-games-study/route.sh TREE MAKELOG MODULE OUT.jsonl 1436 1437 1438 1439 1440 859   # its field "standalone"
    bash ../cdda-b2-seven-games-study/build.sh TREE OUT paths.tsv
    OUT/layout_steps < paths.tsv
    OUT/admit 37ff < paths.tsv

`build.sh` stops at its `records` step for these discs, because they have no
memory row. `layout_steps` and `admit` are built before that. `route.sh` and
`build.sh` are not marked as programs in the repository, so they need `bash`
in front. `one_cause.py` uses the same `OUT`:

    python3 -I one_cause.py GAMES/1440-*/1ST_READ.BIN OUT > outputs/one-cause.txt

**The second reader** (25 December 2026, UTC):

- Ran the author's scripts again in a separate folder: `play_callers.py` on
  the seven programs of the corpus and on `SDO.BIN`, `ce_play.py`,
  `track_lengths.py`, `survey.py` over the 183 discs, and the K-UI answers
  on the same source and reader. Every output came out the same.
- Added `second_read.py`, `one_cause.py`, their outputs, and two discs in
  `track_lengths.py`'s run.
- Asked `route.sh` about five discs that fail with CD music Off: 268, 354,
  484, 944 and 945. K-UI admits their start programs, so with New they go to
  its other New reader, not to the stand-alone one.
- Read by hand, with no script here: the browser's launcher (`8C07462A`),
  its start-up (`8C06DC4C`), the page commands (`8C069CDE`), the transfer
  program `GINXFER.BIN` of other discs, and the import tables of the four
  Windows CE programs.

## How far the search can be trusted

- `play_callers.py` follows names: a branch, a load of an address, or a word
  that holds it. It also lists computed jumps that land on a play routine.
  It found none in any program here.
- `second_read.py` does not follow names. Its limit: an address that the
  program works out by arithmetic, from numbers that are not the address
  itself, would show in neither script. Its control is two file calls of the
  same library, which it does find.
- Controls inside each run: the drive commands the program can send, how
  many of them are not a fixed number (none in the browser), and how many of
  the same library's other calls it finds.
- Control over many discs: 90 of the 91 discs whose CD music the owner has
  heard have a play call. The other is Unreal Tournament (US), whose start
  program is a launcher.
- Two programs use a form that the search does not know (What's Shenmue and
  Idol Janshi). `survey.tsv` says "not reached" for them.
- One program has a drive call whose command is not a fixed number
  (Roadsters E). It also has a normal play call.
