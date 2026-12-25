<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: Shutokou Battle, trial version (Japan), with CD music, paper study

For [the study](../../cdda-shutokou-trial-study.md). 24 December 2026 (CST).
Host work only. No reader or K-UI was built for delivery, no source file of
the tree changed, and nothing ran on a console. One trial link of the planned
reader was made for the room and the tests, and deleted. The owner's program
(`1146-6107134-SHUTOKOU-BATTLE`, 1,089,504 bytes, CRC-32 `8001924A`) is
read in place. These files hold addresses, sizes, hashes and counts, never
program bytes or disc data.

**Second read, 25 December 2026 (UTC):** every script was run again and gave
the same output. Then `run.sh` ran on `691b5806`, the thread's head with
Cleopatra Fortune merged, with every step but `precedents` and `all426`. The
trial link is the same file there. Two outputs differ: `make` in two line
numbers of an error text, and `kui`, where K-UI grows by 2,116 bytes instead of
2,080. `outputs/` holds the run on the page's own base, `555a58db`.

- Changed for that: `run.sh` patches without backup files, and its launch
  answers take the `routes.sh` that fits the tree; `replay.py` links one more
  source file where the tree has it.
- New: `second_read.py`.

One command makes every file in `outputs/` (about 15 minutes on a busy
machine):

    B2_CORPUS=CORPUS SCRATCH=FOLDER bash run.sh

- `CORPUS`: the unpacked 20 November bundle, with `games/`.
- `FOLDER`: an empty folder outside the tree, about 115 MB. The script makes
  patched copies of the source there and works on them. The trial link is in
  `FOLDER/link`, with the label `000000000000`. Delete the folder afterwards.
- Name steps to run only those: `run.sh facts heap`. A step writes
  `FOLDER/out/STEP.txt`. A step that needs the trial link makes it.

| File | What it answers | Step, output |
|---|---|---|
| `facts.py` | Who the disc is, the libraries, the two start-up copies compared, the pool, each place that asks for a restart, the tracks, and the sound driver file on four related discs | `facts` |
| `second_read.py` | The second reader's additions: which race the player can start, when a battle asks for a CD track and what plays before that, the result menu, the disc commands, the drive's state, and Test 88's line for this sound driver file | `second-read` |
| `precedents.py` | What the owner's saved files say: restarts counted by a reader with the DIRECT32 replay, each sound driver version seen, and each launch of this disc and of two discs with the same system library | `precedents` |
| `room.py` | The room left in the planned reader, its sizes and the word it publishes, from the trial link | `link` |
| `twin_restart.py` | The planned row and its proof in the stage's own source, six restarts in a row through the restart handler of the trial link, and what a reader without the row does | `heap` |
| `heap_tests.sh` of [round 2b](../cdda-f1-later-round-2b/) | The tree's own five heap tests, as the planned commit changes them, on the trial link with the owner's programs | `readertests` |
| `build_link.sh`, `twin_pad.py`, `pad-harness.diff` | The game's own controller driver through both start-up copies, with the reader's worker source at its two hooks, with and without fix S | `pad` |
| `twin_serial.py` | The reader's two entries in the game's interrupt table across the restart, by the reader's own admission code; and the processor registers the second copy writes | `serial` |
| `replay.py`, `replay.c` | K-UI's record of this game, made with its planned switches, through the record code of the reader's stage | `replay` |
| `same_sections.py` | One stage object of the reader compiled five ways, and K-UI's four objects compiled three ways, by the console's compiler: what each switch changes | `stage`, `kui` |
| `routes_cmp.py` | K-UI's own launch answer, today's source against the planned one: for three programs, then for all 426 | `routes`, `all426` |
| `reader-commit.diff` | The planned reader commit with its two test changes. **Not applied to the tree** | used by `link`, `heap`, `readertests`, `pad`, `serial`, `replay`, `make`, `stage` |
| `kui-commit.diff` | The planned K-UI commit (the switch, its gate and a comment). **Not applied to the tree** | used by `replay`, `tests`, `kui`, `routes`, `all426` |
| `run.sh` | All of it. Its step `make` shows what the new switch does to the recipe's commands; its step `tests` runs K-UI's two host tests that know the row | `make`, `tests` |

The launch answers come from
[`routes.sh`](../cdda-b1-build/routes.sh) of round B1. At `691b5806` that one
does not link any more, and `run.sh` takes the one in
`docs/evidence/cdda-cleopatra-build/`, which only that tree has.
`pad-harness.diff` changes a test's harness for this folder only. It is not
part of the planned commit.

**What stands in for what**

- **The planned reader is a trial link**, not a release build: the everyday
  recipe with `TOY_HEAP_DIRECT=1 TOY_TWIN_START=1`, from the patched copy.
  `heap` and `readertests` run its restart handler; `routes` and `all426` give
  its file to K-UI's launch check.
- In `heap` the game's own start-up, heap start, allocation and release run in
  the SH-4 model of `tests/`.
- `pad` and `serial` compile the reader's source for the PC. In their
  start-up the heap start, the graphics and the disc library are stand-ins
  that only answer. The heap start is what `heap` runs.

**Limits**

- The models have no picture, no sound, no drive and no real time. An
  interrupt comes only where a test puts one.
- `facts.py` finds a flag's writes by following the pointer from each
  place that loads it, in a straight line and over a bounded distance. It
  is a search, not a proof that no other write exists. It missed one: the
  disc library's error call-back sets mask 2 through the object's own address
  (`second-read`). That does not happen with this reader (the page's section
  3).
- `precedents.py` counts the files kept in this repository. A run whose
  files the owner did not send is not in them.
- `readertests` skips the cases of the US Unreal Tournament, whose file of
  that row is not in the bundle, and one that needs a second build. Round 2b
  skipped the same.
