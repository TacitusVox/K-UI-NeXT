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

Console: not yet run.
