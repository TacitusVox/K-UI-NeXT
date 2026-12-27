<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music On by default, the virtual VMU for tested games only, and the last sweep

27 December 2026, at the owner's request. **Checked on a PC, not run on a console.** What the two rules do, and their lists:
[game-defaults.md](../../game-defaults.md).

Tags: [console], [count] a run on a PC or a count from the records, [code], [inference].

## Source

| Commit | What |
|---|---|
| `dc061082` | The problem report names the seven newest CD music readers. An older gap that `tests/test_problem_report_images.py` found |
| `1ccfc78e` | K-UI: the virtual VMU only for the 21 games tested with it |
| `d245d546` | K-UI: CD music On by default for 177 discs; K-UI's build ID |

No reader input changed (the hash in `config/distribution.json` is the same), so no reader was rebuilt.

## Checks on a PC

- **"Use virtual VMU" On, a game off the list:** the launch gets the same map and the same bytes as with the setting Off, with the CD music
  reader, with the everyday reader and for a game K-UI starts directly ([test](../../../tests/test_games_native_cdda_route.py)) [count].
- **On the list:** launched as before; the music reader still refuses a virtual VMU there. Only Toy Commander (US) is on both lists, and
  it keeps its own reader [count].
- **From a disc:** a game off the list boots as with the setting Off, with no card prepared ([test](../../../tests/test_disc_vmu_launcher.c)) [count].
- **The music list:** every row matches its own disc; another version or size does not, nor does a card without the reader or another card
  slot ([test](../../../tests/test_games_cdda_identity_io.c)) [count]. It caught one error of mine: versions such as V0.002 did not match.
- **The options:** music On from the first look, a saved Off kept, "Restore defaults", the baseline, a disc with no playable track, Windows CE
  ([test](../../../tests/test_shell.c)) [count].
- **`check_gui_lines.py`** passes ([K-UI](results/kui.txt)). **K-UI is 4,134,456 bytes, 12,584 more** than `1b6339077629`: about 5 KB is the lists and the
  code, the rest is padding between its parts.
- **The host suites:** `make test` passes, with 1,855 Python tests [count]. The launch, updater and card image suites: **pending** at this commit.

`package.py OUT KUI_RUNTIME` makes the ZIP, `KUI-CD-Music-On-By-Default-27DEC2026-1518-CST-d245d546e405.zip`, 12,086,437 bytes, SHA-256
`bb8891ed9cf65db44c9707d70296bf444dbc59d30b81d53366e38cadc047d5e4`: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).

**Not checked:** a launch of every listed disc with the new default (their programs are not on this PC); the time the added file look-up takes when a listed
game's page opens; no second reader of the change.

## The last sweep

The owner: "The CDDA video issue diagnosis thread counted 400+, but I think it was counting certain games twice or thrice". **Yes.** That number
is the 426 discs of the upload of 20 November with any CD track in the disc's main area. They are 292 titles as written, about 285 games once
spellings are merged; the rest are other regions and versions [count].

| | Discs | Titles as written |
|---|---:|---:|
| With such a track (not Windows CE) | 426 | 292 |
| Four or more tracks: what this work counted | 183 | 134 |
| One to three tracks | 243 | |
| Of these, over 100 s of track | 74 | |

- **With four or more tracks nothing else is missing.** Every such disc in the US, Japanese and world surveys is in the 187 [count]. A disc in none of
  those lists would not show.
- **The 74 were not studied for CD music.** The other 169 hold up to 100 s, often one short filler track. [The list](sweep.tsv), from
  [`sweep.py`](sweep.py), has each disc's length and K-UI's launch answer of 19 December. Whether a game plays its track is not in it. Later readers
  start more games, so today's answers may be better.
- **21 of the 74 could be launched then.** Left of them after the ones already played or run: Arabian Nights (U), NBA Showtime (E), NFL Blitz 2000 (U, two versions, and E),
  Striker Pro 2000 (U), Magic: The Gathering (J), Memories Off Complete (J), Soldier of Fortune (E), Pro Yakyu Team o Tsukurou (J) and its
  special edition, one demo disc, and what look like the trial discs of two games that play, Zusar Vasar and F1 World Grand Prix II (J) [inference].
  - Already run: Kanon, Close To and Yume no Tsubasa asked for no CD track, The Nomad Soul neither; Nasubi no Heya played 1.5 s, slowly; Tetris 4D 3.8 s,
    then paused by the game. NFL Blitz 2001 (U) stopped at a disc request on 11 December [console].
- **53 were refused then** and would need a study each if the game does play its track. The known games among them: Ready 2 Rumble Boxing, Sydney
  2000, Sega Worldwide Soccer 2000, NBA Hoopz, Shenmue, Garou / Fatal Fury: Mark of the Wolves, The Last Blade 2, Aero Dancing i.
- **Windows CE** discs are not in any of these numbers; they are the next stage.
