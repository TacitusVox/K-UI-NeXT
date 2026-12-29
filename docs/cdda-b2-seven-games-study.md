<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: seven games that lack a pool and a proved controller layout (group B2)

Written 24 December 2026 (CST). A paper study: no reader, no K-UI and no
ZIP was built, and nothing ran on a console. It covers the seven discs of
[the triage](cdda-per-game-triage.md), section 1(b), that come after
[round B1](cdda-b1-build-spec.md). Evidence:
[evidence/cdda-b2-seven-games-study/](evidence/cdda-b2-seven-games-study/README.md).

**26 December 2026: Reel Fishing Wild (U) and South Park Rally (U) are
[built](cdda-b2-build.md),** after [their maps](cdda-b2-map-round.md), not run
yet. What this page calls rule D16 is rule D20 there; the number was taken.
Mortal Kombat Gold's map stopped at a disc read that every reader refuses;
[its own study](cdda-mk-gold-study.md) has the answer, and needs no map. The other two games' versions still need a map.

Tags: [code] read in the program or in this repository at `9e14ec08`;
[count] a host run; [record] an earlier document; [design] a proposal;
[inference]; [estimate].

## In short

- **The seven RAM maps can be taken now.** The existing map build
  `51494846b661` runs on the installed K-UI `9697e21d4a05` for all seven.
  They can go in the same sitting as the next test [count].
- **All seven can be admitted, on paper.** With small K-UI rules and a
  placeholder place for the reader, each gets a complete launch record,
  and today's own code replays it [count].
- **What each needs beside a place for the reader:**
  - Fisheyes Wild and Reel Fishing Wild: one layout rule. The easiest.
  - Mortal Kombat Gold ×3: one layout rule and one exit row.
  - South Park Rally ×2: a layout row with fixed buffer addresses, and one
    exit row.
- **New: the exit proof refuses five of the seven.** The triage did not
  know this. The cause is one conditional call at start-up that is never
  taken in a normal start [code].
- **All seven fit one build**, on top of B1, once B1 has worked on the
  console and the maps show a place.
- **Only a console map can settle where the reader goes.** The addresses
  below are candidates.

## 1. The table

| | 454 Fisheyes Wild (J) | 989 Reel Fishing Wild (U) | 757 / 758 / 759 Mortal Kombat Gold (E, U V1.006, U V1.001) | 1204 / 1205 South Park Rally (E, U) |
|---|---|---|---|---|
| Hook: the borrowed call | `8C017086` | `8C016C7A` | `8C05D702` / same / `8C05CFE2` | `8C0B5A18` / `8C0B5298` |
| Runs per session | once | once | once | once |
| Layout today | refused | refused | refused | refused |
| Layout with | trial rule D14 | trial rule D14 | trial rule D15 | trial row D16 |
| Exits, submit window alone | pass today | pass today | need one exit row | need one exit row |
| Stack at the hook | boot stack | boot stack | boot stack | boot stack |
| Own heap in the top of RAM | yes, to `8CFFFFE0` | yes, to `8CFFFFE0` | no; fixed table | yes, to `8CFFFFE0` |
| Sound driver | MANATEE | MANATEE | AUDIO64 and MANATEE | AUDIO64 |
| Tracks / least slots | 21 / 24 | 21 / 24 | 53 / 56 | 13 / 16 |
| Existing map build | **yes** | **yes** | **yes** | **yes** |

The programs, by CRC-32: 454 `84C1BC63`, 989 `E83BBCDA`, 757 `5E5E3C93`,
758 `8FFA4F89`, 759 `556A02EF`, 1204 `5577BBF5`, 1205 `0DE05EEF`.

## 2. The hook

Each program makes one call of the SDK's hardware init that fits K-UI's
own rule: a literal load, JSR, NOP. The literal has one consumer, no word
holds the literal's address, and no BRA or BSR reaches the target [count].

| ID | Load | Call | Literal | Target |
|---|---|---|---|---|
| 1204 | `8C0B5A16` | `8C0B5A18` | `8C0B5A60` | `8C014A00` |
| 1205 | `8C0B5296` | `8C0B5298` | `8C0B52E0` | `8C014A00` |
| 454 | `8C017084` | `8C017086` | `8C017164` | `8C1409E4` |
| 989 | `8C016C78` | `8C016C7A` | `8C016D58` | `8C141424` |
| 757, 758 | `8C05D700` | `8C05D702` | `8C05D7B4` | `8C046114` |
| 759 | `8C05CFE0` | `8C05CFE2` | `8C05D094` | `8C045B94` |

**How often it runs.** Once in all seven, before the main loop [code].
No soft reset was found that repeats it. In every program the way out of
the main loop ends the program; it does not start it again. The start-up
code (crt0) is named only by the entry. Not followed: three more callers
of the shutdown routine in Fisheyes Wild (`8C010400`, `8C010668`,
`8C01A64A`). The start-up routine itself has only one caller there.

