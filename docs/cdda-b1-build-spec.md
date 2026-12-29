<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: a fixed home for the reader in six refused games (round B1, the build)

Written 24 December 2026 (CST). The spec for the build that follows
[the study](cdda-b1-lease-home-study.md) and
[the RAM-map round](cdda-b1-map-round.md). The owner approved the spec,
and then the build, on 24 December 2026.

Tags: [code] read in this repository at `9e14ec08`; [program] read in the
owner's program files; [host] a host run
([evidence](evidence/cdda-b1-build-spec/README.md)); [console] the owner's
runs; [record] an earlier document; [inference]; [estimate].

**Built and sent the same day:** [cdda-b1-delivery.md](cdda-b1-delivery.md) (reader `9b45e89e94cc`, K-UI
`24bbf42dda98`).

## In short

- **Six discs** that K-UI refuses for memory get CD music: Shutokou Battle
  (J), Tokyo Highway Challenge (E), Tokyo Xtreme Racer (U), TrickStyle (E
  and U), Fire Pro Wrestling D (J).
- **How:** the reader's 284 KiB go to a fixed place that the owner's RAM
  maps of 19 December showed unwritten. The reader takes it when the game
  makes its one hardware-init call at start-up. The House of the Dead 2
  uses this form on another reader ([record](native-zr-family.md)).
- **What is built:** one new reader file, `retail-native-cdda-b1.kui`, and
  a K-UI that sends these six discs to it. Every other game keeps its
  reader file and its route, byte for byte.
- **Room:** the new code sits in the reader's detached start-up stage.
  The resident reader does not change.
- **Odds:** about 0.7 that the form works on the CD music reader at its
  first run [estimate]. The CD music reader has never run on a fixed
  place.

## 1. Base

- Reader: the standard CD music reader `1897440c59f4` (SCI3, runs, the
  three fixes), recipe `docs/evidence/cdda-run-fix/recipes/standard`,
  built with `docs/evidence/cdda-run-fix/build.sh`.
- K-UI: `9697e21d4a05`, built with
  `docs/evidence/cdda-group-e-round-1/kui_build.sh` and
  `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`.
- The study's bases (`78b9fec622e6`, `3b9385f0698b`) are out of date.

## 2. The six rows

Every address and hash below is checked by
[`run.sh`](evidence/cdda-b1-build-spec/run.sh) [host].

| Disc | Product, version, region | Size, CRC-32 | Load / call | Literal | Target | Arena (0x47000) |
|---|---|---|---|---|---|---|
| Shutokou Battle | T30801M V1.007 J | 1,071,264 `7B126775` | `8C0102E0` / `8C0102E2` | `8C010384` | `8C09EC70` | `8CD59000`-`8CDA0000` |
| Tokyo Highway Challenge | T40201D 50 V1.001 E | 1,066,976 `B74B25AB` | `8C0102E0` / `8C0102E2` | `8C010384` | `8C09F190` | `8CD59000`-`8CDA0000` |
| Tokyo Xtreme Racer | T40202N V1.001 U | 1,066,880 `F129E73B` | `8C0102E0` / `8C0102E2` | `8C010384` | `8C09F130` | `8CD59000`-`8CDA0000` |
| TrickStyle | T-8101D-50 V1.010 E | 1,100,316 `D5AAE6AC` | `8C0BD39C` / `8C0BD39E` | `8C0BD448` | `8C10320C` | `8CDB9000`-`8CE00000` |
| TrickStyle | T-8102N V1.000 U | 1,096,412 `F62E4CAC` | `8C0BC914` / `8C0BC916` | `8C0BC984` | `8C0F852C` | `8CDB9000`-`8CE00000` |
| Fire Pro Wrestling D | T18805M V1.002 J | 1,653,248 `BA71A856` | `8C010DC0` / `8C010DC2` | `8C010E88` | `8C15D2C8` | `8C2F9000`-`8C340000` |

The SHA-256 of each is in
[`programs.txt`](evidence/cdda-b1-build-spec/outputs/programs.txt). The
return address is the call plus 4.

**How each arena was chosen** [console, program]:

- The three racers: the top of a run of unwritten 128 KiB pages. The run
  is 13 pages for Shutokou Battle and 3 to 4 for the other two, just
  under the SDK pool at `8CDB0000`.
- TrickStyle: the top of a run of 25 and 26 pages, ending where the
  reader's stage begins. It is The House of the Dead 2's own address.
- Fire Pro Wrestling D: the top of a run of 3 pages. **What that run is
  was not known; it is now.** It is the unused middle of the game's
  vertex buffer (`8C2CC0E0`-`8C349B60`), which fills from the bottom each
  frame. The arena leaves the list 184,096 bytes. The mapped session
  used at most 81,700.

A map shows one session. For the racers the owner played the first race
only. What was played in the other two games was not recorded.

## 3. Corrections to the study

Found by reading the programs again
([facts](evidence/cdda-b1-build-spec/program-facts.md)):

1. **TrickStyle moves its stack before the hook,** to a 32 KiB block at
   `8C235FA0` (E) or `8C235040` (U). The study missed this. As the code
   stands the hook would stop on error 11, or the stage on report 5. The
   fix is commit 3.
