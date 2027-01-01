<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Discs with one to three CD audio tracks, 1 January 2027

Source of [the test list](../../cdda-few-tracks-tests.md). Metadata only.

- `program-answers.tsv`: the 60 programs on hand, matched by SHA-256. `program`
  is a host reading with `cdda-dreamcast-browser-study/play_callers.py` (calls
  of gdFs commands 20 and 21), not a console result. `not settled` means the
  walk did not reach the calls. `kui_2027_01_01` is K-UI's launch answer.
- `few-tracks.tsv`: all 243 discs with a group each; `make_list.py` writes it
  from the corpus, the answers of 19 December and the file above.
- "Same filler track" means five or more differently titled discs share the
  exact track length in sectors. That is an inference from lengths.
- The three US discs the corpus lacks (T36807N, T-9706N, T40212N) are not in
  the TSV.
