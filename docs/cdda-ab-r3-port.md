# CD music A+B revision 3, ported as is

The owner, 18 December 2026: "Port R3 as is". This is ChatGPT's A+B
revision 3 (branch `codex/cdda-ab-r3`, handoff `cc0b7c42e706`), ported
onto this branch over the accepted Re-Volt round 1b. R3 was never run
on a console before this port. ChatGPT's own records are in
`docs/evidence/cdda-ab-r3/` on its branch (start with `TEST-ORDER.txt`
and `source/README.md`). Every result below is a host check unless it
says otherwise.

## What was ported

- **K-UI.** R3's AB-gui tree (`07f863a119b8`) differs from round 1b
  (`d485bb93f67b`) in about 30 files. Their diff was applied as one
  commit, `7c7b3055`. Two merge points were resolved:
  - `Makefile.dc` keeps R3's `entry=`/`mh2=` config line.
  - `vmu_native_layout.c` keeps R3's R14 block, then our D9 pass.
  Our tree's native code then matches AB-gui's apart from comments and
  our D9 refactor (`git diff HEAD cdda-r3/AB-gui`).
- **The selector** (`src/apps/games_cdda_trials.inc`) picks a reader by
  product, version and region. It then requires the program's size,
  CRC-32 and SHA-256, and the reader's build, payload size and CRC. A
  missing or different trial file refuses the launch ("A+B R3 reader
  missing" or "mismatch"); no other reader is used.

  | Pressing | Reader | Path |
  |---|---|---|
  | Marionette Handler 2 J T2204M, MagForce Racing US T40208N | A `1523735084fd` | `apps/games/retail-native-cdda-a3.kui` |
  | UEFA Dream Soccer EU MK-5109505, Rush 2049 EU beta 9D-0800-50 | B `65376f42d237` | `apps/games/retail-native-cdda-b3.kui` |
  | Expendable US T15104N, Millennium Soldier EU T15101D-50 | compact `1ad3ccc4bb61` | `apps/games/retail-native-cdda-exp3.kui` |

- **The readers** are ChatGPT's files. Each was rebuilt from its own R3
  source commit with R3's recipe and label. All three match R3's
  recorded SHA-256s byte for byte. They come from three different
  source trees ("apply them independently, never in sequence"), so
  they are not built from this branch. Folding them into one maintained
  reader waits for the console results.

## Two changes beyond R3

1. **`45d8fcdb`: the MH2 port-split row is gated.** R3 adds Marionette
   Handler 2 J's row to `include/kui/game_port_split_catalog.inc`
   unconditionally. Only the reader stage compiles that catalog, so the
   accepted reader `d485bb93f67b` grew by 60 bytes. The row is now
   under `KUI_NATIVE_DIRECT_TAIL`, which only trial A and the compact
   reader set. K-UI routes MH2 J to trial A. The E1b recipe rebuilds to
   its delivered bytes (`a721a646…51a2`). The linked test expects 7 rows
   and 30 edits without `TOY_DIRECT_TAIL=1`. The host test builds the
   8-row catalog.
2. **`4df26cbc`: the witness pin for the stage relay is updated.** R3
   adds three lines under `KUI_NATIVE_DIRECT_TAIL`. When a direct-tail
   replay fails, they restore the whole file before discovery, as the
   zero tail does. The direct tail can only shorten the file, so the
   stage still cannot start a program the launcher's witness refuses.

`85eb1c0e` pins the reader inputs (`4d36c5c0…ac56a`).

## Host checks

- `check_gui_lines.py`: PASS at `85eb1c0e` (and at the records commit).
- K-UI `85eb1c0e71b1`, built with
  `docs/evidence/cdda-group-e-round-1/kui_build.sh`: boot = runtime,
  4,022,468 bytes, payload CRC32 `7A026ECC`, SHA-256 `96ed41ea…e379c`.
- Readers (`docs/evidence/cdda-ab-r3-port/outputs/reader-builds.txt`):

  | Reader | Payload CRC32 | SHA-256 | Published word |
  |---|---|---|---|
  | `d485bb93f67b` (standard, from `45d8fcdb`) | `74721B53` | `a721a646…` (unchanged) | `0xFFA003FF` |
  | A `1523735084fd` | `FAF01299` | `f4ea2672…` (= R3) | `0xFFB803FF` |
  | B `65376f42d237` | `7DE5171C` | `e394ef4f…` (= R3) | `0xFFA407FF` |
  | compact `1ad3ccc4bb61` | `87521BD2` | `4d968122…` (= R3) | `0xFFA803FF` |

  Each passed the VGA handoff check.
- Step 0 over the 426 programs, against the 1b run:
  - With the standard reader, MagForce US and MH2 J become READY and
    Viva PAL becomes READER_TOO_OLD. K-UI never pairs these with the
    standard reader (see the selector). Every other decision and record
    is unchanged.
  - Reader A also admits Expendable US and J and Millennium Soldier EU.
  - Reader B decides exactly as on ChatGPT's own AB-gui tree, over all
    426. The harness refuses UEFA EU and Rush EU beta at discovery on
    both trees. It does not reach R3's B route, so B's admission is
    shown only by ChatGPT's route tests, not here.
  - The harness cannot load the compact reader (its lease is the
    0x37000 title lease). Not modelled here.
- `verify-gui`: 1,556 checks pass. The staged set is identical to 1b's.
- `make test-shared-game-launch`: exit 0, 31 PASS lines (`4df26cbc`).
- Port-split tests: standard 7/30, compact 8/31, host OK.

Not done: no independent review, and no rerun of R3's own original-backed
models. Those are ChatGPT's results.

## Known limits (from R3's records)

- Viva Rock Vegas is on hold: its race-start reset is unexplained.
- UEFA's and Rush's host models stop at the missing `CD/DATA.BNR` and
  `TEXTF.LZS`.
- MagForce may drop an effect in a burst of about 19–20 sounds.
- Expendable has about 10 KiB of headroom and failed the strict
  single-start check. Expendable J does not fit.
  *Corrected 25 December 2026:* the block that fails misses by only 160
  bytes. Changing one number in two places makes it and the later requests
  fit ([study](cdda-large-programs-study.md)).
- Groups C to L are not in R3's branch.

## Delivery

`KUI-CD-Music-AB-R3-port-18DEC2026-1547-CST-85eb1c0e71b1.zip`, 6,597,266
bytes, SHA-256 `6fc4d1b8…679c`. It holds the K-UI pair, the three trial
readers at their private paths and a blank report file (ID
`8C67EC92E54156097146F2656511B6D5`). The standard reader `d485bb93f67b`
and the CART reader stay on the card.

Runs: Background New (X), CD music On, RAM patches Off, Virtual VMU
Off, one launch each:

| Run | Game | Reader | BOOTCRC |
|---|---|---|---|
| A1 | Marionette Handler 2 J | A | `0C19FAEA` |
| B1 | UEFA Dream Soccer EU | B | `8F9E3F5F` |
| A2 | Expendable US | compact | `593BB9E7` |
| B2 | Rush 2049 EU beta | B | `4567201C` |
| A3 | MagForce Racing US | A | `FF1143D5` |
| A4 | Millennium Soldier EU (optional) | compact | `BE13080C` |
| C1 | Re-Volt US (control) | `d485bb93f67b` | `070F7850` |

The one control: the new K-UI adds launch rules beside Re-Volt's and
picks readers per disc. Re-Volt US is the newest accepted game on the
standard reader. Step 0 covers every other game's answer.

## Console result, 18 December 2026

K-UI `85eb1c0e71b1` on both Diagnostics logs [console, owner]. The
owner: "Seemed okay. Minor input lag in re-volt and
Expendables/Milennium Soldier would not boot. Thought I heard the audio
clip out in Magforce as well". Files:
[evidence/cdda-ab-r3-port/console-18dec/](evidence/cdda-ab-r3-port/console-18dec/).

| Run | Game | Reader (report) | BOOTCRC | Result |
|---|---|---|---|---|
| A1 | Marionette Handler 2 J | A `1523735084fd` | `0C19FAEA` | Played with music, 0 underruns |
| B1 | UEFA Dream Soccer EU | B `65376f42d237` | `8F9E3F5F` | Played with music, 0 underruns |
| B2 | Rush 2049 EU beta | B `65376f42d237` | `4567201C` | Played; every CD stream counter is 0 |
| A3 | MagForce Racing **EU** `T40207D 50` | standard `d485bb93f67b` | `A367AE01` | Played; 0 underruns; owner heard the audio clip |
| C1 | Re-Volt US (control) | standard `d485bb93f67b` | `070F7850` | Played; minor input lag; 1 underrun, 1 restart |
| A2 | Expendable US | compact, not started | | Refused by K-UI |
| A4 | Millennium Soldier EU | compact, not started | | Refused by K-UI |

- **Expendable and Millennium Soldier** never reached the reader. K-UI
  logged "4936230-byte program is too large to hold; reading in pieces",
  found the SDK's Maple code, and so answered "unchecked". R3's trial
  rule (`games_retail.c`, "A+B R3 SDK check incomplete") needs the
  whole-program check to be READY, and refused. The save-log memory
  line, taken after the refusal, shows about 4.85 MB available, with
  2.5 MB of menu music cached. The 4.94 MB program does not fit. This
  is K-UI's known limit 12 in R3's `background-launch-checks.md`. R3's
  host checks ran without it. Which allocation took the room at the
  launch is inferred from the code and that line, not measured.
- **MagForce** ran the EU pressing. R3's reader A route is for the US
  pressing `T40208N` only, so the EU disc took the standard reader. This
  run does not test reader A's MagForce work.
- **Rush 2049 beta**: the report shows no CD audio request in the time
  played. Whether music played is the owner's answer, not yet given.
- **Re-Volt US**: one underrun and one restart. ChatGPT's E1b run
  reported none. One launch is not enough to call this a change.

## Diagnosis: why K-UI refused Expendable and Millennium Soldier

Read from the code and the two logs [host, code reading]. Nothing new
was measured.

1. The check. `native_cache_prepare_repeat`
   (`src/apps/games_native_cache.inc`) allocates the whole program, here
   2,411 sectors = 4,937,728 bytes, in one `malloc`. When that fails it
   reads the program in pieces (`native_cache_scan_large`), finds the
   SDK's Maple code and answers "unchecked". R3's trial rule
   (`src/apps/games_retail.c`) refuses anything short of READY.
2. What holds the memory. An SD launch (worker action 58,
   `src/dreamcast/main.c`) frees the game list, then prepares. It frees
   the menu music only after preparation succeeds
   (`kui_music_shutdown`, at the audio phase). A physical-disc launch
   (action 104) frees the menu music first
   (`disc_launch_release_menu_memory`). In both logs, the menu music cache
   held 2,535,866 bytes after the refusal.
3. The arithmetic. At "runtime ready" K-UI has 7,867,752 bytes
   available, with no music cached. After the refusal it had 4,847,968
   bytes available, of which 3,973,120 and 3,264,512 were never claimed
   by the heap. One block of 4,937,728 bytes did not fit. With the
   2.5 MB of music not loaded, it would, unless something else filled
   the room. That last part is inferred, not measured.
4. Menu music Off. `music_idle_work` caches no song while menu music is
   off or at volume 0. Turning it off after a song is cached only
   pauses it (`kui_music_set_config`); the cache stays. So Off has to
   be saved and K-UI cold booted for the cache to stay empty.

So the trial readers were never tested on these two games. A K-UI that
frees the menu music before an SD game's preparation, as the disc
launch already does, would remove this cause. Freed music blocks may
not sit next to the unclaimed RAM, so whether one 4.9 MB block then
fits is a console question. `disc_launch_release_menu_memory` logs
memory before and after; the same lines would answer it.

Not run: MagForce US on reader A. Expendable and Millennium Soldier on
the compact reader, held back by K-UI memory.

## SD menu release: K-UI 7a8042b1d4e0

The owner, 18 December: "Build the K-UI fix". One K-UI change,
`7a8042b1`: an SD game launch (worker actions 58, 121 and 122) frees
the cached menu songs before preparation, through the same function as
the disc launch (`launch_release_menu_memory`). The log gains "SD game
preparation before/after menu cache release" with the memory lines. If
the launch is refused, the current song is requested again, as for a
disc. No reader changes.

Host checks: the extended handoff test, which fails without the
call; `check_gui_lines.py` PASS; verify-gui 1,556 checks
[host]. Evidence:
[evidence/kui-sd-menu-release/](evidence/kui-sd-menu-release/).
Not run: the broad suites, a review, any console run.

Delivered: `KUI-SD-menu-release-18DEC2026-1722-CST-7a8042b1d4e0.zip`,
5,916,499 bytes, SHA-256 `83ac90d6…de78`. K-UI pair and a blank report
file (ID `1824FE553DF37D0101EEFA2F18B3CCC9`). Runs: Expendable US,
Millennium Soldier EU, and Re-Volt US as the one control, because the
change acts on every SD launch. Menu music stays On.

### Console result, 18 December 2026

[console, owner] "Both booted, minor input lag. Did you do something
to main K-UI? Music seems to cut out now when I do actions (launch a
game, etc)." Files:
[evidence/kui-sd-menu-release/console-18dec/](evidence/kui-sd-menu-release/console-18dec/).

| Game | Reader (report) | BOOTCRC | CD blocks | Underruns |
|---|---|---|---|---|
| Expendable US | compact `1ad3ccc4bb61` | `593BB9E7` | 22,279 | 0 |
| Millennium Soldier EU | compact `1ad3ccc4bb61` | `BE13080C` | 29,176 | 0 |
| Re-Volt US (control) | standard `d485bb93f67b` | `070F7850` | 16,768 | 0 |

- The refusal is gone. The compact reader's first console run started
  both games with CD music.
- The menu music now stops when an SD launch starts. That is this
  commit: before it, the songs played on through preparation and
  stopped at the audio phase. [host, code reading] Against Main
  `187cea66`, the only difference in `src/apps/music.c` and
  `src/dreamcast/main.c` is `7a8042b1`; no remote branch has newer
  commits there. Other actions that cut the music behave as Main does;
  which ones the owner meant by "etc" is not yet known.

## SD menu release 2: K-UI 05328bcd4355

The owner, 18 December: "Yeah, build the narrower fix". One K-UI
change on `7a8042b1d4e0`, commit `05328bcd`, replacing 7a8042b1's
unconditional release. An SD launch (actions 58, 121, 122) hands the
shared release to the whole-program check
(`kui_games_retail_set_memory_release`) and clears it after
preparation. The check calls it at most once, only when the program's
allocation fails, then allocates again; the log gains "Native reader:
N-byte program does not fit; freeing the menu music". Every other SD
launch keeps the menu songs playing through preparation, as on Main.
`include/kui/games_retail.h` (a reader input) is unchanged; no reader
changes.

Host checks: the handoff test pins the setter before preparation and
the clear after it; the route test's case "R7 program held after the
memory release" builds the family from the whole program after one
refused allocation, and fails with the second allocation removed;
native cache 150,093 checks; `check_gui_lines.py` PASS; verify-gui
1,556 checks [host]. Evidence:
[evidence/kui-sd-menu-release-2/](evidence/kui-sd-menu-release-2/).
Not run: the broad suites, a review, any console run. Whether the
later release still leaves one block large enough is a console
question: 7a8042b1d4e0 freed the songs before preparation's other
allocations.

Delivered: `KUI-SD-menu-release-2-18DEC2026-1751-CST-05328bcd4355.zip`,
5,915,841 bytes, SHA-256 `a9b21b2a…7eb5`. K-UI pair (4,022,628 bytes,
payload CRC32 `02DF1DD2`) and a blank report file (ID
`535FCC48E464B6DB114AEAE2E8C9F1C5`). Runs: Expendable US (the change)
and Re-Volt US as the one control, the ordinary launch whose menu
music must now play on. Millennium Soldier takes Expendable's path
and is not asked for.

### Console result, 18-19 December 2026

[console, owner] "Music cuts for expendables, as expected as it's a big
boy. Music doesn't cut for re-volt." Files:
[evidence/kui-sd-menu-release-2/console-19dec/](evidence/kui-sd-menu-release-2/console-19dec/).

| Game | Reader (report) | BOOTCRC | CD blocks | Underruns |
|---|---|---|---|---|
| Expendable US | compact `1ad3ccc4bb61` | `593BB9E7` | 18,887 | 0 |
| Re-Volt US (control) | standard `d485bb93f67b` | `070F7850` | 6,200 | 0 |

- The menu music plays on through an ordinary SD launch again, and is
  freed only for the program too large to fit. Accepted as the
  installed K-UI.
- The owner also reported: pressing B at the splash and going straight
  into Games leaves the menu music silent, "a recent change". [host,
  code reading] Neither 7a8042b1 nor 05328bcd touches start-up; they act
  only inside an SD launch. The start-up music path was rewritten on
  Main on 17 December (`9321c16d`, the NeXT and Classic soundtracks; and
  `d956a8b3`, the start-up settings mount), both in this K-UI. Not
  diagnosed further here; see the owner's report of 19 December.