2. **The racers' soft reset does not repeat the hooked call.** The study
   listed it as a known limit; it is not one.
3. **Fire Pro Wrestling D's soft reset does repeat it,** and will stop on
   the reader's page. This is a known limit of this round.
4. Fire Pro's exits are family 13 with layout rule D1, not family 20.
5. The word at `8C0BCDB4` (TrickStyle U) is data, not a second caller.
6. The map round said a game that writes into its arena would stop on the
   reader's page. Nothing I read supports that. **It may simply hang.**

## 4. The build: six commits, one behaviour change each

Two switches, both off by default: `KUI_NATIVE_B1_ARENA` in the source,
set by `TOY_B1_ARENA=1` in the reader's recipe and by `GUI_B1_ARENA` in
`Makefile.dc` (default 1 there, 0 withdraws it).

### Reader

**Commit 1. The table.** `src/core/vmu_native_heap.c` and its header get
`b1_arena_plans[]`, the six rows, and `kui_vmu_native_heap_b1_arena_plan()`
with the arguments and every check of `kui_vmu_native_heap_arena_plan()`.
It is a separate table: `arena_plans[]` does not change, so no accepted
reader changes. Share one body if the accepted readers still rebuild to
their bytes; if one moves, leave the old function alone and give the new
one its own copy under the switch. A test hook
(`KUI_VMU_NATIVE_HEAP_TEST_B1_ARENA_PLAN`) in the form of the existing
one.

**Commit 2. The reader takes only its own six.** Recipe switch
`TOY_B1_ARENA` (needs `TOY_GAME_STACK=1`), written to the build's record
of switches as the others are. It sets `KUI_NATIVE_B1_ARENA=1` on every
stage object. In `src/loader/vmu_native_heap_probe_stage.c`:

- `native_arena_plan_bind()` asks the B1 table instead of the old one.
- Right after the record's replay, in the form of the Viva block there:
  with no replayed record, or one that is not an arena, the launch stops
  on `B1 READER WITHOUT ITS RECORD` with the program's size.

K-UI always sends the record, and the replay already proves the whole
image and the exact row. So this reader can run no other program, and it
never scans one and takes a pool from it.

**Commit 3. A stack the game moved.** Under the same switch:

- `native_game_window()` treats an arena launch as an ordinary one (its
  "plan" argument is `native_fixed && !native_arena`, in both forms). The
  window is then the loaded file's end + 0x100 up to the arena's start.
- `native_arena_install()` uses the pool installer's form: a stack in
  the game window is accepted and the hook's two words are put back
  (`native_game_stack_unset`), else today's check.

Today's put-back already sets the hook's two words for a stack in that
window. TrickStyle's stack lies in it. The four others keep the boot
stack, which lies outside it, so their check is today's [host: the
window's bounds; program]. MagForce Racing has run with a moved stack on
this reader [console], so the parts that run later accept one.

**The reader is then built** (new empty folder, its own label) and its
identity pinned for commit 6. It publishes the standard capability word
`0xFFA407FF`: all 32 bits are taken, so K-UI must know this reader by
its file, not by a bit.

### K-UI

**Commit 4. The builder asks the B1 table first.**
`KUI_VMU_NATIVE_RESOLUTION_B1_ARENA` = `0x02000000` (free today) in
`include/kui/vmu_native_resolution_cache.h`. `discover()` takes it off
`rules` first, as it does the other flags. After the layout block and
before the SDK pool scan: with the flag and a B1 row for this image, the
exits are checked with the submit window alone and the record is
complete. With no row it goes on exactly as today.

**Commit 5. The exit rules for an arena.** In the same place, where
today's exit check refuses: the rule pass with the submit window alone
and K-UI's rule bits. Never for the deferred controller start-up (the
stage would replay such a record by running today's check again). Only
Fire Pro Wrestling D needs it.

**Commit 6. The route.** `src/apps/games_cdda_trials.inc`: `trial_b1`,
path `0:/KUI/apps/games/retail-native-cdda-b1.kui`, with the built
reader's label, size and CRC, and the six rows of section 2 (product,
version and region exactly as there). `native_cache_b1_route` in the form
of the CART and Expendable flags: cleared where they are cleared, set
with the trial row, it adds the builder's flag and the repeat key's text
`B1 arena route 1`. It does not change the lease descriptor: that stays
0x47000. One log line names the route.

**Not changed:** the worker, the low readers, the published word, the
SDK pool rules, every other trial row, the updater, menus and startup.

## 5. Host checks

1. **Accepted readers.** `check-run-fix-readers.sh`: all twelve rebuild to
   their bytes after commit 3. The reader-inputs hash moves; record it.
   Also the readers without runs that the list of 24 December names, and
   the 24 Windows CE recipes if a shared file they read moved.
2. **B1 against the standard**, same label: only the stage differs. The
   resident parts are equal byte for byte.
3. **Every object's switch** (`make -n`): each stage object that compiles
   `vmu_native_heap.c` or the stage itself has `KUI_NATIVE_B1_ARENA=1`. Kit
   L once failed on one object that missed its switch.
