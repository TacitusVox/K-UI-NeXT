# Test 105: no more read-ahead windows after three fail as stored

Status: **passed on the console, 5 December 2026: the measured
baseline.** Seven reports from build `0b7ba38f8142`
([reading](evidence/cdda-background-test-105/console-2026-12-05/reading.txt)).
POD SpeedZone, PAL Toy Commander and ChuChu Rocket, two launches each:
the rule never acted (`ER` 0, `ST` 0, `SRC` 1), no ring run dry, no play
refused or lost, no first error, rates inside each game's earlier
sessions. The forced launch of ChuChu Rocket gave the model's row
exactly (`OW` 3, `ER` 3, `WT` 0, `BAD` 6, `ST` 33, `SRC` 0) and the game
played with its music. The owner: little difference in the forced
launch; "Toy Commander might have had some slight lag in the normal
test. Nothing substantial". The reports show no cause for that; it was
not compared with `CONTROL/`. On launch times, the owner: "Didn't notice
anything substantial with launch times." (No stopwatch times were asked
for; the README's two lines asking for a short list of the launches were
not read as a request.)
Toy Commander's first run on Test 104's rows: it leaves a spare timer
free and every stream had it. Built and delivered the same day.
Build `0b7ba38f8142`, module-only, against K-UI `8e1161da2808`. Baseline
and `CONTROL/`: Test 104 (`1693ca28a8cd`,
[record](cdda-background-test-104.md)). The spec is
[the EDC rule's study](cdda-edc-rule-study.md), "The round's spec"; this
page says what was built and measured and where it departs from the
spec. Evidence: `docs/evidence/cdda-background-test-105/`
([checks](evidence/cdda-background-test-105/host-tests.txt)).

The owner, 5 December 2026: "Build From the spec either the B2 study or
the EDC study, whichever you think I should test first." The EDC round
went first: it is the smaller change, it gives Toy Commander its owed run
on Test 104's code, and B2's round 1 counts on the worker's room after
this round's row.

## What changed

The reader loads ahead of the game through *windows* and accepts a sector
into one only if the sector's own check words (EDC) agree. On an image
whose stored sectors fail that check every window would fail first, and
each read would then take the plain path late. None of the owner's images
is known to do this.

With `TOY_WIRE_SHUT=1`: a window that holds nothing for the game is given
up when its next sector fails its check a second time running, read whole
by the low reader. After three such windows in a row, with no sector
accepted between them, no window is opened for the rest of the session
and every read takes the plain path. The check itself is unchanged.

| Commit | What | Changes in the module |
|---|---|---|
| `892c9f9a` | The rule | One function of the auxiliary, `toy_wire_rewind` (164 to 232 bytes) |
| `38ffba75` | `TEST 105` and the row `CD E OW ER WT BAD ST SRC` | The worker's report function and its text |
| `0b7ba38f` | The forced launch's build, `TOY_WIRE_SHUT_CONTROL` (test only) | Nothing with the switch off: commit 2's module byte for byte |

The row: windows opened for ordinary reads, given up for an error, given
up because a waiting read saw no growth for a quarter second, sectors
that failed their check, the rule's word (bits 0 to 3 the row of counted
windows, from bit 4 their count), and the flag that makes the disc a
source of windows (1 yes; 0 no, or ended by the rule; 2 a data track
stored as 2,048-byte sectors, which has no windows from the start).

## Delivered

`KUI-CD-Music-Reader-Test-105-05DEC2026-0524-CST-0b7ba38.zip` (SHA-256
`6fe31fbcfc5d6309479be559dc1bb1b1c904d50f56009cb2a3418be996a50ce4`),
manual copy, module-only. No K-UI, updater package, bank or user data.

