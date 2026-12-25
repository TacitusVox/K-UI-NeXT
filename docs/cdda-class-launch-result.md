<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the class launch of 9 December 2026

Status: **a console result, 9 December 2026 (CST).** No build. It is the
one launch the roadmap asked for, with its four optional discs
([roadmap](cdda-finish-roadmap.md), 1.1).

The owner: "Everything control seemed to run very well, aside from Speed
Devil's Online which booted, was kind of sluggish, and then crashed getting
to the start screen. Unless you have ideas right off the bat, shelve Speed
Devils Online as an edge case".

## What ran

- **The reader:** every report names build `116aa23527c4`, the low-keep
  CD music reader [console]. For every game but Freestyle it matches
  `36d3b303a1cd` (rule E1) [code: low-keep record].
- **The K-UI:** the survey file does not name it. The roadmap's baseline is
  `2ef39f4e2f3c`; the owner's check of the Diagnostics line was not
  reported here [not established].
- **Settings:** Background loading New (X), CD music On, Virtual VMU Off
  (each slot is a CD music reader launch) [console].
- **Evidence:** the survey file `STREAM.TXT` (SHA256 `3f5829ad…df09f0a`)
  and its decoding by `tools/toy_cdda_report.py`, in
  [evidence/cdda-class-launch-2026-12-09](evidence/cdda-class-launch-2026-12-09/).
  Slots 7 to 11 are this sitting. Slots 0 to 6 are earlier launches
  already recorded.

## Results [console]

| Slot | Disc | The owner | Report |
|---|---|---|---|
| 7 | POD SpeedZone (US, T-17713N) | Ran well | 91.6 s of music, rings run dry 0. MANATEE 1.01.37 on channels 61 and 62. 2 plays ended by the game's own disc reads (Test 102's rule) |
| 8 | Aqua GT (PAL, T40509D 50) | Ran well | 62.3 s of music, dry 0. AUDIO64 1.90f, channels 62 and 63, none taken by the game. No stop page |
| 9 | Speed Devils Online (T17718N, 506,932 bytes; the E1 records list it as PAL) | Booted, sluggish, crashed reaching the start screen | None saved |
| 10 | MDK2 (PAL, T12501D 50) | Ran well | 29.1 s of music, dry 0. AUDIO64 1.90b. The game took the music's channels 4 times and held them 1.3 s in all; the music came back 3 times. Paused on track 17 at the save |
| 11 | Toy Ranger (J, HDR-0052) | Ran well | 25.9 s of music, dry 0. AUDIO64 1.80g, channels 62 and 63, none taken |

## What it settles

- **Rule E1 on the TAIL32 allocator:** POD SpeedZone is that class's
  check, and it runs and plays. With KOF Dream Match 1999's check of
  DIRECT32, both of E1's kinds have now run [console, record].
- **Toy Ranger, Aqua GT and the PAL MDK2 play.** They move from "a known
  risk" to "heard". The PAL MDK2's gaps were as predicted and short: 1.3 s
  in about 30 s of music. No port rule is needed unless the owner hears
  them as a fault [inference].
- **Aqua GT's** restart of its whole start did not show in this play. Not
  ruled out for longer play [inference].

## Speed Devils Online: shelved

At the owner's word, as an edge case. No quick fix is known:
- No report was saved, and no page was described, so the stop is not
  located [console].
- Its forerunner, Speed Devils, is shelved for CD music. With the CD music
  reader its race did not fit in the game's pool beside the lease, and
  with fix 5b no music played ([shelved.md](shelved.md)) [record].
- A slow game that then stops is the pattern in
  [lease-starves-pool.md](lease-starves-pool.md): a reader's lease taken
  from a pool the game fills gradually [inference, not established for
  this disc].
  *Corrected 25 December 2026:* that is not what this crash shows. The
  launcher copies the game over the reader
  ([study](cdda-speed-devils-online-study.md)).
- Whether it runs with CD music Off was not tried here.

The first step if picked up: a launch with CD music Off, then, if that
plays, the RAM map at its usual settings, as for Speed Devils.

*Corrected 25 December 2026:* neither is needed. K-UI has to start the game
itself, `SDO.BIN`, and leave the launcher out
([study](cdda-speed-devils-online-study.md)).

## Not established

- The K-UI build of this sitting.
- Speed Devils Online's stop: where and why.
- Longer play: the reports cover 26 to 92 s of music per disc.
