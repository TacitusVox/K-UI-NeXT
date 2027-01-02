<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Stragglers for 3.0: files and results

The build is described in [stragglers-for-3.0-build.md](../../stragglers-for-3.0-build.md), the reasons in [the study](../../stragglers-for-3.0-study.md).
Every result here is a check on a PC, except where the table below names the console.

| | Round 1 | Round 2 |
| --- | --- | --- |
| Games | Ready 2 Rumble Boxing, Sydney 2000, six discs behind a launcher | NBA Hoopz, Sega Worldwide Soccer 2000 |
| K-UI | `4c01e6aa9a88`, 4,150,188 bytes (+1,152) | `6c99cbb0ce0a`, 4,153,528 bytes (+3,340) |
| Reader | `retail-native-cdda-r2r-8a32bd833a64.kui` | `retail-native-cdda-hs-4681e129be1d.kui` |
| ZIP | `KUI-Stragglers-1-01JAN2027-2240-CST-4c01e6aa9a88.zip` | `KUI-Stragglers-2-01JAN2027-2309-CST-6c99cbb0ce0a.zip` |
| Package | `package.py`, `README.template.txt`, `package-*` | `package2.py`, `README-2.template.txt`, `package2-*` |
| Console | not run | not run |

`build.sh` and `recipes/` build the two readers. `whole_launch.py` starts the owner's own programs through the whole Games launcher.

| Result | What was asked | Answer |
| --- | --- | --- |
| `reader-checks.txt`, `reader-checks-2.txt` | each reader by itself: its rows, the boot screen, the stop page's offsets, sizes and stacks | passed |
| `other-readers.txt`, `other-readers-2.txt` | every delivered reader built again from the new source | all 39 the same bytes, each round |
| `whole-launch.txt`, `whole-launch-2.txt` | the discs on hand, new K-UI source against the old, each setting, first and repeated launch | they start; with CD music Off nothing changes but round 1's six launcher discs |
| `trial-routes.txt`, `trial-routes-2.txt` | every game with a reader file of its own | each keeps its file; a missing or wrong file is refused |
| `tests.txt` | K-UI's launcher tests and the layout rules | passed |

## NBA Hoopz's start (2 January 2027)

Console, 01:09 CST: NBA Hoopz stopped right after "bootstrap 2" with reader `4681e129be1d`. From the owner's two photos of the stop page: reader 4681E129BE1D, code
00000100, WHICH 0000000B, AT A05F6C18 (the last register the worker had read), LBA 0001D1B1, 150 sectors, destination 0C7931E0. The cause and the repair are in
[the build's document](../../stragglers-for-3.0-build.md#nba-hoopzs-start).

| | |
| --- | --- |
| Reader | `retail-native-cdda-hs-073694024ec2.kui`, recipe `recipes/hs2`; takes the place of `4681e129be1d` on the card, the same file name |
| `hoopz_start.py`, `results/hoopz-start.txt` | the game's own search for its music, before and after: the same answer, and no read before the track |
| `results/reader-checks-3.txt` | the reader by itself: passed |
| `results/other-readers-3.txt` | every other delivered reader built again from the new source |
| `results/whole-launch-3.txt`, `results/tests-3.txt` | the five discs through the whole Games launcher, and K-UI's tests |
| Package | `package3.py`, `README-3.template.txt`, `package3-*`: one ZIP with everything of KUI-All-Tests bf49d4932a9a |

K-UI `e253e01639cb`, 4,038,212 bytes (no change against `bf49d4932a9a`), ZIP `KUI-All-Tests-02JAN2027-0129-CST-e253e01639cb.zip`, SHA-256
`64e7dbfa51fa4abe553de585fb0c4b4cc250fa0c4fd702787afaee7614d41dba`. Its source differs from `bf49d4932a9a` in this reader's build, size and CRC-32 only.

## NBA Hoopz's second stop, and Rogue Spear (2 January 2027)

Console, 01:44 CST: NBA Hoopz stopped again, reader 073694024EC2, code 100, WHICH 0B, command 11, LBA 0001D1FC, 150 sectors. Rogue Spear (US) was refused:
98 tracks, and the reader K-UI chose lists 64. Causes and repairs are in [the build's document](../../stragglers-for-3.0-build.md#nba-hoopzs-start).

| | |
| --- | --- |
| Reader | `retail-native-cdda-hs-349448205060.kui`, recipe `recipes/hs3`; the same file name on the card |
| `hoopz_start.py`, `results/hoopz-start-4.txt` | the game's own search against the reader's real disc service and run reader: the console's two stops, and today's rows that end |
| `results/reader-checks-4.txt`, `results/other-readers-4.txt` | the reader by itself: passed; 41 of 41 other readers the same bytes |
| `results/whole-launch-4.txt`, `results/tests-4.txt` | the five discs, and Rogue Spear's European launcher under the US number, through the whole launcher; K-UI's tests |
| Package | `package4.py`, `README-4.template.txt`, `package4-*`: everything of KUI-All-Tests e253e01639cb |

K-UI `36556d490d6b`, 4,038,404 bytes (+192 against `e253e01639cb`), ZIP `KUI-All-Tests-02JAN2027-0207-CST-36556d490d6b.zip`, SHA-256
`2d2adfee019c6794566a8e9547f315e0fc40c5a410436a8eb14aca79e7f92f69`. It also holds the lag thread's reader v8 `e26b05161460`. Not run on a console yet.