**The stack.** All seven still have the boot program's stack at the hook,
just under `8C00F400`. The reader accepts that window as it stands. None
moves its stack first, unlike TrickStyle. The code in South Park Rally
(`8C032020`) and Mortal Kombat Gold (`8C05D660`; 759: `8C05CF80`) that
sets another stack is not reached [code].

## 3. The controller layout

All seven fail at the same step. The rule that finds the call of the
SDK's upper controller routine accepts only certain instruction orders,
and none of these is one of them [count: `layout-steps.txt`].

| Trial rule | Extends | Games | What the code looks like | Buffers found (RX / TX) |
|---|---|---|---|---|
| **D14** | D13 | 454, 989 | A small function: save PR, load the routine, RX and TX as constants, call with mode 0 | 454 `AC1D8080` / `AC1E40A0`; 989 `AC1D8E60` / `AC1E4E80` |
| **D15** | D10 | 757, 758, 759 | The same constants inside a larger init routine, right after a call whose delay slot sets one saved register | 757 `AC180CC0` / `AC18CCE0`; 758 `AC1806E0` / `AC18C700`; 759 `AC17E480` / `AC18A4A0` |
| **D16**, a row | the Airforce Delta idea | 1204, 1205 | The game allocates both buffers from its own heap and keeps them in two cells | 1204 `AC19DF00` / `AC1A9F40`; 1205 `AC19D6C0` / `AC1A9700` |

**South Park Rally.** No general rule can find buffers that come from a
heap. But the heap starts at a fixed address and the start-up always asks
for the same blocks. I ran the game's own start-up code in the
repository's small SH-4 interpreter, up to the controller call. It gave
the addresses above. They stayed the same with other memory contents,
with other answers from the skipped SDK calls, and with a lower heap end
[count: `spr-layout-model.txt`]. This is a model, not a console result.
The cells are `8C0DE4AC` / `8C0DE4B0` (1204) and `8C0DDCAC` / `8C0DDCB0`
(1205). Before it uses the buffers, the reader compares the two cells with
the record. A wrong address is refused there, not written to [code:
`kui_vmu_native_layout_bind_checked`, `kui_vmu_native_live_prepare`].

**Count over all 426 programs** [count: `count-426.txt`]. No program that
has an answer today gets a different one. Ten go from "no" to "yes":

- the seven;
- **Record of Lodoss War (J)**, 983, by D14. It would also get a complete
  launch record. Today K-UI refuses it;
- **NBA Hoopz ×2**, 778 and 779, by D15. They still get no launch record.

I read the code of those three at the call, and the answers are right
[code]. But a general rule would start a game that nobody asked about. So
the proposal is to **pin D14 and D15 to the five programs**, as D10 is
pinned to its one [design]. Then only the seven move. Lodoss War could be
offered to the owner later as its own small test.

## 4. The exits

Checked with only the submit window guarded, as in the B1 study. The bits
`7ff` and `37ff` give the same answers [count].

- **454, 989:** today's pass finds them (family 2, three entries). The
  rule pass does not, and is not needed.
- **757-759, 1204, 1205:** every pass refuses. These programs have the
  early pair of exits and one more load of `8C008300`, the boot entry:

| ID | The extra load | When it is taken [code] |
|---|---|---|
| 1204 / 1205 | `8C0B59EA` / `8C0B526A` | only if the stack is above `8C010000`; it is not |
| 757, 758 / 759 | `8C05E460` / `8C05D8C0` | only if a first-start flag (757: `8C21F61C`) is 0; the file sets it to 1 |

Both calls are in the game's own start-up, before the hook, in code that
runs once. **The smallest answer:** one reviewed row per program that
allows that one load. The nearest precedent is Vigilante 8 Second
Battle's reviewed family (25). It differs: there the extra call can run, so
the reader guards it. Here the row leaves the call unguarded, and it rests
on my reading that the call is not taken. The independent read must check
that.
With the rows, today's pass finds family 7 with two entries, the ordinary
form, for all five [count]. None of the seven is a deferred controller
start-up, so no replay runs a different check [count].

