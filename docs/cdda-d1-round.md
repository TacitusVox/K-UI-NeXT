<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music round D-1: layout rules D2 and D1, a new K-UI

Status: **built and delivered 7 December 2026, 08:59 CST; not yet run on a console.**
K-UI build `945f4e0a836c`, one manual-copy archive, K-UI only. The CD music
reader stays `1d6ac3d0ead4` ([record](cdda-unreal-round-3-delivery.md)); no
reader file is in the archive. `CONTROL/`: K-UI `f6210a1bc96f`, the
installed one ([Unreal Tournament round 1](cdda-unreal-round-1-delivery.md)).
The spec is [cdda-groups-c-d-study.md](cdda-groups-c-d-study.md),
"Round D-1: the written spec"; this page says what was built and measured
and where it departs from the spec. Evidence:
`docs/evidence/cdda-d1-round/`.

The owner, 7 December 2026: "Build Round D-1 with D2 and D1". D5 is not
built.

## What changed

K-UI's layout proof finds where a game's start-up code calls the SDK's
controller initializer (the root), so that the reader can hook it. In
group D the driver is found but not the root. Each rule is one more
arrangement of that call, tried as a final pass only where no earlier
pass found a layout, so nothing that passes today changes.

- **The switch** `KUI_NATIVE_LAYOUT_RULES`, set in `Makefile.dc` on
  K-UI's layout, record-builder and launch-check objects
  (`vmu_native_layout.o`, `vmu_native_resolution_cache.o`,
  `games_retail.o`) and in no reader recipe. Without it every touched
  source is the same code as before.
- **Rule D2** (`src/core/vmu_native_layout.c`): the uniform proof's
  continuation where the earlier call's delay slot, straight before the
  root's three literal loads, is `mov.l Rm,@Rn` (`0x2nm2`); otherwise
  the reviewed continuation (upper wrapper target in R0, R2 or R3, then
  R5 and R6; mode zero in the root's delay slot), one root only.
- **Rule D1** (the same file): in the variable proof, a final search
  after the zero fallback: call through R2 with the count in R3 pushed,
  mode zero in the delay slot, straight after a call whose delay slot is
  a no-op; target R2 at s-6, R6 at s-12, R5 at s-8, R7 at s-4; one root
  only; then the variable proof's own count 12, RAM checks, index table,
  raw buffers, gun flag and timers.
- **The record builder** (`src/core/vmu_native_resolution_cache.c`):
  asks for the rule passes only with the data-word proof's bit beside at
  least one exit-rule bit (where UT's reviewed second heap start may
  run), and only through `kui_vmu_native_resolution_cache_build_layout`,
  which says which rule applied. The other entry points never ask.
- **K-UI** (`games_native_cache.inc`, `games_native_repeat.inc`): the
  builder gets the proof's bit only where the data-word proof may run
  (the reader publishes `KUIXRL01`, Virtual VMU Off). A record through a
  rule is stored under a repeat-launch key of its own that names the
  proof and the rule ("data-word proof 1" then "layout rule D2 1" or
  "layout rule D1 1"), read back only where the proof is allowed, never
  saved in the Virtual VMU `.nvr` file, and logs
  "Native reader: layout rule D2" (or D1).

| Commit | What |
|---|---|
| `9633dfdc` | Rule D2, the switch, the builder's gate and output, K-UI's key, read, store exclusion and log line, with their host tests |
| `618a538c` | Rule D1, its read in K-UI, with its fixtures |
| `945f4e0a` | The distribution's record of reader sources, after the comparisons below. No source change |

## Delivered

`KUI-CD-Music-Round-D1-07DEC2026-0859-CST-945f4e0.zip`: 11,368,448 bytes,
SHA-256 `a63a93f5b702b0d5c9e309de73dc750f45054a0df80929f997d39bdaafd7670a`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | `945f4e0a836c` | 3,857,004 | `61698c30…3eada6` | `53EF35E9` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `ED040EE050B0FD3C6073424B03D795B3`) | – | 154,112 | `4ef33c94…ad2257d` | – |
| `CONTROL/KUI/` (to go back) | `f6210a1bc96f` | 3,856,924 | `828e467a…33c2c` | `99EB646E` |

Not in the archive and unchanged: the CD music reader `1d6ac3d0ead4`
(359,928 bytes, payload CRC32 `9D5F85A9`), every other module, banks,
settings, cards, saves and games. The README, inventory and sums are
`package-README.txt`, `package-INVENTORY.json` and
`package-SHA256SUMS.txt`.

## Measured on the computer

