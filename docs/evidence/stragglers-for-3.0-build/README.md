<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Stragglers for 3.0: files and results

The build is described in [stragglers-for-3.0-build.md](../../stragglers-for-3.0-build.md), the reasons in [the study](../../stragglers-for-3.0-study.md).
Every result here is a check on a PC. **Nothing has run on a console yet.**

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
