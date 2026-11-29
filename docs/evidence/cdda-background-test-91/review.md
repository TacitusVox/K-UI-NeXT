# Test 91: the reviews and what was done with them

Every finding below was checked by a second, independent agent before it
counted. "Fixed" names the commit; "labelled" means the record's Known
limits or the README say it.

## The design (workflow `wf_40cfdcaf-a22`, 29 November 2026)

Five maps of the code, one design, three critics (correctness,
compliance, the console round). Gaps and what was done:

| Gap | Done |
|---|---|
| The CE line's pinned single-read line was split (blocking) | Kept verbatim; the binding proof is taken in its own statement (`72ffad13`) |
| An unused static refusal function stops two `-Werror` test builds | `cdda_refusal_tests()` in the same commit |
| R11 said "Set CD music Off" with the standalone module absent | Its presence is looked for, never opened; the setting follows (`72ffad13`) |
| No host test prepared a launch on the new route | `tests/test_games_native_cdda_route.*` (`2644b155`), with the 0x801-against-0x1 equality |
| Music only with MANATEE and NAMIHEI drivers, unlabelled | A log line, the README and the record |
| The identity line scrolled off Diagnostics | Logged last, beside the result |
| R1 writes no launch timing | The README asks for no timing file after R1 |
| CD music On then Off leaves New (X) | Tested and in the README |
| Non-SCI storage read the module first | Refused first (`72ffad13`, then `2644b155`: as 0x800 does) |
| Cooked data tracks unlabelled | A log line |
| No sign of the Virtual VMU need on the options page | A hint while Virtual VMU is On |
| The Standard binding changed silently | Kept as Main's documented `vga-standard.h`, stated in the README, the inventory and `gui-lines.json` |
| The KallistiOS banner | The library's banner rebuilt with the owner's date (only `banner.o` differs) |
| Toy Commander's and MDK2's route untested on the adapters | The route test installs the actual adapter files |
| The round: first and repeat, Tetsuman, data collection, return to normal play, failure signs, the control | The README's round (Mr. Driller twice, Tetsuman's save, File Manager copies, Virtual VMU back On, signs with actions, the control first) |

## The change (workflow `wf_392f2009-bbd`)

| Finding | Severity (checked) | Done |
|---|---|---|
| R4 says "Set CD music Off" for games of 81 tracks or more, which the installed 64-slot New module refuses too | important | Both settings (`60a9b95e`) |
| A Toy Commander or MDK2 size without its CRC is read twice (the owner's PAL Toy Commander), then plays no music | minor | Labelled |
| R1 leaves an older timing file | not a defect | The README already asks for none |
| The options group did not cover the options-page label, Advanced, the baseline | minor | Covered (`f2043d3c`) |
| With Standard selected, nothing points to the CD music reader | minor | A hint (`f2043d3c`) |
| The README's File Manager copy steps miss B up, A open and A Copy | important | Rewritten from the code's own texts |
| The README stated the cause as fact; misdescribed the files; missed the round's rules; the Diagnostics first line needs UP; three sign texts; the Diagnostics lines uncaptured; the binding unmentioned | minor | Each corrected; a Check executable step captures the lines |
| The record draft missed commits, labels and the decision rule | minor | Added |
| The packager did not check the Diagnostics line or the VGA-checked bytes | minor | Asserted |
| The owner's standalone and physical modules unchecked | minor | The launcher's own checks by role (`owner-admission.log`) |

## The tests (workflow `wf_c3d5fda1-d35`)

59 mutations of the K-UI change, each in a fresh worktree: 50 caught.
Of the 9 survivors, 4 are equivalent (the same condition held elsewhere),
2 are error paths no commit claims, and 3 were findings:

| Finding | Done |
|---|---|
| The session-control fixture was refused by the toggle check first | A session-control module with the toggle and mode slot (`8e1161da`); the session check's removal now fails the test |
| No test of a GD-ROM in BIN/CUE form (unreachable from the menu) | Labelled |
| A home-made VGA companion of Toy Commander's size without its CRC takes the CD music reader on the companion | Labelled (neither title in the VGA catalogue; the owner's VGA display is out of use) |

## The route test's own findings

| Finding | Done |
|---|---|
| A disc no CD music launch can use read the reader first, and asked for a missing file | Refused first, as 0x800 is (`2644b155`) |
| The double read above | Labelled |
| Toy Commander on SCIF read its program before the same refusal | Gone with the first fix |
| A blank map record is admitted as 64 slots, as the combined module is | Kept: R4 refuses where the audio does not fit |
| The early 0x802 refusal leaves no reason for Diagnostics | Before this change; unchanged |