| Check | Result |
|---|---|
| 1. Records over the 426 programs, switch off and on (`d1_gates.c`, `corpus-off.json`, `corpus-on.json`, `checks.txt`) | Off: 426 of 426 rows equal the study's reading field for field. Records 155 off, 164 on, each replayed by the reader's replay and encoded again to the same wire. The 411 rows outside the rules' rows are the same, record digest included. The 15 rows the rules change are the study's: 9 new records (Space Channel 5 J ×2, Speed Devils E/J/U, UFC E and U ×2, Heisei Mahjong) and 6 layouts with no record (Virtual-On U/J and Fire Pro D at the exit check, Monaco U/E and Viva Rock Vegas) |
| 2. The reader's binding (`d1_checks.c bind`) | All 9 records: `kui_vmu_native_layout_bind_checked` binds with the lease at the record pool's bottom, the slots match, diagnostic 0. The SH model makes 3 calls for D1 and 4 for D2 |
| 3. The stage's own discovery (`d1_stage.c`, `KUI_ON_CONSOLE`, no switch) | Refuses the layout on all 15 |
| 4. Mutations on the owner's programs (`d1_checks.c mutate`) and authored fixtures (`tests/test_vmu_native_layout_rules.c`, 2,503 checks) | Every mutation refused: D1 10 of 10 on each of its 9 programs, D2 8 of 8 on each of its 6. Each second root has a control at the same place that gives the program's own answer |
| 5. Readers, byte for byte (`readers.sh`, `readers.txt`, `ce.txt`) | Before `dba00184` and after `618a538c`: the CD music recipe gives `1d6ac3d0ead4`'s delivered bytes (`acd495d5…`) in both; the installed New `f8807cb16561`, Test 84's `4abc63b0cc58` and the Standard physical reader are the same; all 24 Windows CE recipes are the same |
| 6. One independent read | No defect. Without the switch the touched sources preprocess to the same code; the builder asks for the rules only through `build_layout` with the proof bit beside a rule bit. Findings kept, not fixed (see Not established) |
| Host tests (`host-tests.txt`) | In the layout state: launch check 152,120; layout rules 2,503; builder 12,608; exit rules 82,026; island proof 3,291; mapping hints 1,802. The off, forms and rules states keep their counts (rules: 151,908 and 12,070). CD music routes 96 synthetic and 94 with `1d6ac3d0ead4` |
| The reader through K-UI's own functions (`xrl`) | `1d6ac3d0ead4` publishes `KUIXRL01` with bits `0x3f`, allowed as the combined reader |
| 7. `check_gui_lines`, reader inputs, K-UI build, package, verify, `--verify-gui` (`gui.txt`) | Pass. Main `31279870`, this line `760b98f7` and the Windows CE line `3f757bc2` contained. The archive's K-UI holds the log line and both key texts |
| Objects against `f6210a1bc96f` rebuilt (the rebuild equals its delivered bytes, `828e467a…`) | 265 identical. `main-runtime.o` and `games_library.o` differ only in the build-ID text. `games_retail.o` holds the rule keys, read loop and log line; `vmu_native_layout.o` and `vmu_native_resolution_cache.o` hold the rules and the builder's gate |

## Departures from the spec

- **"The 11" of the spec's host checks 2 and 3** counts D5's DreamOn
  rows too. D-1 builds D2 and D1 only, so those checks ran on the 9
  programs that get a record, and checks 3 and 4 on all 15 programs whose
  layout a rule finds.
- **Mutations on the owner's programs.** Besides the authored fixtures,
  each refusal the spec names was also made in a copy of each rule
  program at its root (`d1_checks.c`). A second root is a copy of the root
  with its window and literals, after the program or, for UFC (whose
  buffers sit right after its program, so a longer image changes the
  proof), over other bytes of it; each has a control at the same place
  (the copy with its root call made a no-op) that gives the program's own
  answer.
- **The binding's memory** is the SH integer model of the layout tests
  (`tests/test_vmu_native_layout.c`), run from the root's literal loads
  into the SDK's initializer. For D2 the model starts at the earlier
  call's delay slot, a store through a register the model has not set;
  that one word is a no-op in the model's memory only.
- **The reader-source record** changes (the layout and record-builder
  sources are reader inputs), so one record commit follows the
  comparisons, as in earlier rounds.
- **A blank report file** is in the archive (100 slots), as in earlier
  rounds. It is a report file, not software.

## Console test

CD music On, Background loading On - New (X), Virtual VMU Off, cold boot,
Diagnostics first line confirmed first. Speed Devils (any region the owner
has) and Heisei Mahjong, each played to where music should be, the
controller tried in menus and play, and the report saved. UFC E is
optional. One disc that plays today (POD SpeedZone, Toy Commander or KOF)
as the control. The question: does the reader give music and working
controls on a layout that only K-UI's rule found?

For a game that starts, the line "Native reader: layout rule D2" (or D1)
cannot be seen on the console: the log of that boot ends at the launch.
Its start is the sign, since K-UI `f6210a1bc96f` refuses it.

## Not established

- Anything on the console: music, controls and saves on the 9 programs.
- That the owner's discs are the corpus copies.
- What the reader's controller hook does on a root only a rule found
  (the console test's question).
- How long the rule passes take on the console.
- The independent read's test gaps, recorded rather than closed (the
  round's checks did not ask for more): `reviewed_variable_words()` in
  `tests/test_vmu_native_layout_rules.c` checks nothing; the authored
  fixtures call the rule predicates, not `layout_from_bound`, so a second
  root, count ≠ 12 and the pass order are covered only by the mutations on
  the owner's programs (check 4); the Virtual VMU On cache test stops
  before the `.nvr` guard is reached.
- A repeat launch from a stored rule record does not log the "data-word
  proof" line. None of the 9 records comes through the data-word proof, so
  this does not arise today.
- Space Channel 5 (J ×2) and UFC U ×2 get records but are not in the
  console test (the spec names Speed Devils, Heisei Mahjong and UFC E).

## Effort

| Step | Model and effort |
|---|---|
| Reading this round's console result | Medium if each game starts, plays music and takes the controller; the strongest model at max for a crash, a restart, dead controls or a refusal |