4. **The table on the originals:** a test in the form of
   `tests/test_vmu_native_heap_arena.c` with synthetic images, and with
   the six real programs by path; each row refuses the other five and
   The House of the Dead 2.
5. **The arena route on the originals**, in the form of
   `tests/test_vmu_native_arena_route.c`, for all six: record, encode,
   replay, lease. The evidence harness repeated with the real table.
6. **The game window:** `tests/test_native_game_stack.py` gets the arena
   cases (both TrickStyle stacks in, the boot stack out, an address in
   the arena out), and its linked part on the B1 build. There "the arena
   installer does not ask the game question" becomes "asks it once" for
   a B1 build only.
7. **The builder:** new scenarios in
   `tests/test_vmu_native_exit_rule_builder.c`: flag off is today; flag on
   with a row skips the pool scan; flag on without a row is today; the
   deferred start-up never gets the rule pass.
8. **All 426 programs** through the production route
   (`real_route_prod.sh`) before and after: only the six move, from
   refused to ready. No other route, record or key changes.
9. **The launcher path with the packaged file** (`trial_route.py`): each of
   the six takes the B1 file; a missing or different file gives the
   refusal text and no other reader.
10. **VGA:** `make test-game-vga` and `tools/check_native_test_vga.py` on
    the B1 file. Stage stack and size checks as for every reader.
11. **K-UI:** `python3 tools/check_gui_lines.py` before the build;
    `make verify-gui`, `make test-shared-game-launch`,
    `tests/test_games_native_witness.py`; boot.kui = runtime.kui.

An independent read of the six commits follows, then one round of fixes
if it finds any.

**Stop and ask first** if an accepted reader's bytes move, if any other
program's route or record moves, if the resident part of B1 differs from
the standard's, or if one of the six cannot replay its record.

## 6. The console round

One ZIP by manual copy: `boot.kui`, `runtime.kui` and
`retail-native-cdda-b1.kui`. One launch per game, six launches, CD music
On, New (X), RAM patches Off, Virtual VMU Off.

**No control.** The change reaches six named discs. Host checks 1 and 8
show every other program's route, record and reader bytes unchanged. That
is the owner's rule of 13 December.

**Order:** Tokyo Xtreme Racer (U), TrickStyle (U), Fire Pro Wrestling D,
then the other versions. If the first two both fail the same way, stop:
the cause is shared.

**In each game:** real play with music for a few minutes, past the first
race or match if it goes well, then the report (both triggers with
A+B+X+Y).

**Say in the README:** do not press A+B+X+Y+Start in Fire Pro Wrestling D.
It restarts the game and the reader stops on its page.

### Reading the result

| What the owner sees | What it means | Next |
|---|---|---|
| Music and play, report saved | The form works for that game | Accept that disc |
| K-UI refuses the game | The route or the builder; the text says which | Read `launch-timing.txt` and the text |
| `B1 READER WITHOUT ITS RECORD` | The reader got no record, or another program's | K-UI's side of the route |
| A stage stop on report 4 or 5 | The arena's arguments (4) or the stack (5; it prints the address) | Commit 3's window |
| Error 11 page | The hooked call ran again, or the stack was outside every window | Ask whether a soft reset was pressed |
| A hang in play with no page | Most likely the game wrote over its arena | Note where; then a smaller lease or another place for that game |
| TrickStyle fails and the racers play | The moved stack | Commit 3 |
| All six fail the same way at start | The arena form with this reader's newer parts | One diagnosis, at high effort |

**The gate for a reader change** (no disc call over 8 ms, no longer held
intro run than the baseline) has no baseline here: these six never ran
with CD music. The reports' numbers are read against other games on the
standard reader.

## 7. What stays unmeasured

- Any part of these games the owner's map session did not reach: later
  races, other modes, the ending. A game may use its arena there.
- Fire Pro Wrestling D in a match with more on screen than the mapped
  one. The list may pass the arena's start only at more than 2.25 times
  the mapped session's use.
- Whether a write over the arena shows a page or hangs.
- Everything about the arena form with the CD music reader's newer parts
  until the first console run.

**The fallback, not built:** a smaller lease, 0x37000 bytes, as CART and
Expendable use. It would leave a free page beside each arena, at the cost
of the read-ahead memory. It is a second change, so it waits for a
result.

## 8. After this round

If the form works, the next seven discs (Mortal Kombat Gold ×3, South
Park Rally ×2, Fisheyes Wild, Reel Fishing Wild) use the same table after
their own RAM maps and a controller-layout rule each. Their study is a
separate step. Test Drive V-Rally's map showed no home. V-Rally 2 EE's
map photo never arrived. Deep Fighter needs its start-up fix first.

*Corrected 25 December 2026:* a place can be made in both V-Rally discs, and
the photo is no longer needed ([study](cdda-v-rally-study.md)).

## 9. Model and effort

| Step | Effort | Ultracode |
|---|---|---|
| The build and its host checks | high | off |
| The independent read | high | off |
| Package, README, records | medium | off |
| Reading the console result | medium; high for a stop page | off |
| Commits and evidence copies | low | off |

No step needs the strongest model.
