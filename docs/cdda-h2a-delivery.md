<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Fix H2-A: delivery (CD music reader only)

Status: **delivered 8 December 2026, 19:25 CST. Run on the console 9
December: Boku Doraemon and Rayblade played with no page. Sengoku Turb
F.I.D is a disc of several programs; it stopped at its menu's hand-over,
not at H2-A ([result](cdda-h2a-result.md)).**
Spec: [cdda-h2-spec.md, section 5](cdda-h2-spec.md#5-fix-h2).
Evidence: `docs/evidence/cdda-h2a/`.

The owner, 9 December 2026 (UTC): "Start with Fix H2".

Baseline:
- K-UI `945f4e0a836c`, installed and not changed.
- CD music reader `1d54e56020a9`, fix A ([record](cdda-fix-a-delivery.md)),
  run on the console on 8 December ([result](cdda-fix-a-result.md)).

## What changed

- **`201d5199` (code).** It adds the new switch `TOY_HEAP_START`, built on
  H1's recipe: the Makefile refuses it without `TOY_HEAP_ROUTINE=1`.
  - Four start rows (`include/kui/native_heap_restart.h`): size, SHA-256,
    startup slot, the load, the return and the call's register. They
    cover Boku Doraemon J, the Rayblade trial, Rayblade J (r3 form) and
    Sengoku Turb F.I.D J (r2 form, with its five halfwords between).
  - The stage's proof (`native_start_ok`, stop **0x5B**), run before arm.
    It checks four things:
    - the record is the row's and not an arena;
    - the startup slot still holds the low heap hook;
    - the initializer's six instructions are the ones the handler
      replays;
    - the row's `mov.l` loads the startup slot, and the `jsr` and delay
      slot are the row's.
  - The bind then names the startup slot itself. The install after arm
    writes the handler there, in place of the low heap hook. Both of the
    handler's returns are the row's.
  - The worker's witness (`prepare_installed_hooks`) skips the low heap
    hook's witness when the restart block's slot is the startup slot.
    The restart witness then requires the handler there. UT's and H1's
    rows, and programs with no row, are as before.
  - With the switch off, the stage, header and worker are unchanged (the
    control below).
- **`113f8ba1` (tests).** `tests/test_native_heap_start.py`, the
  harness's start rows and low-hook stand-in, and the witness check in
  the driver restart host model's new `host-start` build.
- **`b529c559`:** the reader-inputs record.
- **Not changed:** K-UI; every other module and recipe; menus, start-up,
  branding and the updater. Manual copy only; no updater catalog entry.

### Where the delivery departs from the spec

- **CONTROL is fix A's reader** (`1d54e56020a9`), not H1's, because fix A
  is now the baseline.
- **Production routing of the four programs** comes from the existing
  record, not a new run. All four are in group A (sent to the CD music
  reader) in round D-1's run of K-UI `945f4e0a836c`'s own rules
  (`docs/evidence/cdda-d1-round/corpus-on.json`,
  `docs/evidence/cdda-d1-stops-study-2026-12-07/tables.txt`). K-UI has not
  changed since. The new reader passes the CD music route test
  (`make test-games-native-cdda-route`).

## The SDK vector table (spec 5.12), read before the build

**All four starts refill it, as Speed Devils' does** [program]. In each:
- the system start's first call is the SDK hardware init, the `jsr` just
  before the model's start address: Doraemon `8C05E708`, the trial
  `8C078428`, Rayblade `8C0A5168`, Sengoku `8C01CC50`;
- the hardware init calls, unconditionally, the routine whose loop also
  runs in Speed Devils: Doraemon `8C07CDF0`, trial `8C08FDD0`, Rayblade
  `8C0C0E3C`, Sengoku `8C02CF6C`;
- that loop writes the game's default handler into VBR+0x1C8 to +0x2C0
  in steps of 8 (constants 0x200, 0xFE40, 0x620 in all four, as in Speed
  Devils). That covers the reader's SCI slots, +0x25C and +0x260.

**So [inference]:** H2-A lets the second start through. After that start
the reader's SCI route is gone, and the music's card stream is refused
for good, as in [5b's result](cdda-speed-devils-5b-result.md#1-why-no-music).
Play should go on without music. The read-ahead windows lose their route
at the same time. H2-B is the fix ([spec 5.12](cdda-h2-spec.md#512-h2-b-the-sci-entries)).
The README tells the owner this.

## Delivered

`KUI-CD-Music-Heap-Start-08DEC2026-1925-CST-201d5199b434.zip`: 432,218
bytes, SHA-256
`2f5a2970e182e366b0877d6fe252db5d1ad60eeca528270e901eaf9b197476ed`.

| File | Build | Bytes | SHA-256 | Payload CRC32 |
|---|---|---|---|---|
| `KUI/apps/games/retail-native-cdda.kui` | `201d5199b434` | 362,084 | `a9b589d4…4515365` | `3B02955D` |
| `CONTROL/KUI/apps/games/retail-native-cdda.kui` (to go back) | `1d54e56020a9` | 361,576 | `6b3513a7…11bde423` | `C6FFC64B` |

- `CONTROL/` is fix A's delivered file, checked against its recorded hash.
- The new reader's bytes are also in
  `docs/evidence/cdda-h2a/retail-native-cdda-201d5199b434.kui`.
- The README, inventory and sums are `package-README.txt`,
  `package-INVENTORY.json` and `package-SHA256SUMS.txt`.
- K-UI: `python3 tools/check_gui_lines.py --installed-has 618a538c`
  passes with `945f4e0a836c`. The README's first step is to confirm the
  Diagnostics first line, and it asks for no photo.

## Room and stack

| Build | Code | Read-only data | Data | Bss | Stack | Stage ends |
|---|---|---|---|---|---|---|
| `1d54e56020a9` rebuilt (= delivered) | `0xBF3C` | `8C10BF8C` | `AC10CA40` | `AC10CA60`, 0x3DC0 | `AC110840`, 0x7C0 | `8CED4828` |
| `201d5199b434` (H2-A) | `0xBF54` | `8C10BFA4` | `AC10CA60` | `AC10CA80`, 0x3DC0 | `AC110840`, 0x7C0 | `8CED4A28` |

- The worker grew by **24 bytes of code**, all in `_kui_vmu_native_passive_arm`
  (the witness). Its data moved up 0x20, and the bss now ends **exactly at
  the stack: no room is left** in the worker's data. Any further worker
  change needs room found first.
- The stage grew by 0x200 bytes (rows and proof). It still ends far below
  `8CF00000`.
- `stack_depth.py` passes on both: worst callback 1,608 bytes, the same.

## Checked on the computer

In clean worktrees: B at `1d05fa50` (build inputs equal fix A's
`1d54e560`; none changed) and U at `b529c559` (`build.sh`,
`build-output.txt`, `checks.txt`). Spec 5.8, checks 1 to 7, and no more:

| Check | Result |
|---|---|
| 1. Rows against K-UI, on the four originals | Each image's size and SHA-256 are the row's. K-UI's startup slot is the row's and holds K-UI's initializer. The row's load is the only PC-relative load (or MOVA) of the startup slot in the program. The call is the row's form. The pool the game's own start works out (R4 and R5 at the `jsr`, run in the model) equals K-UI's first call |
| 2. The stage's proof | All four bind. UT's two images and H1's two still bind (their tests, below). Three refusals, each 0x5B: a changed `jsr`, a load naming another literal, a record whose startup slot differs. Another image binds no row and writes nothing |
| 3. The handler with each game's own code | From after the hardware init to the heap call's return, four starts in a row with allocations between, at IMASK 0 and 15. Each start goes through the startup slot into the handler, steps 2, 4, 5, 6 and 8, with the game's own initializer, allocator and release. After each start: the heap words equal the first install's, the worker's bytes are untouched, the count rises by one, and R8 to R14, SR, GBR, MACH and MACL are restored. A wrong return gives 0x31 with EXPECT the row's return |
| 4. The witness | The `host-start` build: for a start row, the handler in the startup slot is accepted and the low heap hook refused; UT's row is as before |
| 5. UT, H1, S unchanged | UT's restart tests (10) and H1's routine tests (10) pass on the new build and on the control. S's driver restart (8, with the Speed Devils US, E and J programs) passes. None skipped |
| 6. Standing | Room and stack: above. **Control:** fix A's recipe at fix A's label gives fix A's delivered bytes in B and in U (U without the switch). The 22 objects that differ between the two controls differ only in symbols or relocations. The installed New `f8807cb16561`, Test 84's `4abc63b0cc58`, the Standard physical reader and all 24 Windows CE recipes are the same in B and U. Then, all passing: `runtime_package.py verify`; the CD music route; the reader's VGA and `make test-game-vga`; hook put-back; TV 60; memory fit; the data-word proof (`xrl`); the reader-inputs record; `check_gui_lines.py --installed-has 618a538c`. Routing: above |
| 7. One independent review, medium effort, session model | No correctness finding (below) |

### The review

It read `201d5199` and `113f8ba1` against the spec (code only, no run)
and found no correctness bug. Its minor notes:
- The proof does not tie the load's place to the return. The rows are
  constants, and check 1 confirms the places on the originals.
- Spec 2.1 says the r2 form's load is at "the return − 14". The table,
  the row and the code use − 16 (`8C011B8E` against `8C011B9E`). The
  spec's wording is wrong, not the code.
- The four programs now get UT's lighter checks at each free and at the
  lease check (no walk), as H1's two do. The spec lists round 3's checks
  as unchanged; the commit message did not say so.
- The witness host check reads the fixture's initializer slot before the
  fixture is set up again. It works because the value is the same every
  time, but it is fragile.
- No test makes the startup slot hold another word (a fourth 0x5B case).
  The spec does not ask for one.

None needs a code change.

## Not measured

Left unmeasured, by the owner's rule on usage:
- **The game's stack at a second heap call.** The model uses the IP
  window, as at the first call. Each start's own stack was not read.
- **Whether a start writes into the lease outside its allocator**, for
  example by clearing memory.
- **The family-1 controller stopped and started again**, and the music
  output across a MANATEE reload. These have never been run on these
  programs.
- **The SCI route after the second start.** Not modelled. The program
  read above predicts that it is lost.
- **No mutation testing**, by the owner's word of 8 December.
- No launch timings: H2-A does not touch launching.

## Inputs

The originals were read in place; none is in the repository.

| Input | SHA-256 | Used for |
|---|---|---|
| Boku Doraemon J `1ST_READ.BIN`, 978,148 bytes | `0fe26e03…84f5b1` | Checks 1 to 3, the table read |
| Rayblade trial `1ST_READ.BIN`, 944,260 bytes | `d662c5da…911d5a19` | The same |
| Rayblade J `1ST_READ.BIN`, 1,135,588 bytes | `08f34a6a…ff29b9a5` | The same |
| Sengoku Turb F.I.D J `1ST_READ.BIN`, 390,788 bytes | `ab82e406…ef481deb` | The same |
| UT PAL `1ST_READ.BIN`, UT US `UTDC.BIN`, Heisei Mahjong J, Spec Ops U, Speed Devils US, E and J | as in [H1's record](cdda-h1-delivery.md) | Check 5 |
| CD music reader `1d54e56020a9` (delivered): 361,576 bytes, `6b3513a7f3cf7cc096d8092e7785eeaf480d671b6b9fb1b676acafe311bde423` | | CONTROL; rebuilt to the same bytes |

The full SHA-256 of the four are in [the spec, 2.1](cdda-h2-spec.md#21-who-they-are).

**Kinds of evidence:**
- **On the originals (SH model):** each game's own start through the
  linked handler, and the rows and proof.
- **Program read:** the vector-table refill.
- **Linked admission:** route, VGA, put-back, TV and memory-fit tests on
  the packaged module.
- **Console:** none yet.

## On the console (asked for in the README)

Background loading On - New, CD music On, Virtual VMU Off, a cold boot each
time ([spec 5.9](cdda-h2-spec.md#59-delivery-and-console-questions)):
- the Diagnostics first line, checked by the owner (no photo);
- **Boku Doraemon:** into a stage, then A+B+X+Y+Start; does the game come
  back and play on?
- **Sengoku Turb F.I.D:** the same, with a VGA or composite cable;
- **Rayblade:** through the game's return to its title and into a new
  game;
- music before and after each; any page photographed;
- `KUI/SURVEY/STREAM.TXT`.

**Expected:** each game comes back with no page and plays on. The music
most likely stops after the second start (the table refill, above).
**The decision:** does a whole start again carry through on driver
family 1, with a shutdown (Doraemon) and without one (Sengoku)? If yes,
H2-A stays, and H2-B (the SCI entries) is next for the music.
