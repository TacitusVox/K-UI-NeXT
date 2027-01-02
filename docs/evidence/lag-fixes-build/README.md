<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Three lag fixes in one package: files and results

The reasons are in [the lag study](../../lag-study-2027-01-02.md). The results below are checks on a PC. **On the console** (2 January 2027): Hydro Thunder's flashes are
gone, Panzer Front plays, Second Battle is still gummy ([results](console-2027-01-02/README.md)).

| Fix | Where | Games |
| --- | --- | --- |
| The picture stays on while the display's address changes (`TOY_HYDRO_PICTURE`) | Reader `retail-native-cdda-ht-e3efc81f3c45.kui`, 377,996 bytes: reader `sm` and one halfword | Hydro Thunder (Europe) and its later US pressing V1.020 |
| The controller queue keeps one reading, the newest (`TOY_PAD_QUEUE`) | Reader `retail-native-cdda-v8-fb162ddcb7d8.kui`, 377,324 bytes: the everyday CD music reader, Second Battle's driver check and two halfwords a program; CD music On only | Vigilante 8: Second Battle (J), Second Offense (E), Star Wars Demolition (E) |
| One number in K-UI's list of pack discs | `src/core/pack_route.c`, no reader change | Panzer Front (J) |

Not covered, their programs are not on hand: Hydro Thunder (US) V1.002, which is the owner's US disc, and the US discs of Second Offense and Star Wars Demolition.

**Package:** `KUI-All-Tests-02JAN2027-0059-CST-dc86edb9afec.zip`, 13,795,664 bytes, SHA-256
`80f0220a263d5c9ca7d92531acd17649c405913937e5d4ed988049c4555c7cf2` (`package-INVENTORY.json`, `package-README.txt`). K-UI `dc86edb9afec`, 4,038,220 bytes,
144 more than `deb300738a2a`. It also holds every file of KUI-Smash-Pack `deb300738a2a` and of both straggler ZIPs, and takes their place, with one test
list for all. Its way back is `985db8db993a`, the last K-UI that ran on the owner's console.

**Second build of v8** (2 January 2027, the owner's choice, to try once): `retail-native-cdda-v8-e26b05161460.kui`, 377,404 bytes, turns the player's
wheels twice as fast in both Vigilante 8 games (`TOY_QUICK_STEER`): full lock in 0.37 s instead of 0.72 s. Star Wars Demolition's row is unchanged.
K-UI takes it from `08219a65`. It has no ZIP of its own: it is in
`KUI-All-Tests-02JAN2027-0207-CST-36556d490d6b.zip` of `claude/project-thread-0yp3i2` (checked: both v8 files and K-UI's pin), with `fb162ddcb7d8` to go back. Results on the PC:
`reader-checks.txt` (its end), `steering.txt`, `other-readers-steering.txt`, `whole-launch-steering.txt`, `tests-steering.txt`. Not yet run on a console.

`build.sh` and `recipes/` build the readers, `package.py` the ZIP. K-UI: `SMASH_TEST=<the six Smash Pack files> tools/build_distribution_gui.sh --candidate`
at `dc86edb9`, then `tools/runtime_package.py build`. The same steps at `deb30073` gave that K-UI's delivered bytes but for the build date of KallistiOS.

| Result | What was asked | Answer |
| --- | --- | --- |
| `reader-checks.txt` | each reader by itself, its rows on the owner's programs, and the games' own routines with them | passed |
| `other-readers.txt` | every delivered CD music reader built again from the new source | all 40 the same bytes |
| `whole-launch.txt` | the five discs on hand through the whole launcher, against `deb300738a2a` | each takes the reader it should; with CD music Off the Vigilante 8 games and Star Wars Demolition do not change |
| `trial-routes.txt` | every game with a reader file of its own | 93 lines, 0 wrong; a missing or wrong file is refused |
| `tests.txt` | K-UI's launcher tests | passed but for two that already failed at `deb300738a2a` |
