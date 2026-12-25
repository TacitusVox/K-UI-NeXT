<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: stream ports round 1, the port-split list (delivery)

Built, read and packaged 12 December 2026 (CST). Run on the console the
same day: every game played its music; Jet Coaster Dream 2 showed no
picture ([Console result](#console-result-12-december-2026)). **Accepted
by the owner 12 December**; Jet Coaster Dream 2 shelved.

- Study: [cdda-stream-ports-study.md](cdda-stream-ports-study.md).
- Spec: [cdda-stream-ports-spec.md](cdda-stream-ports-spec.md).
- Build checks: [evidence/cdda-stream-ports-round-1](evidence/cdda-stream-ports-round-1/README.md).
- The owner's words: "Do commits A and B in one reader then run one
  independent read on Opus at high" and "Yes, package on Opus medium".
  One reader holds both behaviour changes, for one console round. That
  departs from the letter of the one-behaviour-per-round rule, by the
  owner's choice (spec, 5).

## What changed

One file: the CD music reader. K-UI stays `70cec325e38a`. Every other
reader keeps its bytes.

- Commits:
  - `948759b9` A: the port-split list (switch `TOY_PORT_SPLIT`, needs
    `TOY_CDDA_OUTPUT=1`) with four rows: Coaster Works (E) and (US),
    Jet Coaster Dream 2 (J), Boku no Tennis Jinsei (J). The stage
    rewrites the game's split call from 0/64/0 to 0/62/2.
  - `87b0cf7e` B: the three Bangai-O rows (E, US, and Bakuretsu Muteki
    Bangaioh J). The same rewrite, and the engine's 29 voice pairs
    become 28 (three more edits each).
  - `a74158d5`: tests only. `fbdac344`: the reader-inputs record.
- The new reader [count]: build `87b0cf7e4123`, 365,052 bytes, SHA-256
  `971504bfa0cf78c7c17e742d6c57f4551696a17ce0d545518ae3acd76702a701`,
  payload CRC32 `941D4D47`. Kept as
  `evidence/cdda-stream-ports-round-1/retail-native-cdda-87b0cf7e4123.kui`.
- Recipe: `99d6c6eb6b93`'s plus `TOY_PORT_SPLIT=1`
  (`evidence/cdda-stream-ports-round-1/build.sh`).
- Room [count]: the stage grew 616 bytes for A and 912 for A and B
  (the spec estimated about 0.75 and 1.1 KiB; its stop rule was
  2 KiB). Stage end `8CED5228` → `8CED55A8`, 174,680 bytes below
  `8CF00000`. The worker is unchanged: 4,612 bytes stay free below its
  stack.

## Checks

From the build record [program, count]. All outputs are in the
evidence folder.
- Switch off at label `99d6c6eb6b93`, in clean worktrees at four
  commits: the accepted reader's bytes `81a6e354…`.
- The other four readers' bytes are unchanged; 24 CE recipes, 0 differ.
- Part by part against the baseline: low readers and the worker image
  differ in the label only (the worker's fix-up table in its hash
  words, as every round); auxiliary image and VMU profile identical.
- The host test on synthetic cases and on all seven original programs,
  with Bangai-O (US)'s VGA list in both orders: pass.
- The linked test of the list (7 profiles, 30 edits, order, 5 applies,
  stage end), and the three apply counts: pass.
- K-UI `70cec325e38a`'s admission of this exact file (122 cases),
  `runtime_package verify`, the VGA check and `make test-game-vga`,
  `test-game-tv60`, `test-game-low-keep`: pass.
- `check_gui_lines.py --installed-has 7b22fd20`: pass.
- Placement of the 426 programs at the old and new stage end:
  identical.
- Known failures only, each also at the baseline: the page-relocate
  test's line 135; the route re-bind test with its built-in sizes;
  `make test-toy-test-switches` (the same six files at `9f1c5887` and
  `fbdac344`). The TV 60 Hz test's "stage main does not read PDTRA"
  shows on the B build only: one address word that the Bangai-O rows
  moved decodes as a load, so the test's filter drops the real read.
  `tv60-check.txt` reads it at the instruction level. It passes on A's
  build and on the control.
- Not done: the six readers of `tools/build_startup_fixes.py` were not
  rebuilt. The read below found that the switch is undefined there, so
  nothing of the block is compiled [code].

### Where the spec was wrong

From the build record. None changes the reader's behaviour.
- 4.3: `readers.sh` does not build the start-up fix tool's six readers,
  so it cannot show the copied stage file compiles to nothing there.
- 6.3: the program's address is a constant propagated into the shared
  VGA apply, not an argument of the list's apply. The linked test
  checks it there.
- 6.4: stage main cannot be "the control's apart from addresses": the
  identify step is inlined into it by design.
- 6.1: the host test takes fourteen paths from B on; at A it took
  eight.
- 6.2: the expected list leaves out the worker's fix-up table.

### The independent read

One read, on Opus at high effort, of A and B against the spec's
sections 3 and 4. Nothing that would misbehave on a console.
- Each row against `site-words.txt` and against the seven programs:
  size, CRC-32, SHA-256, product, version, area slot and boot file
  match. Every expected halfword is present. The split call's pattern
  occurs once in each program, at the row's first edit [program].
- Original against patched code in all seven: the call goes from
  (0, 64, 0) to (0, 62, 2). Only the listed bytes change: 7 in each of
  the four, 10 in each Bangai-O [program].
- Bangai-O's three extra edits: the queue's limit, the direct routine's
  base and the flush's rotation become 28. The game then uses ports
  0..61 [program].
- The header equals the memory-fit list's, apart from names and the
  head comment, with every guard kept. With the switch off nothing of
  the block is compiled. Only the CD music reader's recipe sets it
  [code].
- An apply fires only on an exact match. Every edit is checked before
  any write, so no partial edit can be left. The apply runs at the
  handoff, with the operand cache off, before the cache invalidation
  and the jump to the game [code].
- Nits: if a word changes between the identify step and the handoff,
  the line shows but nothing is written (as memory-fit and low keep);
  one Bangai-O loop still clears 29 toggle bytes, one more than used,
  which is harmless.
- Not checked by the read: that Bangai-O's library answers a 0 handle
  safely at fade (taken from the study's `library-run.txt`); the
  divide helper's remainder; the stage's other resume paths in
  `retail_stage.S` (if one skipped the handoff, the edits would not
  apply); the tests commit; the study's port-use claims for the four.

## Delivered

- `KUI-CD-Music-Stream-Ports-12DEC2026-1415-CST-87b0cf7e4123.zip`,
  439,806 bytes, SHA-256
  `4864d5e5e3aca3bca87182d9749c78ce4bae92f2da3b0553cd8c195927619b9e`.
  - `KUI/apps/games/retail-native-cdda.kui`: the new reader.
  - `KUI/SURVEY/STREAM.TXT`: blank, 100 slots, ID
    `D16B471AA63775C55D62B05EF572E16B`, SHA-256 `21bf26b6…1d9c0f70`.
  - `CONTROL/KUI/apps/games/retail-native-cdda.kui`: `99d6c6eb6b93`,
    the accepted reader, its delivered bytes.
  - `README.txt`, `INVENTORY.json`, `SHA256SUMS.txt`. Copies are in the
    evidence folder as `package-*`.
- No K-UI, no KUP, no updater catalog entry, no bank, no user data.
- Packager: `evidence/cdda-stream-ports-round-1/package.py`.

## The round

Settings: Background loading New (X), CD music On, Virtual VMU Off; a
cold boot each time; the report saved at the end of each run.
- Run 0: Jet Coaster Dream (J) on the reader already on the card,
  before the new reader is copied. Music expected, no line.
- Runs 1 to 4 on the new reader: Coaster Works (US), Jet Coaster
  Dream 2, Boku no Tennis Jinsei, Bangai-O (US). Each should show
  `CD MUSIC PORTS:` and its product at launch.
- Runs 5 to 7, optional: Coaster Works (E), Bangai-O (E), Bakuretsu
  Muteki Bangaioh.
- Controls: ChuChu Rocket, POD SpeedZone (US), Toy Commander (PAL), with
  no line.
- What each result would mean: spec, 9.3.

## Console result, 12 December 2026

The owner's words: "Everything seemed to work great, with the exception
of Jet Coaster Dream 2 which...I think the music worked? There was no
video output though. I heard music and the buttons on my controller
seemed to work". The report:
[`evidence/cdda-stream-ports-round-1/console-2026-12-12/`](evidence/cdda-stream-ports-round-1/console-2026-12-12/owner-notes.txt),
ID `D16B471AA63775C55D62B05EF572E16B`, 8 slots, every one build
`87b0cf7e4123` [console].

| Game | Driver, ports | Music | Dry | Read again /s | Overruns /s | Rebuilt |
|---|---|---:|---:|---:|---:|---:|
| Coaster Works (US) | MANATEE 2.00.09, 62 and 63 | 66.0 s | 0 | 0.71 | 2.3 | 6.5% |
| Jet Coaster Dream 2 (J) | MANATEE 2.00.09, 62 and 63 | 21.0 s | 0 | 4.81 | 149 | 7.7% |
| Boku no Tennis Jinsei (J) | MANATEE 2.00.09, 62 and 63 | 54.8 s | 0 | 0.46 | 1.6 | 6.5% |
| Bangai-O (US) | MANATEE 2.00.09, 62 and 63 | 177.1 s | 0 | 0.15 | 0.75 | 6.4% |
| Bangai-O (PAL) | MANATEE 2.00.09, 62 and 63 | 43.8 s | 0 | 0.14 | 1.3 | 6.6% |
| Toy Commander (PAL), control | AUDIO64, 62 and 63 | 93.2 s | 0 | 2.11 | 11.8 | 7.6% |
| POD SpeedZone (US), control | MANATEE 1.01.37, 61 and 62 | 146.1 s | 0 | 0.51 | 1.4 | 6.4% |
| ChuChu Rocket, control | MANATEE 2.00.09, 62 and 63 | 46.2 s | 0 | 0.26 | 3.5 | 6.9% |

- **The split worked on all five discs of the list that ran** [console]:
  output playing, reason none, no key dropped, no channel taken, no
  error, no ring run dry. Each was silent before on the same settings
  (Tests 84, 88, 89 and 102; B2 round 1).
- **The controls play as before**, with no error. Toy Commander's rates
  are near its CONTROL run of room round 2 (2.07 and 12.3 a second), not
  near that round's build run (3.71 and 28.4) [console]. One run each.
- **Jet Coaster Dream 2: music, and no picture.** The report holds no
  field for the picture. Its card overruns, 149 a second, are about
  twelve times Toy Commander's and about sixty times the other discs';
  their cause is not shown [console, inference]. The game's boot header
  claims a VGA box (device field `0799A10`, bit 0x10), as do the other
  three Coaster/Jet Coaster discs [program]. Earlier records do not say
  whether its picture showed in Test 89 (28 November, silent with
  reason 4) [record]. Whether the reader causes the missing picture is
  not established.
  *Corrected 25 December 2026:* the reader does cause it [host]. The block
  for the game's drawing lists misses by 16,736 bytes beside the reader. The
  overruns have a likely cause too
  ([study](cdda-jet-coaster-dream-2-study.md)).
- **Not run:** Jet Coaster Dream (J) on CONTROL (run 0; no slot), and the
  optional Coaster Works (PAL) and Bakuretsu Muteki Bangaioh (J).
- Bangai-O's lost voice pair: the owner noted nothing.

## Accepted, 12 December 2026

The owner, told the picture was not explained and asked whether to
accept: "Yes accept it, I'm on a regular composite. I don't know that I've ever seen Jet Coaster Dream 2's picture, but this is kind of a side issue I suppose. Just leave it in a shelved section with the note that it's almost done. I think the issues in that game are aside from the CD audio work."
- **`87b0cf7e4123` is the accepted CD music reader**; it supersedes
  `99d6c6eb6b93`.
- Coaster Works (US), Boku no Tennis Jinsei (J), Bangai-O (US) and
  Bangai-O (PAL) count as playable with CD music. Coaster Works (PAL) and
  Bakuretsu Muteki Bangaioh (J) take the same rows and are expected to
  play by evidence; not run.
- Jet Coaster Dream 2 is shelved, almost done: music plays, no picture on
  the owner's composite cable ([shelved.md](shelved.md)).
- Jet Coaster Dream (J) needs no row; it is still to be tried.

## Not established

- Nothing ran on a console.
- None of the seven has played with CD music On. Whether Bangai-O's
  lost voice pair can be heard. How the music's start fares under the
  game's sound commands.
- Only each disc's boot program was read.
- Everything under "Not established" in the study and the spec stands.
