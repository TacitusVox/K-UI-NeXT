<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: the game window for MagForce Racing's stack, round 1 (delivery)

Built and packaged 11 December 2026 (CST). Run on the console the same
day: MagForce starts and plays music; the Sega Extreme Sports control
stopped once and then passed twice. **Accepted by the owner the same
evening:** [Console result](#console-result-11-december-2026),
[Accepted](#accepted-11-december-2026).

- Spec: [cdda-magforce-stack-spec.md](cdda-magforce-stack-spec.md).
- Build checks: [evidence/cdda-magforce-stack-round-1](evidence/cdda-magforce-stack-round-1/README.md).
- The owner's words: "Yes, build it on Opus high and package the ZIP".

## What changed

One file: the CD music reader. K-UI stays `70cec325e38a`; every other
reader keeps its bytes.

- Commits: `4cb9553b` (switch `TOY_GAME_STACK`, needs `TOY_TOP_STACK=1`;
  stage only: a launch on the SCI route, not on a reviewed plan, gets a
  game window from the loaded file's end + `0x100` up to the lower of the
  pool's start and the stage's start; at the first heap call, when the
  caller's stack pointer is in it and the low area has just been shown
  armed, the stage writes the window into the SCI low hook's two
  second-window words, publishes and reads them back; the pool installer
  checks the stack against the same window and puts the linked values
  back; generator `tools/game_stack_symbols.py`, header
  `include/kui/native_game_stack.h`, test `tests/test_native_game_stack.py`)
  and `e57cdd70` (the reader-inputs record).
- The new reader [count]: build `4cb9553b3834`, 364,140 bytes, SHA-256
  `6b6f3400959d5545448f6301bb9bbeb881f175c4f7fb8f179a875d1e3770182f`,
  payload CRC32 `AE6C8BF6`. Kept as
  `evidence/cdda-magforce-stack-round-1/retail-native-cdda-4cb9553b3834.kui`.
- Recipe: `f44a296bc308`'s plus `TOY_GAME_STACK=1`.
- The stage ends at 8CED5228 (was 8CED4FA8, +0x280). The auxiliary is
  unchanged: 30,656 bytes, record 2,688. [count]

## Checks

From the build record [program, count]:
- Passed:
  - switch off gives `f44a296bc308`'s bytes before and after the change;
  - `readers.sh`: four readers and 24 Windows CE builds identical;
  - `parts_in_module.py`: both low readers (five copies) and the worker's
    image differ in the label only, the worker's record in its hash words
    only, the auxiliary identical;
  - placement of the 426 programs the same at 8CED4FA8 and 8CED5228;
  - `check_gui_lines.py --installed-has 7b22fd20`; K-UI
    `70cec325e38a`'s production admission (122 cases) and
    `runtime_package.py verify`;
  - VGA and `make test-game-vga` (64 profiles);
  - the new test (15 lines, with the top-stack test's linked checks
    imported, not its mutation cases); `test_stage_hook_putback.py
    --build`; `literal_refs.py` and `hook_model.py` as stored apart from
    the moved stage addresses;
  - standing tests: tv60, memory_fit, low_keep, distribution; stack depth
    as the accepted build.
- Known failures with the same text: `toy-wire-linked-check` at
  `test_toy_cdda_page_relocate.c:135` (remaining steps pass by hand);
  `test_toy_route_rebind_linked.py` with its built-in sizes (passes given
  30,656, 2,688 and 8CED5228). tv60 and low_keep both pass at this stage
  end, so the stage-main comparison was not needed.
- **Spec 4.6, MagForce's own allocator on the host:** run with an adapted
  copy of `lease_ut.py` (game stack `8C15BD48`; record kind 6 accepted
  beside 1), 9 of 9 cases. The initializer runs on the game's own stack,
  the budget step gives NONE, the lease lands at `0C600020`, the game's 12
  allocations never touch it, 227 stress operations, an oversized request
  refused. The host sees no reason for page 4, 5 or 6. [count]
- Not run: mutation tests (the owner's word of 8 December);
  `test_toy_wire_report.c:423` and the report tool's slot rows (not in
  4.5's list).
- **Deviation:** during development the builder once ran
  `test_stage_hook_putback.py --build` (with its eight header mutation
  cases) and `installer_call` on a provisional build not delivered. No
  test file was changed.

### The independent read

One read of `4cb9553b` against the spec's section 2, at high effort. All
five points of 4.7 hold; nothing that would misbehave on a console. Its
notes:
- The window's ends and the none cases are as designed; a launch without
  a window can never admit a stack. The arena plan sets `native_fixed`
  and gets no window.
- The put-back's order holds: put-back, outcome, pre-check of both words
  in both views, two stores, `ocbp`, read-back. The stores come only on
  INTACT or RESTORED and only for a stack in the window.
- **Wording, low:** the two words are put back on every path that
  continues to the game, but not on the terminal stop pages (the set's
  own read-back stop 47530011, the hook's faults 11 and 1, the installer's
  pages 3 to 5). No game code runs after those. This matches the spec's
  2.4.
- **Nit:** a stop page writes its error into the low reader's control
  cell, as today's put-back stop does.
- The generator cannot pick a wrong address silently: a wrong pick would
  also need the top window's values, which a `_Static_assert` checks, and
  would give a refusal, not a wrong admission. Shape nits: the six
  instructions are matched by shape alone; only the first `bf` target is
  checked; the address search leaves out P3; the generated header does
  not depend on the gateway tool it imports.
- Not checked by the read: building or running anything; the linked pair
  address `8C0074E4`; the window values against `window_rule.py` (the
  build's own test covers both).

## Delivered

`KUI-CD-Music-MagForce-Stack-Round-1-11DEC2026-1825-CST-4cb9553b3834.zip`:
438,289 bytes, SHA-256
`5e54aa059a072dad355b5ef9e2e6b49bd398ad6a06212921daf3aabe84fb5b68`.
Kept outside Git at `build/magforce-stack-round-1/delivery/out/`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `4cb9553b3834` | 364,140 | `6b6f3400…3770182f` | `AE6C8BF6` |
| `KUI/SURVEY/STREAM.TXT` (blank, 100 slots, ID `4EEA392F9234289CBD140FED5D135DC8`) | | 154,112 | `389f16e0…f04581cf` | |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` | `f44a296bc308` | 363,500 | `dc731955…466d60db` | `224AC624` |

- README, inventory and sums: `package-README.txt`,
  `package-INVENTORY.json`, `package-SHA256SUMS.txt` in the evidence
  folder; the script is `package.py`. The ZIP was unpacked and every sum
  holds.
- The README asks the owner to confirm the Diagnostics first line,
  `Running K-UI 3.0 RC1 SD runtime build 70cec325e38a`, as always, and
  asks for no photo of it. For a stop page it asks for a photo or the
  PHASE and DETAIL lines.
- **Not in it:** K-UI, other readers, KUPs, banks, selection records,
  settings, saves, games. `docs/gui-lines.json` is unchanged.

## The round asked for

Background loading New, CD music On, Virtual VMU Off, a cold boot before
each disc: KOF Dream Match 1999 (US, control), Sega Extreme Sports (PAL,
control through the changed stage code), MagForce Racing (PAL) to the
menu and a race, and MagForce again after a second cold boot. The spec's
5.3 says what each result would mean.

## Console result, 11 December 2026

Report file ID `4EEA392F9234289CBD140FED5D135DC8`, 3 of 100 slots, every
slot build `4cb9553b3834`
([evidence](evidence/cdda-magforce-stack-round-1/console-2026-12-11/)).
K-UI `70cec325e38a`, by the owner's usual check.

| Slot | Disc | Result |
|---|---|---|
| 000 | KOF Dream Match 1999 (US), control | 85.4 s of music, 0 dry, 107 streams with TMU1. As before [count] |
| 001 | Sega Extreme Sports (E), control | **Stopped at the game's start on the 0x100 page** (the game's exit, caught): "Just after Bootstrap 2. Nothing special". Launch record only |
| 002 | MagForce Racing (E) | **Starts and plays music:** 20.6 s, 0 dry, AUDIO64 1.90f, ring at `0xD040`, 5 PLAY and 4 PAUSE, 35 streams with TMU1, first error 0000. The owner: "seems to work but as soon as it hits the main menu ... it goes to the demo" |

- **The game window works.** MagForce's clear began at `8C093320`, its
  window's low end less `0x100`; the launch passed the heap hook, the
  installer, family 20's exit patches and the lease, and music played.
  One launch; the second cold boot of run 4 left no slot. [count]
- **MagForce goes to its demo at the main menu.** The owner saw the same
  on the US disc with CD music Off, so it is not the CD music reader's
  alone. The controller is seen: a press in the demo "kicks it back to
  the main menu screen where it shows "press start" and then instantly
  goes to the demo". "Only difference between PAL and NTSC is PAL could
  at least load with CD music." Not studied. [record]
- **MagForce (US) "does not work on the CD reader".** K-UI gives that
  program no record (the spec's 3.2), so a refusal is expected. What the
  owner saw was not said. [record]
- **Sega Extreme Sports stopped through the game's own fatal-error
  routine** (`8C16031C`, 201 call sites; it shuts down and exits to the
  system). It was not the open-lid or disc-error exit: the registers on
  the page are not that caller's. Which check fired is not established:
  the page does not show the game's stack.
  ([reading](evidence/cdda-magforce-stack-round-1/console-2026-12-11/reading.md))
  [program, inference]
- **Whether this build caused it is not established.** [inference]
  - Against: its stack is outside its game window, so the new code takes
    today's path; after the first heap call this build differs from
    `f44a296bc308` in nothing that still runs.
  - Open: the game's pool covers the retired stage's area, which is not
    cleared and differs between builds and sessions (Kanon left at its
    start for memory K-UI had left behind, and the leftover clear does
    not cover that area: a lead, not a finding); the lease; and the
    two builds since its one earlier run (9 December, `2169b7ca8619`,
    153.1 s, no stop), on neither of which it was run.
- **On this result alone `4cb9553b3834` was not accepted.** The spec's
  5.3 reads a changed control as a stop. The repeat below changed that.
- **What would settle it** (console, no build): the same disc and the
  same actions on this reader again, then on `CONTROL/` (`f44a296bc308`),
  then with CD music Off. Asked of the owner; not run.

### The repeat, the same evening

The same report file with two more slots
([evidence](evidence/cdda-magforce-stack-round-1/console-2026-12-11-repeat/)),
both Sega Extreme Sports (E) on `4cb9553b3834`:

| Slot | Result |
|---|---|
| 003 | 101.2 s of music, 0 dry, 320 streams with TMU1, first error 0000 [count] |
| 004 | 189.0 s of music, 0 dry, 413 streams with TMU1, first error 0000 [count] |

- The owner: "two runs were just fine ... The first time it crashed was
  actually after the loading screen to the main menu. Unable to
  replicate the crash." So the stop came after the game's loading
  screen, not right after the bootstrap. [record]
- **One stop in three launches on this build, not repeated.** The game's
  one earlier run (9 December, `2169b7ca8619`) also passed. No run was
  made on `CONTROL/` or with CD music Off, so whether the stop can come
  on other builds is not established. [count]
- The memory-left-behind lead does not explain a stop that comes and
  goes on one build, unless what K-UI leaves behind differs by session.
  Not studied. [inference]

### Accepted, 11 December 2026

- Recommended to the owner: accept the reader, list the Sega Extreme
  Sports stop in [shelved.md](shelved.md) without a study, and study
  MagForce's demo on the host.
  - The stop came once in three launches on one build, so the build
    does not reliably cause it.
  - The new code takes today's path for that game.
  - MagForce starts and plays music; KOF is unchanged.
- The owner: "Yeah, proceed with your recommendations."
- **`4cb9553b3834` is the accepted CD music reader**
  ([accepted-progress.md](accepted-progress.md)). It supersedes
  `f44a296bc308`.
- Left unknown by this choice: whether the stop can come on older
  readers or with CD music Off. Those runs were not made.

### MagForce's demo, studied 11 December 2026

- The [study](cdda-magforce-title-demo-study.md) finds the cause in the
  state K-UI hands over, not in this reader.
  - The game's clock reads the CPU timer TMU2 and needs its reload
    register at the reset value.
  - K-UI's KallistiOS leaves a one-second reload there, so the game's
    clock jumps 5.7 minutes each second and the title's 60 s wait ends
    at once.
- A fix was then built and delivered the same night, not yet run on
  the console: the reader's stage sets the two registers before the
  game's bootstrap ([TMU2 reset round 1](cdda-tmu2-reset-round-1-delivery.md)).

## Not established

- Why Sega Extreme Sports stopped once (one launch in three on this
  build), and whether it can on `f44a296bc308` or with CD music Off.
- Why MagForce goes to its demo at the main menu, on either disc.
- MagForce in a race the owner drives, a second cold boot, and how much
  of its pool it asks for in play.
- Family 20's exit patches were installed and no exit was reached; an
  exit itself has not run on a console.
- MagForce US beyond its stack; the 72 programs the stored model did not
  follow (spec 3.1).