| File | Build | Bytes | Payload CRC32 | SHA-256 |
|---|---|---:|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `0b7ba38f8142` | 353,260 | `078F71A7` | `2729962b...f677` |
| `FORCED/KUI/apps/games/retail-native-cdda.kui` (one launch only) | `0b7ba38f8142`, row `CD EC` | 353,196 | `DAA40DB7` | `f1f62dbc...90ca` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (Test 104's bytes) | `1693ca28a8cd` | 353,068 | `0BBC8915` | `b2e4db4a...28f2` |
| `KUI/SURVEY/STREAM.TXT` (blank report file, 100 slots) | ID `2e6a300c9f4d5ac2b2d2ad7ab88403ac` | 154,112 | | `9bda3bc7...8746` |

Full hashes and the retained files:
[inventory](evidence/cdda-background-test-105/package-INVENTORY.json),
[README](evidence/cdda-background-test-105/package-README.txt). The
delivered module is kept as
`evidence/cdda-background-test-105/retail-native-cdda-0b7ba38f8142.kui`;
it is the next round's `CONTROL/`.

## Measured on the computer

- **Preservation.** Every new switch off, at Test 104's label: Test 104's
  delivered file byte for byte. With the rule on, at one label: both low
  readers, the VMU profile and both workers equal in every byte; in the
  auxiliary one function differs and 80 are equal (63 moved by 68 bytes).
  The row changes the worker's report function and text only.
- **Room.**

  | Place | Test 104 free | Test 105 free |
  |---|---:|---:|
  | Auxiliary, main code | 416 | 348 |
  | Auxiliary, front page | 2,600 | 2,600 |
  | Kept block | 8 | 8 (not measured apart) |
  | Private stack | 1.61 times | 1.61 times |
  | Worker | 1,600 | 1,504 |
  | Report text at its widest | 181 places | 102 |

- **The rule's model.** 34 cases, every row of the spec's table with the
  study's counts and every request's data checked; the model's existing
  scenarios pass with the switch on and the rule's word is 0 in each. 15
  of 15 wrong versions caught. The forced build on the model: three
  windows, then none, at three paces.
- **Linked, on the delivered and the forced file.** The linked checks
  with both stack audits, VGA (and `make test-game-vga`, 64 profiles),
  package, the installed K-UI's admission of all three files,
  `check_gui_lines.py --installed-has 72ffad13`. Main has not moved.
- **One independent read** before packaging: nothing that stops
  delivery; five findings, in the checks file.

## Where this departs from the spec

- **The forced launch's game.** The spec says "best a game whose disc
  calls are on record, Evolution or Evolution 2". The README names ChuChu
  Rocket: it is one of the round's three games, so the forced launch
  stands beside its own two unforced launches the same day.
- **Launch times.** The spec asks for K-UI-to-bootstrap and
  bootstrap-to-game noted apart on a first and a repeat launch. The
  README asks for two launches of each game and whether a start took
  longer than the owner is used to. No stopwatch times are asked for; a
  slower start is followed up with `CONTROL/` on that game.
- **`TOY_WIRE_SHUT_CONTROL` without `TOY_WIRE_SHUT`** is ignored by the
  recipe, not refused as the spec says. No build is affected.
- **The linked checks also ran on the forced file**, which the spec does
  not name; it goes on the owner's console for one launch.
- **The report tool** got one sentence after the read (what `SRC` 2
  means), in a commit of its own. No build byte changes.

## Not established

- Anything on a console. The rule has acted on the computer's model only.
- That a window given up for an error comes out on a console as on the
  model. It has never happened there; the forced launch is its first.
- Whether the forced game calls the disc often enough for the rule to be
  reached (at only a few calls a second each window ends by the quarter
  second instead, as today).
- What moving 63 of the auxiliary's functions by 68 bytes does to the
  rates. Test 104 moved the main code by 400 bytes and no rate moved.
- On the verified title, the count of movie-path failures in the one call
  where the rule ends the windows (reasoned by the read, not run).
- A window dropped after the quarter second with the rule on, a request
  above the reader's largest slice, and a movie in the forced build have
  no scenario.
- `toy-wire-host-tests`, the recipe's older collection, stops at
  `tests/test_toy_wire_report.c:423` on the untouched Test 104 source and
  on this round's alike; what stands behind that point in the target did
  not run. Not repaired here.

## Console test

Virtual VMU Off, Background loading New (X), CD music On, cold CD boot,
K-UI `8e1161da2808` confirmed on Diagnostics first. POD SpeedZone, PAL
Toy Commander (a real VMU in A, nine or ten minutes) and ChuChu Rocket,
each launched twice, the report saved on the second. Then one launch of
ChuChu Rocket with the `FORCED/` file, and the main file copied back.

Hoped for: the three as in Test 104, with `OW` above 0, `ER` 0, `ST` 0,
`SRC` 1 in the new row. Forced: the game plays, perhaps loading more
slowly, with `OW` 3, `ER` 3, `WT` 0, `BAD` 6, `ST` 33, `SRC` 0 under
`CD EC`. What each other outcome means is in the
[spec's table](cdda-edc-rule-study.md#console-test).

Reading the result: medium effort if every row is as hoped; the
strongest model at max only for a diagnosis. Ultracode off.
