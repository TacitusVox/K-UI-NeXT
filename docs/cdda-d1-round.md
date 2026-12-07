<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music round D-1: layout rules D2 and D1, a new K-UI

Status: **built and delivered 7 December 2026, 08:59 CST. On the console the
same day: 0 of 2. Both games stop on the reader's page, for reasons outside
the two rules ([Console result](#console-result-7-december-2026)). Nothing
built since; the owner chooses the next step.**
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

## Console result, 7 December 2026

The owner, with three photos: "0/2. Mahjong crashed immediately after
bootstrap, and the other one booted in, showed MPEG Sofdec, and then blue
screen". Each photo is the CD music reader's own stop page (`HYBRID`,
`BUILD 1D6AC3D0EAD4`, `NATIVE`), so the reader is `1d6ac3d0ead4`. Both
games started, which K-UI `f6210a1bc96f` refuses, so the rules admitted
them; the K-UI build is inferred from that, since no log names
`945f4e0a836c`. The settings were not restated with the photos.

| Game | Rule | Page |
|---|---|---|
| Heisei Mahjong (T2202M) | D1 | FAULT CODE `00000100`, AT and VALUE `8CFF7000`, EXPECT `8C560140`, RESULT 0; HEAP RESTARTS 0; GAME PR `8C0101D6`, R14 `8C2B0BB0`, R13 `8C2B0BB8`, R12 `0000000A`, R11 0; R10 `8C0172BC`, R9 `8C2B0BB4`, R8 `00000006`, SP `AC007FB8`, FROM `0000041A`; "R12 NOT IN RAM". Pages 1 and 2 show the same rows |
| Speed Devils (US, T17702N) | D2 | FAULT CODE `00000001`, AT and VALUE `8CECDA60`, EXPECT `8C376400`, RESULT 0; HEAP RESTARTS 0; FRAME `8C2FC270`, PR `8C0F7D66`, SR `600001F1`, COPY PR and SR 0 |

EXPECT is the reader's lease, 0x20 above the record's pool: `8C560120`
for Heisei Mahjong and `8C3763E0` for the US Speed Devils (E would show
`8C376620`, J `8C3764C0`). So both discs are the builds read here
(`1ST_READ.BIN` SHA-256 `138dcde30b203880126073f7d5525e1b455c143c0268ee5c634a5a9d776d7149`
and `622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd`).
AT and VALUE are only the game's last free before the stop (every free
check writes them); they do not say what stopped.

### Heisei Mahjong: the game starts its heap again

- Code `0x100` is the reader's low stop: the hooks K-UI's record puts on
  the game's exit entries and on the entry of its heap initializer. The
  GAME rows are the game's registers there. FROM and "R12 NOT IN RAM" are
  Kanon's rows (R12 + 0x410) and say nothing here.
- GAME PR `8C0101D6` is the return from the call at `8C0101D2` in the
  game's frame function (`8C01011C`), in its first state (`0x101`). The
  call goes to `8C014F4C`, which works out a pool from the word at
  `8C1A4A54` to `0x8D000000` and jumps (`jmp`, a tail call, not a call)
  into the heap initializer `8C0E9BBC`. The record's own call of that
  initializer is at `8C010694`; it armed the reader with its lease at the
  pool's bottom, `8C560120`.
- So in its first frame the game starts its heap again over the pool that
  holds the lease, and the reader stops it at the initializer's entry,
  before it runs. That is the stop the reader is built to make (K-UI's
  heap proof: "Reinitialization by any entry remains intercepted
  independently once the worker owns its lease"). K-UI's proof allows
  other references to the initializer and does not count a `jmp` as a
  call, so it admitted the program. Unreal Tournament's reviewed second
  heap start covers only UT's rows.
- Rule D1 does not cause the stop. Whether the reader's controller hook ran
  on D1's layout before it is not shown.

### Speed Devils: the game stops and restarts its controller driver

- Code 1 is the reader's check at the controller submit
  (`kui_vmu_native_passive_submit`, `src/loader/vmu_native_passive.c`):
  not armed, a capture still pending, submitted ≠ completed, no frame, or
  the reader's stack check. The page does not say which.
- The FRAME row is the last completion before the stop. PR `8C0F7D66` is
  the return from the driver's ordinary completion call at `8C0F7D62`,
  through the slot `8C0F7E10` to the consumer `8C10922E`, the record's own
  completion; SR `600001F1` is interrupt context. So the reader's
  controller hook ran on D2's layout through the Sofdec intro.
- From its second mode on, each mode change of the game (`8C01D8E0`) does
  this (a flag at `8C0D0650` starts at 1, and the mode change clears it at
  its end):
  1. It resets the peripherals (`8C0E0670`). With the peripheral flag
     `8C300BA4` set, that calls `8C0F7EC4`, which masks interrupts, clears
     the controller bus's two interrupt enables (bits 12 and 13 of
     `0xA05F6920`) and calls the driver's exit `8C1092D0`. The exit waits,
     with a time limit, for the controller DMA to end, then switches the
     DMA off and resets its registers. It never calls the consumer.
  2. It runs the game's system start (`8C01D6E0`) again; the mode change
     calls it from 11 places. With `8C0D0650` now 0 the heap start is
     skipped (HEAP RESTARTS 0, no `0x100`). The system start calls the
     peripheral start `8C0E0120`, which reaches the driver's init
     `8C108BDC` through `8C0F79D8`; the init sets the driver's ready word
     (manager + `0xFC0`) to 1 directly.
  3. The game's controller handler then calls the driver's start
     `8C109006`, which starts the DMA at `8C109118`, the record's submit,
     where the reader's hook runs.