**The whole record.** With the trial rules and a placeholder place, all
seven records are complete, encode, and replay. The replay was repeated
with today's layout and exit code: all seven pass [count: `records.txt`].
So the layout and exit work is in K-UI only. The reader needs just the
seven arena rows [inference: the replay was built with K-UI's switches,
not the reader's].

## 5. The serial driver, sound and tracks

- The SDK's serial driver is found in all seven. Its vector table is in
  the program, far from any place proposed here: `8C014D0C` (1204, 1205),
  `8C169578` (454), `8C169FB8` (989), `8C046420` (757, 758), `8C045EA0`
  (759) [count].
- The reader plays with MANATEE and AUDIO64. Every disc has one of them
  [record].
- Every disc fits the reader's 160 slots if its data tracks are not badly
  split on the card. Mortal Kombat Gold needs 56 at least [record:
  `slots.txt`].

## 6. Memory

"Unused" below is a reading of code. **Only a console RAM map can settle
it.**

| Disc | Program and BSS end | What owns the rest | A 0x47000 place is plausible at |
|---|---|---|---|
| 454 / 989 | file `8C1CB944` / `8C1CC384`; BSS `8C2B84C0` / `8C2B92A0` | The game's own heap, up to `8CFFFFE0`. Allocates from the low end | The heap's top, `8CF00000`-`8CFE0000` |
| 757 / 758 / 759 | file and BSS `8C618E40` / `8C618840` / about `8C60FB60` | No heap. A fixed table of regions; 757's last three start at `8CA83E60`, `8CB84060`, `8CC84260` | Above the last region, `8CF00000`-`8CFE0000`. Its length is set at run time |
| 1204 / 1205 | file `8C131404` / `8C130BA4`; heap from `8C111400` / `8C110BA0` | The game's own heap, up to `8CFFFFE0`. First fit from the low end | The heap's top, `8CF00000`-`8CFE0000` |

- All of these heaps and tables are set up **after** the hook. Nothing was
  found that writes high RAM before it [code].
- Mortal Kombat Gold's last region is a stream buffer. If it is as long as
  the two before it, it ends near `8CD84460` [inference].
- `8CE00000`-`8CF00000` holds the reader's own stage and cannot be used.

**A firmer form for the four games with a heap** [design]. Each reads the
end of RAM from one constant, right after the hook: `8C01717C` (454),
`8C016D70` (989), `8C0AE3B4` (1204), `8C0ADC34` (1205). If the reader
lowered that constant when it takes its place, the heap would end below
the reader and could never hand that RAM out. The model shows that South
Park Rally's controller buffers do not move [count]. The cost: the game
loses about 412 KiB of heap, and the reader needs one new step. I would
not build it first. It is the answer if a map shows a narrow gap, or if a
game later writes over the reader.

## 7. The RAM maps with the existing build

**Yes for all seven** [count]. The B1 map round's checks, repeated:

1. **Admission.** K-UI `9697e21d4a05` admits build `51494846b661` (payload
   CRC `1ECE2350`) on the standalone route, 128 slots
   (`admission.txt`).
2. **Route.** With CD music Off, New (X) and Virtual VMU Off, K-UI's check
   sends all seven to the standalone file, first and repeat launch
   (`route.tsv`).
3. **Slots.** The route allows 64. Mortal Kombat Gold then has room for 11
   data pieces on the card, and 3 is the least. If its files are badly
   split, K-UI says the map exceeds 64 slots.
4. **Return to the menu.** Deep Fighter's map failed because the game asked
   the BIOS about `8C008100`. None of the seven names that address
   (`function2.txt`).

**Two cautions.** Mortal Kombat Gold is 6.3 MB. K-UI could hold a program
that large only when launched right after a cold boot, on an older K-UI
[record]; I did not measure it on `9697e21d4a05`. And the map shows only
what the owner plays in that session.

## 8. What can go together, and the odds

| Group | Discs | K-UI work | Reader work | Odds of music and play, if B1 works and the map shows a place [estimate] |
|---|---:|---|---|---:|
| 1 | 454, 989 | D14, pinned | 2 rows | 0.6 each |
| 2 | 757, 758, 759 | D15, pinned; 3 exit rows | 3 rows | 0.5 each, moving together |
| 3 | 1204, 1205 | D16; 2 exit rows | 2 rows | 0.45 each, moving together |

- The odds that a map shows a place: about 0.8 for groups 1 and 3, 0.7 for
  group 2 [estimate].
- The B1 spec puts its own form at about 0.7 [estimate]. All of the above
  hangs on it.
- All three groups can share one build. If the owner wants it smaller,
  leave out group 3: it has the most that is only modelled.

## 9. The next step, step 1: the map round

**Base.** K-UI `9697e21d4a05` as installed. Map build `51494846b661`,
74,192 bytes, unchanged. Nothing is compiled.

**Package.** One ZIP in the form of
[the B1 map round](cdda-b1-map-round.md):
`KUI/apps/games/retail-native-standalone.kui`, a README, an inventory and
sums. **No `CONTROL` copy.** The last one was not the file on the card.
The README tells the owner to back up their own file and put it back
after. If this goes in the same sitting as another ZIP, run the maps last,
because they replace the standalone New reader.

**Host checks before it goes out.** The admission check and the route
check above, repeated on the ZIP's own bytes, and
`python3 tools/check_gui_lines.py --installed-has 618a538c14e8`.

**Console.** One launch per game, cold boot before each. Background
loading New (X); CD music, Virtual VMU and RAM patches Off. **No control:**
only a test file changes, and it has already made maps. The stage must
show `RAM MAP TEST - FREE PAGES MARKED`. Play about 10 to 15 minutes
through the biggest scenes, start a load, take the card out, photograph
the whole page, power off.

| Order | Disc | Play |
|---|---|---|
| 1 | Mortal Kombat Gold (U, V1.006) `8FFA4F89` | intro, a few fights, an ending movie if reachable |
| 2 | Reel Fishing Wild (U) `E83BBCDA` | several places, a catch |
| 3 | South Park Rally (U) `0DE05EEF` | a race with the most players, two tracks |
| 4-7 | The other versions: `556A02EF`, `5E5E3C93`, `84C1BC63`, `5577BBF5` | the same |

The first three answer the question for each group. The other four are
needed before their own rows are written.

**Reading.** The B1 study's rule, section 6.5: runs of unwritten 128 KiB
pages outside `8CE00000`-`8CF00000`, ending at or below `8CFE0000`. Four
pages or more: a row with a guard page. Three: the owner decides. Fewer:
no place, or the heap-end form of section 6.

**Stop rules.** If K-UI refuses a disc, note the text and go on. If the
first two discs show no stop page, stop.

## 10. The next step, step 2: the build

**Wait for** B1's console result and the maps. If B1's form fails, do not
start this.

**Base.** The B1 reader and K-UI as accepted, from the line that holds
them. Switches: B1's own, plus one new K-UI switch for the layout rows,
off by default.

One behaviour change per commit:

1. **The reader's rows.** Up to seven rows in B1's table, places from the
   maps. The B1 reader takes only the programs in its table, so its file
   is rebuilt and replaces the B1 file. B1's six rows stay as they are.
2. **K-UI: D14**, pinned to 454 and 989 by size and SHA-256.
3. **K-UI: D15**, pinned to 757, 758 and 759.
4. **K-UI: the exit rows**, five programs, one named load each, for the
   B1 route only.
5. **K-UI: D16**, the two South Park Rally rows. They check the code at
   the two cell loads and at the call as well as the image.
6. **K-UI: the route.** Seven rows on B1's path and the new file's
   identity.

`layout_rules.py` and `exit_rules.py` are working prototypes for 2 to 5.
The pins still have to be written.

**Host checks.**

1. Every accepted reader rebuilds to its bytes. Record the reader-inputs
   hash if it moves.
2. The new reader against B1's: only the table in the stage differs. The
   resident part is equal.
3. All 426 programs on the production route, before and after: only the
   seven move. Lodoss War and NBA Hoopz stay as they are. B1's six records
   do not change.
4. The seven records are replayed by the reader's own code, **built with
   the reader's switches**. This closes the open point of section 4.
5. Each row refuses every other program, and a changed byte in the program.
6. D16: a bind test with the cells right, wrong and zero.
7. No arena overlaps the program, the controller buffers, the stage or the
   serial driver's table.
8. The packaged file on the launcher path; `make test-game-vga`;
   `check_gui_lines.py`; `boot.kui` equal to `runtime.kui`.

Then one independent read and one round of fixes.

**Console.** One launch per game, CD music On, New (X), Virtual VMU and RAM
patches Off. **One control:** Tokyo Xtreme Racer (U), if B1 accepted it,
because its reader file is replaced. Order: Reel Fishing Wild (U), Mortal
Kombat Gold (U, V1.006), South Park Rally (U), then the other versions.

**Stop and ask first if** an accepted reader's bytes move, another
program's route or record moves, a record does not replay, or a map shows
fewer than three pages. On the console: if the control fails, stop. If one
group's first disc fails, skip that group's other versions.

## 11. Not established

- Where the reader can go, for any of the seven. That is the map's job.
- South Park Rally's buffers on a console. The model skips the SDK's own
  code.
- Mortal Kombat Gold: the length of its last region, and that K-UI
  `9697e21d4a05` can load a program that large.
- The three extra callers of Fisheyes Wild's shutdown routine.
- How the owner's copies are split on the card.
- The replay with the reader's own switches.
- Whether a game that writes over the reader shows a page or hangs.
- Anything about how these games play with CD music On.

## 12. Model and effort

| Step | Model and effort | Ultracode |
|---|---|---|
| Map round: package and README | Opus, medium | off |
| Reading the maps and writing the rows | Opus, medium | off |
| The build and its host checks | Opus, high | off |
| The independent read | Opus, high | off |
| Reading the console result | Opus, medium; high for a stop page | off |
| Records and commits | Opus, low | off |

No step needs max effort or Fable.
