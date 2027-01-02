<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Discs with one to three CD audio tracks, 1 January 2027

Source of [the test list](../../cdda-few-tracks-tests.md). Metadata only.

- `program-answers.tsv`: 60 programs on hand on 1 January, and the regular games the owner then sent
  (`tools/kui-collect-programs.py`), matched by SHA-256. `loader only` and `asks in second program`: the boot
  file hands over to another program (`GINXFER.BIN`); Soldier of Fortune's `SOF.BIN` was read, Striker Pro
  2000's `GAME.BIN` and `FRONT.BIN` were not. `program`
  is a host reading with `cdda-dreamcast-browser-study/play_callers.py` (calls
  of gdFs commands 20 and 21), not a console result. `not settled` means the
  walk did not reach the calls. `kui_2027_01_01` is K-UI's launch answer.
- `few-tracks.tsv`: all 246 discs with a group each; `make_list.py` writes it
  from the corpus, the answers of 19 December and the file above.
- "Same filler track" means five or more differently titled discs share the
  exact track length in sectors. That is an inference from lengths.
- Byte for byte the same boot program: Omikron US and Europe; NBA Showtime US and Europe; the Soldier of Fortune
  loader US and Europe.

Corrected on 1 January 2027, after two games failed on the console: eight discs moved to `needs a fix first`
([why](../../cdda-few-tracks-failures.md)). `READY` is only the launcher's answer; it does not show that a game runs.

Places in the programs (static reading, addresses of the US copies):

- NFL Blitz 2000 (V2.000): the game's sound-call player `8C0B435C` has an entry type that plays a stretch of the
  track by sector (`8C0B3890` sets it up, `8C0B3FE0` starts it). About 200 places make sound calls.
- Arabian Nights: the music player's disc entry (`8C0A5500`) plays a stretch by sector; the bank named `Music` is
  played from the routine that loads `title.tdb` (`8C069EE0`).
- Soldier of Fortune (`SOF.BIN`): one call, track 5 with repeat 15 (for ever), at `8C1364D6`, in the routine that runs
  `menus/reset.cfg` and clears the play statistics.