- If the reader had captured a transfer that was not yet completed when
  step 1 ran, it still holds it at step 3 (pending, submitted = completed
  + 1), and the check stops with code 1. In the driver's own cycle a start
  cannot meet a pending transfer: the start returns -3 until the consumer
  path sets the ready word again. Only the init's direct write lets it.
- The reader has two paths for a stopped driver: at a completion where the
  driver has shut down (`controller_shutdown_valid`, which retires the
  capture), and at a submit with nothing pending when the DMA is off.
  Neither covers a driver stopped and started again with a capture
  pending: no completion comes, and at the submit the code 1 check runs
  first.
- Inferred from the game's code and the page, not seen: the page does not
  say which part of the check failed, nor that a transfer was pending at
  the reset. How often a reset meets a pending transfer is not measured.
- Rule D2 does not cause the stop: the reader's hook completed transfers
  on D2's layout until the game restarted its driver.

### What the test answers

- K-UI's two rules admitted both games on the console.
- The test's question, music and controls on a layout only a rule found,
  is not answered: neither game reached play. On Speed Devils' D2 layout
  the reader's controller hook completed transfers through the intro.
  Nothing was seen of Heisei Mahjong's D1 layout.
- Both stops come from what the games do after the launch (a second heap
  start; a controller driver the game stops and starts again), not from
  the layouts the rules found.

### Choices for the owner

No build until the owner asks.

1. Keep `945f4e0a836c`. These two games stop on a page (power off). The
   other seven rule records (Space Channel 5 J ×2, UFC E and U ×2, Speed
   Devils E and J) are unrun.
2. Go back to `f6210a1bc96f` (`CONTROL/KUI/` in the archive). All nine are
   refused again.
3. K-UI refuses the two patterns at the launch, so these games are refused
   with a reason instead of stopping: a second entry into the heap
   initializer other than the proven call (Heisei Mahjong's jump), and a
   driver whose init the game reaches again after its exit (Speed Devils).
   Each needs a written spec and a count over the 426 programs of what it
   would newly refuse.
4. The reader handles them. For Speed Devils: retire a pending capture when
   the game stops and restarts its driver, as the stopped path does at a
   completion. This is shared reader code, so every native reader's bytes
   change. For Heisei Mahjong: a reviewed second heap start like UT's, if
   its second start keeps the same pool. Each needs a study first.

Not done, by the standing rule: a host read of the other seven rule
records at the same places, to see whether they show either pattern. It
needs no build, at medium effort. Ask first.

The owner then asked for a study first (7 December):
[the stops study](cdda-d1-stops-study.md), host only. It counts both
patterns over the 426 programs by group and designs option 4 for the CD
music reader only, behind a switch: S (the driver restart) and H1 (the
heap routine). It also answers the read above: Speed Devils E and J have
the US disc's restart; Space Channel 5 J ×2 and UFC E and U ×2 show
neither pattern.

Then the owner asked for the spec of S and H1 (7 December):
[cdda-d1-spec-s-h1.md](cdda-d1-spec-s-h1.md), documentation only. S
needs the owner's answer on room before it is built. Nothing is built.

## Not established

- On the console: music, controls and saves on all 9 programs. Two stopped
  before play; seven are unrun.
- That the owner's discs are byte for byte the corpus copies. The pages'
  leases match the US Speed Devils and Heisei Mahjong builds read here.
- What the reader's controller hook does on a root only a rule found (the
  console test's question), beyond Speed Devils' intro.
- Which part of the code 1 check failed on Speed Devils, and that a
  transfer was pending at its reset (inferred from the game's code).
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
| Choosing among the choices above | The owner |
| A study for choice 3 or 4 | The strongest model at max effort, ultracode off |
| A build from that study's written spec | High |
| The host read of the other seven records; records and packaging | Medium |
